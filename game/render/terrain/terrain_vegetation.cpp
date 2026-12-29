#include "render/terrain/terrain_vegetation.h"

#include "core.h"
#include "enhancement_gate.h"
#include "game.h"
#include "gpu_device.h"
#include "gte_registers.h"
#include "host_entry_words.h"
#include "host_packets.h"
#include "render/field/guest_moby_visibility.h"
#include "render/field/guest_render_globals.h"
#include "render/field/guest_word.h"
#include "render/field/moby_record.h"
#include "render/terrain/guest_depth_bins.h"
#include "render/terrain/guest_terrain_frame.h"
#include "render/terrain/guest_terrain_polygon.h"
#include "render/terrain/near_sector.h"

#include <lucent/log.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <ranges>
#include <unordered_set>
#include <utility>

namespace spyro::guest_terrain {
namespace {

constexpr lucent::Channel kVegetationChannel{"vegetation"};

psx::config::Var<long> cv_more_vegetation("more_vegetation", 0, psx::config::kSaved);
// Tufts per million square vertex units of a grown face.
psx::config::Var<long> cv_vegetation_density("vegetation_density", 400, psx::config::kSaved);
// How far from the camera tufts are drawn, in vertex units; they shrink to nothing toward it.
psx::config::Var<long> cv_vegetation_distance("vegetation_distance", 0xA00, psx::config::kSaved);
const psx::config::Registration kRegistration{
    cv_more_vegetation, cv_vegetation_density, cv_vegetation_distance};
const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "more_vegetation",
                                          .label = "More grass",
                                          .unit = "",
                                          .var = &cv_more_vegetation,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn,
                                          .preset = psx::game::presetReimagined(0, 1)};

constexpr std::uint32_t kGt3Code = 0x34000000u;
// A blade's base half-width, height range and spread from its tuft's centre, in its image's blade
// heights (VegetationFacts::bladeHeight).
constexpr float kBladeHalfWidth = 0.06f;
constexpr float kBladeHeightMin = 0.6f;
constexpr float kBladeHeightSpan = 0.8f;
constexpr float kTuftSpread = 0.14f;
// A blade's tip lies this share of its height out from its base.
constexpr float kBladeLeanMin = 0.15f;
constexpr float kBladeLeanSpan = 0.35f;
// Nearer than this, a blade's projection outgrows its texture's detail.
constexpr float kNearDepth = 96.0f;
// The shares of a tuft's reach it keeps all its blades to and drops its second half of them from.
constexpr float kFullTuft = 0.4f;
constexpr float kThinTuft = 0.5f;
// The sway's amplitude as a share of a tip's height; the player's trail: a point per this many
// blade heights moved, fading over this many fields; and how far a foot parts the lawn (blade
// heights), how far a tip leans away and how much it sinks.
constexpr float kSwayAmplitude = 0.22f;
constexpr float kFootStep = 0.8f;
constexpr float kTrailFields = 40.0f;
constexpr float kBendRadius = 1.4f;
constexpr float kBendLean = 0.85f;
constexpr float kBendSink = 0.35f;
// The tufts sorted with the player: those within this of him across the ground, and to this far
// behind him (vertex units), past every part of his model.
constexpr float kPlayerReach = 160.0f;
// The blades' draw site and model: KSEG2, where no guest function or render-list entry lies.
constexpr std::uint32_t kBladeSite = 0xC0000000u;

std::uint32_t mix(std::uint32_t value) {
  value += 0x9E3779B9u;
  value = (value ^ (value >> 16)) * 0x85EBCA6Bu;
  value = (value ^ (value >> 13)) * 0xC2B2AE35u;
  return value ^ (value >> 16);
}

float unit(std::uint32_t value) {
  return static_cast<float>(value >> 8) / static_cast<float>(1u << 24);
}

struct VertexHash {
  std::size_t operator()(const SectorVertex &v) const {
    return mix(static_cast<std::uint32_t>(v.x) ^
               mix(static_cast<std::uint32_t>(v.y) ^ mix(static_cast<std::uint32_t>(v.z))));
  }
};

std::uint32_t textureOf(Core &core, const VegetationFacts &facts, std::uint32_t record) {
  if (facts.textureByte) {
    const std::uint8_t byte = core.mem_r8(record + polygon::kLinks);
    return byte == 0xFFu ? 0xFFFFFFFFu : byte & 0x7Fu;
  }
  return core.mem_r32(record + polygon::kDraw) & kTextureRecordMask;
}

// A record's full-bright 32x32 tile's mean colour, 5 bits a channel over its opaque texels, read
// through the record's page and CLUT from `vram`; (0, 0, 0) where it has none.
std::array<float, 3>
tileMean(std::span<const std::uint16_t> vram, std::uint32_t uv, std::uint32_t page) {
  constexpr std::uint32_t kWidth = 1024;
  const std::uint32_t tpage = page >> 16;
  const std::uint32_t clut = uv >> 16;
  const std::uint32_t mode = (tpage >> 7) & 3u;
  const std::uint32_t px = (tpage & 0xFu) * 64u;
  const std::uint32_t py = ((tpage >> 4) & 1u) * 256u;
  const std::uint32_t cx = (clut & 0x3Fu) * 16u;
  const std::uint32_t cy = (clut >> 6) & 0x1FFu;
  const std::uint32_t u0 = uv & 0xFFu;
  const std::uint32_t v0 = (uv >> 8) & 0xFFu;
  std::array<float, 3> sum{};
  float opaque = 0.0f;
  for (std::uint32_t j = 0; j < 32; j += 4) {
    for (std::uint32_t i = 0; i < 32; i += 4) {
      const std::uint32_t u = (u0 + i) & 0xFFu;
      const std::uint32_t y = (py + ((v0 + j) & 0xFFu)) & 511u;
      std::uint32_t colour = 0;
      if (mode == 2) {
        colour = vram[y * kWidth + ((px + u) & (kWidth - 1))];
      } else {
        const std::uint16_t word =
            vram[y * kWidth + ((px + (mode == 0 ? u / 4 : u / 2)) & (kWidth - 1))];
        const std::uint32_t index =
            mode == 0 ? (word >> (4 * (u & 3u))) & 0xFu : (word >> (8 * (u & 1u))) & 0xFFu;
        colour = vram[(cy & 511u) * kWidth + ((cx + index) & (kWidth - 1))];
      }
      if (colour == 0) {
        continue;
      }
      sum[0] += static_cast<float>(colour & 31u);
      sum[1] += static_cast<float>((colour >> 5) & 31u);
      sum[2] += static_cast<float>((colour >> 10) & 31u);
      opaque += 1.0f;
    }
  }
  if (opaque == 0.0f) {
    return {};
  }
  return {sum[0] / opaque, sum[1] / opaque, sum[2] / opaque};
}

// Whether a ground's colour (its tile's mean times its face's vertex colour, 0x80 the texel as is)
// is lawn: green well above red and blue.
bool lawnColour(const std::array<float, 3> &tile, std::uint32_t face) {
  const float r = tile[0] * static_cast<float>(face & 0xFFu);
  const float g = tile[1] * static_cast<float>((face >> 8) & 0xFFu);
  const float b = tile[2] * static_cast<float>((face >> 16) & 0xFFu);
  return g > 5.0f * 128.0f && g > 1.15f * r && g > 1.25f * b;
}

} // namespace

const psx::game::TitleIntSetting &moreVegetationSetting() {
  return kSetting;
}

std::array<Vegetation::Blade, Vegetation::kBladesPerTuft> Vegetation::bladesOf(std::uint32_t seed) {
  std::array<Blade, kBladesPerTuft> blades{};
  for (Blade &blade : blades) {
    seed = mix(seed);
    const float angle = unit(seed) * 6.2831853f;
    blade = {.cos = std::cos(angle),
             .sin = std::sin(angle),
             .lean = kBladeLeanMin + kBladeLeanSpan * unit(mix(seed)),
             .height = kBladeHeightMin + kBladeHeightSpan * unit(mix(seed + 1)),
             .column = (seed >> 3) % 28u};
  }
  return blades;
}

std::array<float, 2> Vegetation::sharesOf(const Source &source, std::uint32_t k) {
  const std::uint32_t seed = mix(source.key + k);
  float s = unit(seed);
  float t = unit(mix(seed));
  if (s + t > 1.0f) {
    s = 1.0f - s;
    t = 1.0f - t;
  }
  return {s, t};
}

std::int32_t
Vegetation::along(const Source &source, const std::array<float, 2> &shares, std::size_t axis) {
  const double u = source.u[axis];
  const double v = source.v[axis];
  return source.a[axis] + static_cast<std::int32_t>(std::lround(shares[0] * u + shares[1] * v));
}

Vegetation::Tuft Vegetation::tuftOf(const Source &source, std::uint32_t k) {
  const std::array<float, 2> shares = sharesOf(source, k);
  return {.at = {along(source, shares, 0), along(source, shares, 1), along(source, shares, 2)},
          .seed = mix(mix(source.key + k) ^ 0x5BD1E995u)};
}

Vegetation::Status Vegetation::grounded(const Source &source,
                                        const std::array<std::int32_t, 3> &at) const {
  if (source.status != Status::Grown) {
    return source.status;
  }
  // The collision under a tuft, in world units: the packing's z, x and height are the world's
  // x, y and z, each a quarter of a world unit's scale (guest_render_globals::kNearViewShift).
  constexpr std::uint32_t shift = guest_render_globals::kNearViewShift;
  const std::int32_t x = at[2] << shift;
  const std::int32_t y = at[0] << shift;
  const std::int32_t z = at[1] << shift;
  // An object farther along any one axis than its reach is past it whatever the others.
  if (std::ranges::any_of(objects_, [&](const Object &o) {
        const double near = o.radius + objectReach_;
        return std::abs(x - o.x) < near && std::abs(y - o.y) < near && std::abs(z - o.z) < near &&
               std::hypot(x - o.x, y - o.y, z - o.z) < near;
      })) {
    return Status::Object;
  }
  switch (ground_->at(x, y, z)) {
  case VegetationGround::Kind::Ground:
    return Status::Grown;
  case VegetationGround::Kind::Bare:
    return Status::Bare;
  case VegetationGround::Kind::Water:
    return Status::Water;
  case VegetationGround::Kind::Special:
    return Status::Special;
  case VegetationGround::Kind::Steep:
    return Status::Steep;
  }
  return Status::Grown;
}

void Vegetation::place(Core &core, const VegetationFacts &facts, const VegetationLevel &level) {
  sources_.clear();
  entries_.clear();
  const std::uint32_t table = core.mem_r32(facts.sectorTable);
  const std::uint32_t count = core.mem_r32(facts.sectorTable + 4);
  const std::uint32_t textures = core.mem_r32(facts.textureTable);
  tileColours_.clear();
  // VRAM settled once, when the first tile is read.
  std::span<const std::uint16_t> vram;
  // A face is lawn by its own ground: its tile's colour through the face's vertex colour, read from
  // the level's data.
  const auto grows = [&](std::uint32_t texture, std::uint32_t face) {
    auto tile = tileColours_.find(texture);
    if (tile == tileColours_.end()) {
      if (vram.empty()) {
        vram = core.gpuDevice().vram().all();
      }
      const std::uint32_t pair = textures + texture * facts.recordSize + facts.fullBright;
      tile =
          tileColours_.emplace(texture, tileMean(vram, core.mem_r32(pair), core.mem_r32(pair + 4)))
              .first;
    }
    return lawnColour(tile->second, face);
  };
  const auto isPath = [&level](std::uint32_t texture) {
    return std::ranges::find(level.paths, texture) != level.paths.end();
  };
  std::unordered_set<SectorVertex, VertexHash> pathCorners;
  std::vector<NearSector> sectors;
  sectors.reserve(count);
  for (std::uint32_t i = 0; i < count; ++i) {
    const std::uint32_t address = core.mem_r32(table + 4 * i);
    sectors.push_back(
        address != 0
            ? readNearSector(core, {.shift = facts.heightShift, .mask = facts.heightMask}, address)
            : NearSector{});
    const NearSector &sector = sectors.back();
    for (std::uint32_t r = sector.records; r < sector.end; r += polygon::kSize) {
      if (!isPath(textureOf(core, facts, r))) {
        continue;
      }
      const PackedIndices ids(core.mem_r32(r + polygon::kIndices));
      for (const std::uint32_t id : {ids.first, ids.second, ids.third, ids.fourth}) {
        if (id / 4 < sector.vertices.size()) {
          pathCorners.insert(sector.vertices[id / 4]);
        }
      }
    }
  }
  // Each tuft's place, in placement order, to file it by cell.
  struct Placed {
    Entry entry;
    std::int32_t x = 0;
    std::int32_t z = 0;
  };
  std::vector<Placed> placed;
  std::array<std::uint32_t, static_cast<std::size_t>(Status::Count)> census{};
  const double density = static_cast<double>(psx::config::enh_int(cv_vegetation_density)) / 1.0e6;
  for (const NearSector &sector : sectors) {
    for (std::uint32_t r = sector.records; r < sector.end; r += polygon::kSize) {
      const std::uint32_t texture = textureOf(core, facts, r);
      const bool path = isPath(texture);
      const std::uint32_t colourWord = core.mem_r32(r + polygon::kColours);
      const std::uint32_t colour =
          core.mem_r32(sector.colours + ((colourWord >> 22) & 0x3FCu)) & 0xFFFFFFu;
      if (!path && (texture == 0xFFFFFFFFu || !grows(texture, colour))) {
        continue;
      }
      const PackedIndices ids(core.mem_r32(r + polygon::kIndices));
      const std::array<std::uint32_t, 4> corner{
          ids.first / 4, ids.second / 4, ids.third / 4, ids.fourth / 4};
      if (*std::ranges::max_element(corner) >= sector.vertices.size()) {
        continue;
      }
      Status status = Status::Grown;
      if (path) {
        status = Status::Path;
      } else if (sector.translucent) {
        status = Status::Translucent;
      } else if (std::ranges::any_of(corner, [&](std::uint32_t c) {
                   return pathCorners.contains(sector.vertices[c]);
                 })) {
        status = Status::BesidePath;
      }
      const std::uint32_t pair = textures + texture * facts.recordSize + facts.fullBright;
      const std::uint32_t uv = core.mem_r32(pair);
      const std::uint32_t page = core.mem_r32(pair + 4);
      // A quad is (first, second, third) and (first, third, fourth); a triangle repeats its third.
      const bool quad = !ids.triangle();
      for (std::uint32_t half = 0; half < (quad ? 2u : 1u); ++half) {
        const SectorVertex &a = sector.vertices[corner[0]];
        const SectorVertex &b = sector.vertices[corner[1 + half]];
        const SectorVertex &c = sector.vertices[corner[2 + half]];
        const Source source{.a = {a.x, a.y, a.z},
                            .u = {b.x - a.x, b.y - a.y, b.z - a.z},
                            .v = {c.x - a.x, c.y - a.y, c.z - a.z},
                            .key = mix(r ^ (half << 31)),
                            .colour = colour,
                            .uv = uv,
                            .page = page,
                            .status = status};
        const double ux = source.u[0], uy = source.u[1], uz = source.u[2];
        const double vx = source.v[0], vy = source.v[1], vz = source.v[2];
        const double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
        const double area = std::sqrt(nx * nx + ny * ny + nz * nz) / 2.0;
        const auto n = static_cast<std::uint32_t>(area * density + unit(source.key));
        if (n == 0) {
          continue;
        }
        const auto index = static_cast<std::uint32_t>(sources_.size());
        sources_.push_back(source);
        census[static_cast<std::size_t>(status)] += n;
        for (std::uint32_t k = 0; k < n; ++k) {
          const std::array<float, 2> shares = sharesOf(source, k);
          placed.push_back({.entry = {.source = index, .k = k},
                            .x = along(source, shares, 0),
                            .z = along(source, shares, 2)});
        }
      }
    }
  }
  // Cell order, so a draw builds and visits only the cells within reach of the camera.
  if (placed.empty()) {
    cellStart_.assign(1, 0);
    cellsX_ = cellsZ_ = 0;
  } else {
    const auto [minX, maxX] = std::ranges::minmax(placed | std::views::transform(&Placed::x));
    const auto [minZ, maxZ] = std::ranges::minmax(placed | std::views::transform(&Placed::z));
    originX_ = minX;
    originZ_ = minZ;
    cellsX_ = (maxX - minX) / kCellSize + 1;
    cellsZ_ = (maxZ - minZ) / kCellSize + 1;
    cellStart_.assign(static_cast<std::size_t>(cellsX_ * cellsZ_) + 1, 0);
    for (const Placed &tuft : placed) {
      ++cellStart_[cellOf(tuft.x, tuft.z) + 1];
    }
    std::partial_sum(cellStart_.begin(), cellStart_.end(), cellStart_.begin());
    std::vector<std::uint32_t> next(cellStart_.begin(), cellStart_.end() - 1);
    entries_.resize(placed.size());
    for (const Placed &tuft : placed) {
      entries_[next[cellOf(tuft.x, tuft.z)]++] = tuft.entry;
    }
  }
  cells_.assign(static_cast<std::size_t>(cellsX_) * static_cast<std::size_t>(cellsZ_), {});
  objects_.clear();
  for (std::uint32_t rec = core.mem_r32(facts.objects); facts.objectRadius != nullptr;
       rec += moby_record::kBytes) {
    const auto flag = static_cast<std::int8_t>(core.mem_r8(rec + guest_moby::record::kFlag));
    if (flag == guest_moby::record::kEnd) {
      break;
    }
    const std::uint32_t radius = flag < 0 ? 0 : facts.objectRadius(core, rec);
    if (radius != 0) {
      objects_.push_back(
          {.x = static_cast<std::int32_t>(core.mem_r32(rec + moby_record::kX)),
           .y = static_cast<std::int32_t>(core.mem_r32(rec + moby_record::kY)),
           .z = static_cast<std::int32_t>(core.mem_r32(rec + moby_record::kZ)),
           .radius = static_cast<double>(radius << guest_render_globals::kNearViewShift)});
    }
  }
  // How far a tuft's blades reach from its base point: the farthest tip, in world units.
  const float tallest = kBladeHeightMin + kBladeHeightSpan;
  objectReach_ = static_cast<double>(
      std::hypot(kTuftSpread + kBladeHalfWidth + (kBladeLeanMin + kBladeLeanSpan) * tallest,
                 tallest) *
      static_cast<float>(facts.bladeHeight << guest_render_globals::kNearViewShift));
  ground_.emplace(core, facts.ground);
  const auto tally = [&census](Status status) {
    return census[static_cast<std::size_t>(status)];
  };
  lucent::info("vegetation",
               "level {}: {} tufts on lawn in {}x{} cells from {} face halves ({} on paths, {} "
               "beside a path, {} "
               "translucent); {} collision triangles, {} objects",
               level.level,
               entries_.size(),
               cellsX_,
               cellsZ_,
               sources_.size(),
               tally(Status::Path),
               tally(Status::BesidePath),
               tally(Status::Translucent),
               ground_->triangles(),
               objects_.size());
}

std::size_t Vegetation::cellOf(std::int32_t x, std::int32_t z) const {
  return static_cast<std::size_t>((z - originZ_) / kCellSize) * static_cast<std::size_t>(cellsX_) +
         static_cast<std::size_t>((x - originX_) / kCellSize);
}

void Vegetation::buildCell(std::uint32_t index,
                           psx::present::GroundCover &cover,
                           const VegetationFacts &facts,
                           bool map) {
  const auto size = static_cast<float>(facts.bladeHeight);
  const float half = kBladeHalfWidth * size;
  Cell &cell = cells_[index];
  cell.triangles = {.first = static_cast<std::uint32_t>(cover.triangles.size())};
  constexpr float kMax = std::numeric_limits<float>::max();
  constexpr float kLowest = std::numeric_limits<float>::lowest();
  cell.low = cell.baseLow = {kMax, kMax, kMax};
  cell.high = cell.baseHigh = {kLowest, kLowest, kLowest};
  const auto enclose =
      [](std::array<float, 3> &low, std::array<float, 3> &high, const std::array<float, 3> &point) {
        for (std::size_t axis = 0; axis < 3; ++axis) {
          low[axis] = std::min(low[axis], point[axis]);
          high[axis] = std::max(high[axis], point[axis]);
        }
      };
  std::array<std::uint32_t, static_cast<std::size_t>(Status::Count)> census{};
  for (std::uint32_t at = cellStart_[index]; at < cellStart_[index + 1]; ++at) {
    const Source &source = sources_[entries_[at].source];
    const Tuft tuft = tuftOf(source, entries_[at].k);
    const Status status = grounded(source, tuft.at);
    ++census[static_cast<std::size_t>(status)];
    if (status != Status::Grown && !map) {
      continue;
    }
    const std::uint32_t clut = source.uv >> 16;
    const std::uint32_t page = source.page >> 16;
    auto group = std::ranges::find_if(groups_, [&](const Group &g) {
      return g.clut == clut && g.page == page;
    });
    if (group == groups_.end()) {
      groups_.push_back({.clut = clut, .page = page});
      group = groups_.end() - 1;
    }
    const std::uint32_t colour = map ? kMapTints[static_cast<std::size_t>(status)] : source.colour;
    const std::uint32_t tipColour =
        map ? colour
            : std::min<std::uint32_t>(0xFF, (colour & 0xFF) * 5 / 4) |
                  std::min<std::uint32_t>(0xFF, ((colour >> 8) & 0xFF) * 5 / 4) << 8 |
                  std::min<std::uint32_t>(0xFF, ((colour >> 16) & 0xFF) * 5 / 4) << 16;
    const std::uint32_t base = source.uv & 0xFFFFu;
    const std::array<float, 3> anchor{static_cast<float>(tuft.at[0]),
                                      static_cast<float>(tuft.at[1]),
                                      static_cast<float>(tuft.at[2])};
    const std::array<Blade, kBladesPerTuft> blades = bladesOf(tuft.seed);
    for (std::size_t b = 0; b < blades.size(); ++b) {
      const Blade &blade = blades[b];
      const float height = size * blade.height;
      const float bx = anchor[0] + kTuftSpread * size * blade.cos;
      const float bz = anchor[2] + kTuftSpread * size * blade.sin;
      const float by = anchor[1];
      // The first half stands whole to half the reach and shrinks to nothing at it, so the edge
      // never pops; the second half thins out between kFullTuft and kThinTuft of it.
      const bool first = b < kBladesPerTuft / 2;
      const std::array<std::uint32_t, 3> texels{base + 0x1F00u + blade.column,
                                                base + 0x1F00u + blade.column + 3,
                                                base + 0x0800u + blade.column + 1};
      psx::present::CoverTriangle &triangle = cover.triangles.emplace_back();
      triangle.anchor = anchor;
      triangle.whole = first ? 0.5f : kFullTuft;
      triangle.gone = first ? 1.0f : kThinTuft;
      triangle.group = static_cast<std::uint32_t>(group - groups_.begin());
      triangle.corners = {{
          {.base = {bx - half * blade.sin, by, bz + half * blade.cos},
           .colour = colour,
           .texel = texels[0] & 0xFFFFu},
          {.base = {bx + half * blade.sin, by, bz - half * blade.cos},
           .colour = colour,
           .texel = texels[1] & 0xFFFFu},
          {.base = {bx, by, bz},
           .colour = tipColour,
           .rise = {blade.lean * height * blade.cos, height, blade.lean * height * blade.sin},
           .texel = texels[2] & 0xFFFFu},
      }};
      enclose(cell.baseLow, cell.baseHigh, triangle.corners[0].base);
      for (const psx::present::CoverCorner &corner : triangle.corners) {
        enclose(cell.low,
                cell.high,
                {corner.base[0] + corner.rise[0],
                 corner.base[1] + corner.rise[1],
                 corner.base[2] + corner.rise[2]});
        enclose(cell.low, cell.high, corner.base);
        group->uLow = std::min(group->uLow, corner.texel & 0xFFu);
        group->uHigh = std::max(group->uHigh, corner.texel & 0xFFu);
        group->vLow = std::min(group->vLow, corner.texel >> 8);
        group->vHigh = std::max(group->vHigh, corner.texel >> 8);
      }
    }
  }
  cell.triangles.count = static_cast<std::uint32_t>(cover.triangles.size()) - cell.triangles.first;
  const auto tally = [&census](Status status) {
    return census[static_cast<std::size_t>(status)];
  };
  lucent::debug("vegetation",
                "cell {}: {} tufts grown; dropped {} on no collision, {} on water, {} on a special "
                "surface, {} "
                "steep, {} at objects",
                index,
                tally(Status::Grown),
                tally(Status::Bare),
                tally(Status::Water),
                tally(Status::Special),
                tally(Status::Steep),
                tally(Status::Object));
}

void Vegetation::castShadows(Core &core) {
  const std::optional<std::uint32_t> scene = core.shadowScenes.current();
  if (!scene || scene == castScene_) {
    return;
  }
  castScene_ = scene;
  for (Piece &piece : pieces_) {
    if (piece.cells == 0) {
      continue;
    }
    if (!piece.caster) {
      auto mesh = std::make_shared<psx::present::ShadowMesh>();
      mesh->corners.reserve(3 * piece.cover->triangles.size());
      for (const psx::present::CoverTriangle &triangle : piece.cover->triangles) {
        for (const psx::present::CoverCorner &corner : triangle.corners) {
          mesh->corners.push_back({corner.base[0] + corner.rise[0],
                                   corner.base[1] + corner.rise[1],
                                   corner.base[2] + corner.rise[2]});
        }
      }
      piece.caster = std::move(mesh);
    }
    // The cover's axes are the world's y, z and x.
    core.shadowScenes.place(
        {.mesh = piece.caster, .rotation = {0, 0, 1, 1, 0, 0, 0, 1, 0}, .translation = {}});
  }
}

void Vegetation::dropCell(std::uint32_t index) {
  Cell &cell = cells_[index];
  Piece &piece = pieces_[cell.piece];
  if (--piece.cells == 0) {
    piece = {};
    freePieces_.push_back(cell.piece);
  }
  cell.piece = kNoPiece;
}

void Vegetation::dropCells() {
  for (const std::uint32_t index : builtCells_) {
    dropCell(index);
  }
  builtCells_.clear();
  groups_.clear();
}

float Vegetation::cellGap(std::int32_t cx,
                          std::int32_t cz,
                          const std::array<float, 3> &eye,
                          float spill) const {
  const auto gap = [spill](std::int32_t origin, std::int32_t c, float at) {
    const auto low = static_cast<float>(origin + c * kCellSize) - spill;
    const auto high = static_cast<float>(origin + (c + 1) * kCellSize) + spill;
    return std::max({low - at, 0.0f, at - high});
  };
  return std::hypot(gap(originX_, cx, eye[0]), gap(originZ_, cz, eye[2]));
}

void Vegetation::draw(TerrainFrame &frame, const VegetationFacts &facts) {
  runs_.clear();
  const std::optional<Player> player = std::exchange(player_, std::nullopt);
  Core &core = frame.core;
  if (facts.levels.empty() || psx::config::enh_int(cv_more_vegetation) == 0 ||
      core.shadowScenes.lighting()) {
    return;
  }
  const std::uint32_t levelId = core.mem_r32(facts.levelId);
  // A level without a table still grows lawn; the table only names its paths.
  const auto found = std::ranges::find(facts.levels, levelId, &VegetationLevel::level);
  const VegetationLevel none{.level = levelId};
  const auto level = found == facts.levels.end() ? &none : &*found;
  const std::uint32_t table = core.mem_r32(facts.sectorTable);
  const bool map = lucent::channel_on("vegetationmap");
  lucent::perf::OperationMeter &meter = core.game->perf.operations();
  if (!placeWork_) {
    placeWork_ = meter.operation("vegetation-place");
    buildWork_ = meter.operation("vegetation-build");
  }
  if (levelId != placedLevel_ || table != placedTable_) {
    const lucent::perf::OperationMeter::Scope work(meter, *placeWork_);
    dropCells();
    place(core, facts, *level);
    placedLevel_ = levelId;
    placedTable_ = table;
  }
  if (map != placedMap_) {
    dropCells();
    placedMap_ = map;
  }
  if (entries_.empty()) {
    return;
  }
  // An Object: a blade paints over what the ordering table drew before its bin's anchor and writes
  // its depth, as the guest's own bucket order has it.
  core.depthTest.mark(kBladeSite, psx::present::DepthOrder::Object);
  const float reach = static_cast<float>(psx::config::enh_int(cv_vegetation_distance));
  const psx::gte::RotationWords rw = frame.rotation();
  const auto element = [&rw](std::uint32_t index) {
    const std::uint32_t word = rw[index / 2];
    return static_cast<float>(
        static_cast<std::int16_t>(index % 2 == 0 ? word & 0xFFFFu : word >> 16));
  };
  // R11 R12 R13 / R21 R22 R23 / R31 R32 R33, 4.12 fixed point.
  std::array<float, 9> rot{};
  for (std::uint32_t i = 0; i < 9; ++i) {
    rot[i] = element(i) / 4096.0f;
  }
  const std::array<float, 3> camera{
      static_cast<float>(static_cast<std::int32_t>(frame.positionWord(0)) >>
                         guest_render_globals::kNearViewShift),
      static_cast<float>(static_cast<std::int32_t>(frame.positionWord(1)) >>
                         guest_render_globals::kNearViewShift),
      static_cast<float>(static_cast<std::int32_t>(frame.positionWord(2)) >>
                         guest_render_globals::kNearViewShift)};
  // The detail pass's view of a vertex (guest_terrain_mesh.cpp SectorProjector): R (cam1 - x,
  // cam2 - y, z - cam0), so the view is R' p + R (cam1, cam2, -cam0) with R's first two columns
  // negated.
  psx::present::SceneCamera view;
  for (std::size_t r = 0; r < 3; ++r) {
    view.rotation[r * 3] = -rot[r * 3];
    view.rotation[r * 3 + 1] = -rot[r * 3 + 1];
    view.rotation[r * 3 + 2] = rot[r * 3 + 2];
    view.translation[r] =
        rot[r * 3] * camera[1] + rot[r * 3 + 1] * camera[2] - rot[r * 3 + 2] * camera[0];
  }
  view.focal = static_cast<float>(core.gte().readControl(psx::gte::kH) & 0xFFFFu);
  view.centreX =
      static_cast<float>(static_cast<std::int32_t>(core.gte().readControl(psx::gte::kOfx))) /
      65536.0f;
  view.centreY =
      static_cast<float>(static_cast<std::int32_t>(core.gte().readControl(psx::gte::kOfy))) /
      65536.0f;
  const std::array<float, 3> eye{camera[1], camera[2], camera[0]};
  const auto viewOf = [&view](float x, float y, float z) {
    std::array<float, 3> out{};
    for (std::size_t r = 0; r < 3; ++r) {
      out[r] = view.rotation[r * 3] * x + view.rotation[r * 3 + 1] * y +
               view.rotation[r * 3 + 2] * z + view.translation[r];
    }
    return out;
  };
  // The drawn window (the title's margins and rows): a cell wholly past it is not drawn.
  const auto left = static_cast<float>(frame.bounds.left());
  const auto right = static_cast<float>(frame.bounds.right());
  const auto top = static_cast<float>(frame.bounds.topRow());
  const auto bottom = static_cast<float>(frame.bounds.bottomRow());
  const auto cellRange = [&](std::int32_t origin, std::int32_t cells, float centre) {
    const auto lo = static_cast<std::int32_t>(std::floor((centre - reach - origin) / kCellSize));
    const auto hi = static_cast<std::int32_t>(std::floor((centre + reach - origin) / kCellSize));
    return std::pair{std::max(lo, 0), std::min(hi, cells - 1)};
  };
  const auto [firstX, lastX] = cellRange(originX_, cellsX_, eye[0]);
  const auto [firstZ, lastZ] = cellRange(originZ_, cellsZ_, eye[2]);
  // A cell's blades lie within this of its square across the ground (vertex units).
  const float spill = (kTuftSpread + kBladeHalfWidth +
                       (kBladeLeanMin + kBladeLeanSpan) * (kBladeHeightMin + kBladeHeightSpan)) *
                          static_cast<float>(facts.bladeHeight) +
                      1.0f;
  // The cells newly within reach are built, as one piece; built cells well past it are dropped.
  {
    const lucent::perf::OperationMeter::Scope work(meter, buildWork_);
    std::shared_ptr<psx::present::GroundCover> fresh;
    const auto built = builtCells_.size();
    for (std::int32_t cz = firstZ; cz <= lastZ; ++cz) {
      for (std::int32_t cx = firstX; cx <= lastX; ++cx) {
        const auto index = static_cast<std::uint32_t>(cz * cellsX_ + cx);
        if (cells_[index].piece == kNoPiece && cellStart_[index + 1] != cellStart_[index] &&
            cellGap(cx, cz, eye, spill) < reach) {
          if (!fresh) {
            fresh = std::make_shared<psx::present::GroundCover>();
          }
          buildCell(index, *fresh, facts, map);
          builtCells_.push_back(index);
        }
      }
    }
    if (builtCells_.size() != built) {
      std::uint32_t piece = static_cast<std::uint32_t>(pieces_.size());
      if (freePieces_.empty()) {
        pieces_.emplace_back();
      } else {
        piece = freePieces_.back();
        freePieces_.pop_back();
      }
      pieces_[piece] = {.cover = std::move(fresh),
                        .cells = static_cast<std::uint32_t>(builtCells_.size() - built)};
      for (auto at = builtCells_.begin() + static_cast<std::ptrdiff_t>(built);
           at != builtCells_.end();
           ++at) {
        cells_[*at].piece = piece;
      }
      lucent::debug("vegetation",
                    "built {} cells, {} triangles; {} pieces",
                    builtCells_.size() - built,
                    pieces_[piece].cover->triangles.size(),
                    pieces_.size() - freePieces_.size());
      const float keep = reach + 2.0f * static_cast<float>(kCellSize);
      std::erase_if(builtCells_, [&](std::uint32_t index) {
        const auto cx = static_cast<std::int32_t>(index % static_cast<std::uint32_t>(cellsX_));
        const auto cz = static_cast<std::int32_t>(index / static_cast<std::uint32_t>(cellsX_));
        if (cellGap(cx, cz, eye, spill) < keep) {
          return false;
        }
        dropCell(index);
        return true;
      });
    }
  }
  castShadows(core);
  // The player in the cover's axes, and the bins his tufts lie in: from his nearest packet's to one
  // past his far side.
  const std::array<float, 3> stands = playerAt(core, facts);
  constexpr float kBinDepth = 32.0f;
  std::uint32_t playerEnd = 0;
  if (player) {
    const float farSide = viewOf(stands[0], stands[1], stands[2])[2] + kPlayerReach;
    playerEnd = std::min(static_cast<std::uint32_t>(std::max(farSide, 0.0f) / kBinDepth) + 1,
                         depth_bins::kBins);
  }
  seen_.clear();
  for (std::int32_t cz = firstZ; cz <= lastZ; ++cz) {
    for (std::int32_t cx = firstX; cx <= lastX; ++cx) {
      const auto index = static_cast<std::uint32_t>(cz * cellsX_ + cx);
      const Cell &cell = cells_[index];
      if (cell.piece == kNoPiece || cell.triangles.count == 0) {
        continue;
      }
      float gap = 0.0f;
      for (std::size_t axis = 0; axis < 3; ++axis) {
        const float d = std::max({cell.low[axis] - eye[axis], 0.0f, eye[axis] - cell.high[axis]});
        gap += d * d;
      }
      if (gap >= reach * reach) {
        continue;
      }
      Seen seen{.cell = index,
                .near = std::numeric_limits<float>::max(),
                .far = std::numeric_limits<float>::lowest(),
                .bound = {std::numeric_limits<float>::max(),
                          std::numeric_limits<float>::max(),
                          std::numeric_limits<float>::lowest(),
                          std::numeric_limits<float>::lowest()}};
      // Its blades sort by their first base corners' depth; they reach the screen within its box.
      const auto boxCorner =
          [](const std::array<float, 3> &low, const std::array<float, 3> &high, std::size_t k) {
            return std::array<float, 3>{(k & 1) != 0 ? high[0] : low[0],
                                        (k & 2) != 0 ? high[1] : low[1],
                                        (k & 4) != 0 ? high[2] : low[2]};
          };
      std::array<std::array<float, 3>, 8> corners{};
      float boxNear = std::numeric_limits<float>::max();
      for (std::size_t k = 0; k < corners.size(); ++k) {
        const std::array<float, 3> base = boxCorner(cell.baseLow, cell.baseHigh, k);
        const float depth = viewOf(base[0], base[1], base[2])[2];
        seen.near = std::min(seen.near, depth);
        seen.far = std::max(seen.far, depth);
        const std::array<float, 3> box = boxCorner(cell.low, cell.high, k);
        corners[k] = viewOf(box[0], box[1], box[2]);
        boxNear = std::min(boxNear, corners[k][2]);
      }
      if (seen.far < kNearDepth) {
        continue;
      }
      if (boxNear >= kNearDepth) {
        for (const std::array<float, 3> &p : corners) {
          const float sx = view.centreX + view.focal * p[0] / p[2];
          const float sy = view.centreY + view.focal * p[1] / p[2];
          seen.bound = {std::min(seen.bound[0], sx),
                        std::min(seen.bound[1], sy),
                        std::max(seen.bound[2], sx),
                        std::max(seen.bound[3], sy)};
        }
      } else {
        seen.bound = {left, top, right, bottom};
      }
      seen.bound = {std::max(seen.bound[0], left),
                    std::max(seen.bound[1], top),
                    std::min(seen.bound[2] + 1.0f, right),
                    std::min(seen.bound[3] + 1.0f, bottom)};
      if (seen.bound[0] >= seen.bound[2] || seen.bound[1] >= seen.bound[3]) {
        continue;
      }
      const auto across = [&](std::size_t axis) {
        return std::max({cell.low[axis] - stands[axis], 0.0f, stands[axis] - cell.high[axis]});
      };
      seen.aboutPlayer = player && std::hypot(across(0), across(2)) < kPlayerReach;
      seen_.push_back(seen);
    }
  }
  if (seen_.empty()) {
    return;
  }
  // Farthest first: a run draws the cells its depth spans from its far side in.
  std::ranges::sort(seen_, [](const Seen &a, const Seen &b) {
    return a.far != b.far ? a.far > b.far : a.cell < b.cell;
  });
  float extent = 0.0f;
  viewCells_.clear();
  viewCovers_.clear();
  viewPiece_.assign(pieces_.size(), kNoPiece);
  for (const Seen &seen : seen_) {
    extent = std::max(extent, seen.far - seen.near);
  }
  // A blade sorts by its first base corner's view depth as the guest's terrain does (polygonBin of
  // four times it): bin b holds depths [kBinDepth b, kBinDepth (b + 1)).
  const auto binOf = [](float depth) {
    return std::min(polygonBin(4 * static_cast<std::uint32_t>(std::max(depth, 0.0f)), 0),
                    depth_bins::kBins - 1);
  };
  std::array<bool, depth_bins::kBins> reached{};
  for (const Seen &seen : seen_) {
    for (std::uint32_t b = binOf(seen.near); b <= binOf(seen.far); ++b) {
      reached[b] = true;
    }
  }
  // The anchor of each bin: the first packet at or past it. A blade stays in its own bin, so it
  // paints where the guest's ordering table puts the terrain of that depth.
  std::array<std::uint32_t, depth_bins::kBins> anchors{};
  std::array<bool, depth_bins::kBins> anchorKnown{};
  const auto anchorOf = [&](std::uint32_t bin) {
    if (!anchorKnown[bin]) {
      anchorKnown[bin] = true;
      for (std::uint32_t b = bin; b < depth_bins::kBins && anchors[bin] == 0; ++b) {
        anchors[bin] = frame.memory.mem_r32(frame.markSlot(b));
      }
    }
    return anchors[bin];
  };
  // The cells `takes` admits, drawn in the bins [nearest, deepest] after `anchor`.
  struct Stretch {
    std::uint32_t anchor = 0;
    std::uint32_t nearest = 0;
    std::uint32_t deepest = 0;
    bool tested = false;
  };
  const auto addRun = [&](const Stretch &stretch, auto &&takes) {
    const float nearDepth = kBinDepth * static_cast<float>(stretch.nearest);
    const float farDepth = stretch.deepest == depth_bins::kBins - 1
                               ? std::numeric_limits<float>::infinity()
                               : kBinDepth * static_cast<float>(stretch.deepest + 1);
    // The cells whose depths overlap its own, farthest first: each run lists its own, so a cell
    // reaches the GPU once for each run it can draw in.
    const auto first = std::ranges::partition_point(seen_, [&](const Seen &s) {
      return s.far >= farDepth + extent;
    });
    const auto end = std::ranges::partition_point(seen_, [&](const Seen &s) {
      return s.far >= nearDepth;
    });
    std::array<float, 4> bound{std::numeric_limits<float>::max(),
                               std::numeric_limits<float>::max(),
                               std::numeric_limits<float>::lowest(),
                               std::numeric_limits<float>::lowest()};
    const auto firstCell = static_cast<std::uint32_t>(viewCells_.size());
    for (auto at = first; at < end; ++at) {
      if (at->near < farDepth && takes(*at)) {
        const Cell &cell = cells_[at->cell];
        if (viewPiece_[cell.piece] == kNoPiece) {
          viewPiece_[cell.piece] = static_cast<std::uint32_t>(viewCovers_.size());
          viewCovers_.push_back(pieces_[cell.piece].cover);
        }
        viewCells_.push_back({.cover = viewPiece_[cell.piece],
                              .first = cell.triangles.first,
                              .count = cell.triangles.count});
        bound = {std::min(bound[0], at->bound[0]),
                 std::min(bound[1], at->bound[1]),
                 std::max(bound[2], at->bound[2]),
                 std::max(bound[3], at->bound[3])};
      }
    }
    if (bound[0] >= bound[2]) {
      return;
    }
    runs_.push_back({.anchor = stretch.anchor,
                     .run = {.firstCell = firstCell,
                             .cells = static_cast<std::uint32_t>(viewCells_.size()) - firstCell,
                             .tested = stretch.tested,
                             .nearDepth = nearDepth,
                             .farDepth = farDepth,
                             .bound = bound}});
  };
  // One run for each stretch of reached bins sharing an anchor, deepest (first walked) first. After
  // the player's packets the tufts about him are drawn again, over his pixels alone.
  for (std::uint32_t b = depth_bins::kBins; b-- > 0;) {
    if (reached[b] && anchorOf(b) != 0) {
      const std::uint32_t anchor = anchorOf(b);
      const std::uint32_t deepest = b;
      while (b > 0 && reached[b - 1] && anchorOf(b - 1) == anchor &&
             !(player && b == player->bin)) {
        --b;
      }
      addRun({.anchor = anchor, .nearest = b, .deepest = deepest}, [](const Seen &) {
        return true;
      });
    }
    if (player && b == player->bin && b < playerEnd && anchorOf(b) != 0) {
      addRun({.anchor = anchorOf(b), .nearest = b, .deepest = playerEnd - 1, .tested = true},
             [](const Seen &seen) {
               return seen.aboutPlayer;
             });
    }
  }
  if (runs_.empty()) {
    return;
  }
  psx::present::CoverView shown{.covers = viewCovers_,
                                .camera = view,
                                .eye = eye,
                                .reach = reach,
                                .nearest = kNearDepth,
                                .nearer = player ? player->nearer : 0.0f,
                                .cells = viewCells_};
  move(core, facts, shown);
  view_ = core.coverViews.add(std::move(shown));
  for (Run &run : runs_) {
    run.run.view = view_;
  }
  // Blades in the cells seen, and the candidates the runs hand the GPU.
  std::size_t blades = 0;
  std::size_t candidates = 0;
  if (kVegetationChannel.enabled()) {
    for (const Seen &seen : seen_) {
      blades += cells_[seen.cell].triangles.count;
    }
    for (const psx::present::CoverCell &cell : viewCells_) {
      candidates += cell.count;
    }
  }
  lucent::debug("vegetation",
                "camera ({}, {}, {}): {} cells seen, {} runs, {} triangles seen, {} candidates",
                camera[0],
                camera[1],
                camera[2],
                seen_.size(),
                runs_.size(),
                blades,
                candidates);
}

// The player's world x, y, z are the cover's z, x and y, a quarter the scale.
std::array<float, 3> Vegetation::playerAt(Core &core, const VegetationFacts &facts) {
  if (facts.player == 0) {
    return {};
  }
  const auto axis = [&core, &facts](std::uint32_t offset) {
    return static_cast<float>(guest_word::asSigned(guest_word::sra(
        core.mem_r32(facts.player + offset), guest_render_globals::kNearViewShift)));
  };
  return {axis(4), axis(8), axis(0)};
}

void Vegetation::move(Core &core, const VegetationFacts &facts, psx::present::CoverView &view) {
  constexpr float kPhasePerField = 0.045f;
  const std::uint64_t field = core.game->timing.displayField();
  view.wind = {
      static_cast<float>(std::fmod(static_cast<double>(field) * kPhasePerField, 6283.185307)),
      kSwayAmplitude,
      0.0f,
      0.0f};
  if (facts.player == 0) {
    return;
  }
  const auto size = static_cast<float>(facts.bladeHeight);
  const std::array<float, 3> here = playerAt(core, facts);
  const auto flat = [](const std::array<float, 3> &a, const std::array<float, 3> &b) {
    return std::hypot(a[0] - b[0], a[2] - b[2]);
  };
  if (!trail_.empty() &&
      (flat(trail_.back().at, here) > 40.0f * size || field < trail_.back().field)) {
    trail_.clear();
  }
  if (trail_.empty() ||
      (field != trail_.back().field && flat(trail_.back().at, here) > kFootStep * size)) {
    trail_.push_back({.at = here, .field = field});
    if (trail_.size() >= psx::present::kCoverFeet) {
      trail_.erase(trail_.begin());
    }
  }
  view.bend = {kBendRadius * size, kBendLean, kBendSink, 0.0f};
  std::size_t foot = 0;
  for (const Foot &past : trail_) {
    const float age = static_cast<float>(field - std::min(field, past.field)) / kTrailFields;
    const float press = std::clamp(1.0f - age, 0.0f, 1.0f);
    view.feet[foot++] = {past.at[0], past.at[1], past.at[2], press};
  }
  view.feet[foot] = {here[0], here[1], here[2], 1.0f};
}

void Vegetation::link(Core &core, std::uint32_t root) {
  if (runs_.empty()) {
    return;
  }
  // A table flattened before and never walked keeps no stale tufts.
  core.hostPackets.discard(root);
  using psx::gpu::HostEntryWords;
  // The scene and its groups' templates go first, where the walk meets the deepest run: each
  // template a point (no area) naming its group's page, CLUT and the texels its blades span.
  const std::uint32_t first = runs_.front().anchor;
  const auto scene = HostEntryWords::coverScene(
      {.view = view_, .groups = static_cast<std::uint32_t>(groups_.size())});
  core.hostPackets.insertAfter(
      core,
      root,
      first,
      psx::gpu::PacketBuffer<HostEntryWords::kCoverSceneWords>(std::span(scene)).view(),
      kBladeSite);
  std::vector<psx::gpu::HostTriangle> templates;
  const psx::gte::ProjectedVertex point = psx::gte::ProjectedVertex::nearest(
      GtePlace{.x = 0.0f, .y = 0.0f, .z = kNearDepth, .back = 0.0f, .model = kBladeSite});
  for (const Group &group : groups_) {
    templates.push_back({.corner = {point, point, point},
                         .colour = {0x808080u, 0x808080u, 0x808080u},
                         .texel = {static_cast<std::uint16_t>(group.uLow | (group.vLow << 8)),
                                   static_cast<std::uint16_t>(group.uHigh | (group.vHigh << 8)),
                                   static_cast<std::uint16_t>(group.uLow | (group.vHigh << 8))},
                         .clut = static_cast<std::uint16_t>(group.clut),
                         .texPage = static_cast<std::uint16_t>(group.page)});
  }
  core.hostPackets.insertTrianglesAfter(core, root, first, templates, kBladeSite);
  for (const Run &run : runs_) {
    const auto words = HostEntryWords::coverRun(run.run);
    core.hostPackets.insertAfter(
        core,
        root,
        run.anchor,
        psx::gpu::PacketBuffer<HostEntryWords::kCoverRunWords>(std::span(words)).view(),
        kBladeSite);
  }
  runs_.clear();
}

} // namespace spyro::guest_terrain
