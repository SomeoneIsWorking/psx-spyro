#include "render/terrain/lawn_placement.h"

#include "core.h"
#include "gpu_device.h"
#include "render/field/guest_moby_visibility.h"
#include "render/field/guest_render_globals.h"
#include "render/field/moby_record.h"
#include "render/terrain/guest_terrain_polygon.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>
#include <tuple>
#include <utility>

namespace spyro::guest_terrain {
namespace {

// The lawn's numbers, in its units: a blade is 5 to 14 of them high (cover.vert), a title's
// bladeHeight this many.
constexpr float kUnitsPerBlade = 18.3f;
// A tuft stands about every kSpacing, its blades within kSpread of it, so neighbours overlap.
constexpr float kSpacing = 20.0f;
constexpr float kSpread = 15.0f;
// Ground climbing more than this holds no lawn: a hedge, a wall's foot.
constexpr float kSteepest = psx::present::CoverTuft::kSteepest;
// The most a face's low-detail mesh lies off it, and where a tuft goes that has none.
constexpr float kFarGap = 80.0f;
constexpr float kUnderFar = -400.0f;
// A patch's side, and a caster's.
constexpr float kPatch = 128.0f;
constexpr float kCasterSide = 512.0f;
constexpr std::uint32_t kCastBlades = 5;
constexpr std::uint32_t kBlockTexels = 8;
// The map's tints by status: grown green, no collision white, path yellow, translucent cyan, water
// blue, special magenta, at an object dark grey.
constexpr std::array<std::uint32_t, static_cast<std::size_t>(LawnStatus::Count)> kMapTints{
    0x10FF10u, 0xFFFFFFu, 0x00E0FFu, 0xFFFF00u, 0xFF4020u, 0xFF00FFu, 0x303030u};

std::uint32_t mix(std::uint32_t value) {
  value += 0x9E3779B9u;
  value = (value ^ (value >> 16)) * 0x85EBCA6Bu;
  value = (value ^ (value >> 13)) * 0xC2B2AE35u;
  return value ^ (value >> 16);
}

float unit(std::uint32_t value) {
  return static_cast<float>(value >> 8) / static_cast<float>(1u << 24);
}

std::uint32_t seedOf(std::int32_t x, std::int32_t z) {
  return mix(static_cast<std::uint32_t>(x) ^ mix(static_cast<std::uint32_t>(z)));
}

// Smooth noise over the lattice, 0 to 1.
float noise(float x, float z) {
  const float fx = std::floor(x);
  const float fz = std::floor(z);
  const auto ix = static_cast<std::int32_t>(fx);
  const auto iz = static_cast<std::int32_t>(fz);
  const float u = (x - fx) * (x - fx) * (3.0f - 2.0f * (x - fx));
  const float v = (z - fz) * (z - fz) * (3.0f - 2.0f * (z - fz));
  return std::lerp(std::lerp(unit(seedOf(ix, iz)), unit(seedOf(ix + 1, iz)), u),
                   std::lerp(unit(seedOf(ix, iz + 1)), unit(seedOf(ix + 1, iz + 1)), u),
                   v);
}

std::uint32_t textureOf(Core &core, const VegetationFacts &facts, std::uint32_t record) {
  if (facts.textureByte) {
    const std::uint8_t byte = core.mem_r8(record + polygon::kLinks);
    return byte == 0xFFu ? 0xFFFFFFFFu : byte & 0x7Fu;
  }
  return core.mem_r32(record + polygon::kDraw) & kTextureRecordMask;
}

std::array<float, 3> colourOf(std::uint32_t word) {
  return {static_cast<float>(word & 0xFFu),
          static_cast<float>((word >> 8) & 0xFFu),
          static_cast<float>((word >> 16) & 0xFFu)};
}

std::uint32_t wordOf(const std::array<float, 3> &colour) {
  std::uint32_t word = 0;
  for (std::size_t c = 0; c < 3; ++c) {
    word |= static_cast<std::uint32_t>(std::clamp(colour[c], 0.0f, 255.0f)) << (8 * c);
  }
  return word;
}

// Whether a ground's colour is lawn: green well above red and blue.
bool lawnColour(const std::array<float, 3> &ground) {
  return ground[1] > 40.0f && ground[1] > 1.15f * ground[0] && ground[1] > 1.25f * ground[2];
}

// Where a near polygon's corners lie on its texture's square, in PackedIndices order (the detail
// passes' UV words): a quad's, and a triangle's by the corner it drops.
using Square = std::array<float, 2>;
constexpr std::array<Square, 4> kQuadSquare{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
constexpr std::array<std::array<Square, 3>, 4> kTriangleSquare{{
    {{{0, 0}, {1, 0}, {0, 1}}},
    {{{1, 0}, {1, 1}, {0, 0}}},
    {{{1, 1}, {0, 1}, {1, 0}}},
    {{{0, 1}, {0, 0}, {1, 1}}},
}};

} // namespace

LawnPlacement::Tile
LawnPlacement::tileOf(std::span<const std::uint16_t> vram, std::uint32_t uv, std::uint32_t page) {
  constexpr std::uint32_t kWidth = 1024;
  const std::uint32_t tpage = page >> 16;
  const std::uint32_t clut = uv >> 16;
  const std::uint32_t mode = (tpage >> 7) & 3u;
  const std::uint32_t px = (tpage & 0xFu) * 64u;
  const std::uint32_t py = ((tpage >> 4) & 1u) * 256u;
  const std::uint32_t cx = (clut & 0x3Fu) * 16u;
  const std::uint32_t cy = (clut >> 6) & 0x1FFu;
  const auto texel = [&](std::uint32_t i, std::uint32_t j) -> std::uint32_t {
    const std::uint32_t u = ((uv & 0xFFu) + i) & 0xFFu;
    const std::uint32_t y = (py + ((((uv >> 8) & 0xFFu) + j) & 0xFFu)) & 511u;
    if (mode == 2) {
      return vram[y * kWidth + ((px + u) & (kWidth - 1))];
    }
    const std::uint16_t word =
        vram[y * kWidth + ((px + (mode == 0 ? u / 4 : u / 2)) & (kWidth - 1))];
    const std::uint32_t index =
        mode == 0 ? (word >> (4 * (u & 3u))) & 0xFu : (word >> (8 * (u & 1u))) & 0xFFu;
    return vram[(cy & 511u) * kWidth + ((cx + index) & (kWidth - 1))];
  };
  Tile tile;
  for (std::size_t block = 0; block < tile.size(); ++block) {
    const std::uint32_t left = static_cast<std::uint32_t>(block % kBlocks) * kBlockTexels;
    const std::uint32_t top = static_cast<std::uint32_t>(block / kBlocks) * kBlockTexels;
    Colour sum{};
    float opaque = 0.0f;
    for (std::uint32_t j = 0; j < kBlockTexels; j += 2) {
      for (std::uint32_t i = 0; i < kBlockTexels; i += 2) {
        if (const std::uint32_t colour = texel(left + i, top + j); colour != 0) {
          sum[0] += static_cast<float>(colour & 31u);
          sum[1] += static_cast<float>((colour >> 5) & 31u);
          sum[2] += static_cast<float>((colour >> 10) & 31u);
          opaque += 1.0f;
        }
      }
    }
    if (opaque >= 8.0f) {
      tile[block] = Colour{sum[0] / opaque, sum[1] / opaque, sum[2] / opaque};
    }
  }
  return tile;
}

std::optional<LawnPlacement::FacePoint> LawnPlacement::pointAt(const Face &face, float x, float z) {
  using Vector = std::array<float, 3>;
  const auto corner = [&face](std::size_t v) {
    return Vector{static_cast<float>(face.corner[v].x),
                  static_cast<float>(face.corner[v].y),
                  static_cast<float>(face.corner[v].z)};
  };
  const Vector a = corner(0);
  const Vector b = corner(1);
  const Vector d = corner(face.corners - 1);
  Vector ab{};
  Vector ad{};
  Vector bend{};
  for (std::size_t axis = 0; axis < 3; ++axis) {
    ab[axis] = b[axis] - a[axis];
    ad[axis] = d[axis] - a[axis];
    bend[axis] = face.corners == 4 ? corner(2)[axis] - b[axis] - ad[axis] : 0.0f;
  }
  // Newton's steps to the shares of its sides; a triangle's are exact after one.
  float s = face.corners == 4 ? 0.5f : 0.0f;
  float t = s;
  Vector alongS{};
  Vector alongT{};
  float turn = 0.0f;
  for (int step = 0; step < (face.corners == 4 ? 4 : 1); ++step) {
    for (std::size_t axis = 0; axis < 3; ++axis) {
      alongS[axis] = ab[axis] + t * bend[axis];
      alongT[axis] = ad[axis] + s * bend[axis];
    }
    turn = alongS[0] * alongT[2] - alongS[2] * alongT[0];
    if (std::abs(turn) < 1.0f) {
      return std::nullopt;
    }
    const float px = x - (a[0] + s * ab[0] + t * ad[0] + s * t * bend[0]);
    const float pz = z - (a[2] + s * ab[2] + t * ad[2] + s * t * bend[2]);
    s += (px * alongT[2] - pz * alongT[0]) / turn;
    t += (alongS[0] * pz - alongS[2] * px) / turn;
  }
  if (!(s >= 0.0f && t >= 0.0f && (face.corners == 4 ? s <= 1.0f && t <= 1.0f : s + t <= 1.0f))) {
    return std::nullopt;
  }
  FacePoint point;
  point.slope = {(alongS[1] * alongT[2] - alongS[2] * alongT[1]) / turn,
                 (alongS[0] * alongT[1] - alongS[1] * alongT[0]) / turn};
  point.shares =
      face.corners == 4
          ? std::array<float, 4>{(1.0f - s) * (1.0f - t), s * (1.0f - t), s * t, (1.0f - s) * t}
          : std::array<float, 4>{1.0f - s - t, s, t, 0.0f};
  return point;
}

// Its surface at `at` nearest in height, none where it lies nowhere near.
std::optional<LawnPlacement::FarGround> LawnPlacement::farGround(
    const std::vector<const FarTriangle *> &mesh, const std::array<float, 3> &at, float near) {
  std::optional<FarGround> ground;
  for (const FarTriangle *triangle : mesh) {
    const auto &[a, b, c] = triangle->corner;
    const auto ux = static_cast<float>(b.x - a.x), uz = static_cast<float>(b.z - a.z);
    const auto vx = static_cast<float>(c.x - a.x), vz = static_cast<float>(c.z - a.z);
    const float area = ux * vz - uz * vx;
    const float px = at[0] - static_cast<float>(a.x);
    const float pz = at[2] - static_cast<float>(a.z);
    const float s = (px * vz - pz * vx) / area;
    const float t = (ux * pz - uz * px) / area;
    if (!(s >= 0.0f && t >= 0.0f && s + t <= 1.0f)) {
      continue;
    }
    const float lift = static_cast<float>(a.y) + s * static_cast<float>(b.y - a.y) +
                       t * static_cast<float>(c.y - a.y) - at[1];
    if (std::abs(lift) < near) {
      near = std::abs(lift);
      ground = {.lift = lift};
      const Colour first = colourOf(triangle->colour[0]);
      const Colour second = colourOf(triangle->colour[1]);
      const Colour third = colourOf(triangle->colour[2]);
      for (std::size_t channel = 0; channel < 3; ++channel) {
        ground->colour[channel] =
            (1.0f - s - t) * first[channel] + s * second[channel] + t * third[channel];
      }
    }
  }
  return ground;
}

LawnStatus LawnPlacement::statusAt(const Face &face,
                                   const std::array<float, 3> &at,
                                   const std::vector<const Object *> &near) const {
  if (face.path) {
    return LawnStatus::Path;
  }
  if (face.translucent) {
    return LawnStatus::Translucent;
  }
  // The packing's z, x and height are the world's x, y and z, each a quarter of its scale_.
  constexpr auto kWorld = static_cast<float>(1u << guest_render_globals::kNearViewShift);
  const auto x = static_cast<std::int32_t>(at[2] * kWorld);
  const auto y = static_cast<std::int32_t>(at[0] * kWorld);
  const auto z = static_cast<std::int32_t>(at[1] * kWorld);
  if (std::ranges::any_of(near, [&](const Object *o) {
        return std::hypot(x - o->x, y - o->y, z - o->z) < o->radius;
      })) {
    return LawnStatus::Object;
  }
  switch (ground_.at(x, y, z)) {
  // Past the collision lies scenery, its hills lawn too.
  case VegetationGround::Kind::Ground:
  case VegetationGround::Kind::None:
    break;
  case VegetationGround::Kind::Bare:
    return LawnStatus::Bare;
  case VegetationGround::Kind::Water:
    return LawnStatus::Water;
  case VegetationGround::Kind::Special:
    return LawnStatus::Special;
  }
  return LawnStatus::Grown;
}

void LawnPlacement::spanLattice(const std::vector<NearSector> &sectors) {
  std::int32_t lastX = std::numeric_limits<std::int32_t>::min();
  std::int32_t lastZ = lastX;
  firstX_ = firstZ_ = std::numeric_limits<std::int32_t>::max();
  for (const NearSector &sector : sectors) {
    for (const SectorVertex &v : sector.vertices) {
      firstX_ = std::min(firstX_, cellOf(v.x) - 2);
      lastX = std::max(lastX, cellOf(v.x) + 2);
      firstZ_ = std::min(firstZ_, cellOf(v.z) - 2);
      lastZ = std::max(lastZ, cellOf(v.z) + 2);
    }
  }
  if (lastX >= firstX_) {
    cellsX_ = lastX - firstX_ + 1;
    lattice_.assign(
        static_cast<std::size_t>(cellsX_) * static_cast<std::size_t>(lastZ - firstZ_ + 1), -1);
  }
}

std::int32_t LawnPlacement::cellOf(std::int32_t v) const {
  return static_cast<std::int32_t>(std::floor(static_cast<float>(v) / spacing_));
}

void LawnPlacement::standOn(const Face &face) {
  const std::span<const SectorVertex> corners(face.corner.data(), face.corners);
  const auto [minX, maxX] = std::ranges::minmax(corners | std::views::transform(&SectorVertex::x));
  const auto [minY, maxY] = std::ranges::minmax(corners | std::views::transform(&SectorVertex::y));
  const auto [minZ, maxZ] = std::ranges::minmax(corners | std::views::transform(&SectorVertex::z));
  constexpr std::int32_t kWorld = 1 << guest_render_globals::kNearViewShift;
  std::vector<const Object *> near;
  for (const Object &o : objects_) {
    const double r = o.radius;
    if (o.x + r >= minZ * kWorld && o.x - r <= maxZ * kWorld && o.y + r >= minX * kWorld &&
        o.y - r <= maxX * kWorld && o.z + r >= minY * kWorld && o.z - r <= maxY * kWorld) {
      near.push_back(&o);
    }
  }
  std::vector<const FarTriangle *> under;
  for (const FarTriangle &triangle : farMeshes_[face.sector]) {
    const auto [lowX, highX] =
        std::minmax({triangle.corner[0].x, triangle.corner[1].x, triangle.corner[2].x});
    const auto [lowZ, highZ] =
        std::minmax({triangle.corner[0].z, triangle.corner[1].z, triangle.corner[2].z});
    if (lowX <= maxX && highX >= minX && lowZ <= maxZ && highZ >= minZ) {
      under.push_back(&triangle);
    }
  }
  for (std::int32_t cz = cellOf(minZ); cz <= cellOf(maxZ); ++cz) {
    for (std::int32_t cx = cellOf(minX); cx <= cellOf(maxX); ++cx) {
      const std::uint32_t seed = seedOf(cx, cz);
      const float x = spacing_ * (static_cast<float>(cx) + 0.12f + 0.76f * unit(seed));
      const float z = spacing_ * (static_cast<float>(cz) + 0.12f + 0.76f * unit(mix(seed)));
      const std::optional<FacePoint> point = pointAt(face, x, z);
      if (!point || std::hypot(point->slope[0], point->slope[1]) > kSteepest) {
        continue;
      }
      const auto over = [&point](const auto &of) {
        float sum = 0.0f;
        for (std::size_t v = 0; v < point->shares.size(); ++v) {
          sum += point->shares[v] * of(v);
        }
        return sum;
      };
      const auto block = [&](std::size_t axis) {
        const float at = over([&](std::size_t v) {
          return face.square[v][axis];
        });
        return std::min(static_cast<std::uint32_t>(std::max(at, 0.0f) * kBlocks), kBlocks - 1);
      };
      const std::optional<Colour> &texel = (*face.tile)[block(1) * kBlocks + block(0)];
      Colour nearColour{};
      Colour farColour{};
      for (std::size_t channel = 0; channel < 3; ++channel) {
        // A texel of 31 at vertex colour 0x80 shows 248.
        nearColour[channel] =
            texel.value_or(Colour{})[channel] * 8.0f / 128.0f * over([&](std::size_t v) {
              return face.near[v][channel];
            });
        farColour[channel] = over([&](std::size_t v) {
          return face.far[v][channel];
        });
      }
      if (!face.path && !lawnColour(nearColour)) {
        continue;
      }
      const std::array<float, 3> at{x,
                                    over([&face](std::size_t v) {
                                      return static_cast<float>(face.corner[v].y);
                                    }),
                                    z};
      const LawnStatus status = statusAt(face, at, near);
      ++census_[static_cast<std::size_t>(status)];
      if (status != LawnStatus::Grown && !map_) {
        continue;
      }
      // On the low-detail mesh it stands on that and in its colour; where that is no lawn, under
      // it.
      const std::optional<FarGround> farther = farGround(under, at, kFarGap * scale_);
      const bool lawnFar = farther && lawnColour(farther->colour);
      const float farLift = lawnFar ? farther->lift : kUnderFar * scale_;
      if (lawnFar) {
        farColour = farther->colour;
      }
      if (map_) {
        nearColour = farColour = colourOf(kMapTints[static_cast<std::size_t>(status)]);
      }
      // Higher and lower stretches, so the lawn is no carpet.
      const float height = 0.72f + 0.28f * noise(x / (9.0f * spacing_), z / (9.0f * spacing_)) -
                           0.10f * unit(mix(seed ^ 0x5BD1E995u));
      const std::int32_t next =
          std::exchange(lattice_[keyOf(cx, cz)], static_cast<std::int32_t>(stood_.size()));
      stood_.push_back(
          {.cellX = cx,
           .cellZ = cz,
           .next = next,
           .tuft = {.root = at,
                    .spread = kSpread * scale_,
                    .slope = psx::present::CoverTuft::packSlope(point->slope),
                    .farLift = farLift,
                    .near = wordOf(nearColour),
                    .far = wordOf(farColour) |
                           static_cast<std::uint32_t>(std::clamp(height, 0.0f, 1.0f) * 255.0f)
                               << 24}});
    }
  }
}

bool LawnPlacement::lawnBeside(const Stood &from, std::int32_t dx, std::int32_t dz) const {
  for (std::int32_t at = lattice_[keyOf(from.cellX + dx, from.cellZ + dz)]; at >= 0;
       at = stood_[static_cast<std::size_t>(at)].next) {
    const psx::present::CoverTuft &tuft = stood_[static_cast<std::size_t>(at)].tuft;
    const float climb = std::abs(tuft.root[1] - from.tuft.root[1]);
    if (climb < 1.6f * spacing_ * static_cast<float>(std::max(std::abs(dx), std::abs(dz)))) {
      return true;
    }
  }
  return false;
}

void LawnPlacement::trimRim() {
  for (Stood &one : stood_) {
    int beside = 0;
    int near = 0;
    for (std::int32_t dz = -2; dz <= 2; ++dz) {
      for (std::int32_t dx = -2; dx <= 2; ++dx) {
        const int ring = std::max(std::abs(dx), std::abs(dz));
        if (ring != 0 && !lawnBeside(one, dx, dz)) {
          ++(ring == 1 ? beside : near);
        }
      }
    }
    const float rim = std::min(static_cast<float>(beside) / 3.0f, 1.0f);
    const float inner = std::min(static_cast<float>(near) / 5.0f, 1.0f);
    one.tuft.spread *= 1.0f - 0.25f * rim;
    const float share = (1.0f - 0.34f * rim) * (1.0f - 0.12f * inner);
    const auto height = static_cast<float>(one.tuft.far >> 24);
    one.tuft.far =
        (one.tuft.far & 0xFFFFFFu) | static_cast<std::uint32_t>(std::lround(height * share)) << 24;
  }
}

void LawnPlacement::readObjects(Core &core, const VegetationFacts &facts) {
  if (facts.objectRadius == nullptr) {
    return;
  }
  for (std::uint32_t rec = core.mem_r32(facts.objects);; rec += moby_record::kBytes) {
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
}

LawnPlacement::LawnPlacement(Core &core,
                             const VegetationFacts &facts,
                             const VegetationLevel &level,
                             bool map)
    : ground_(core, facts.ground), scale_(static_cast<float>(facts.bladeHeight) / kUnitsPerBlade),
      spacing_(kSpacing * scale_), map_(map) {
  readObjects(core, facts);
  const std::uint32_t table = core.mem_r32(facts.sectorTable);
  const std::uint32_t count = core.mem_r32(facts.sectorTable + 4);
  const std::uint32_t textures = core.mem_r32(facts.textureTable);
  const std::span<const std::uint16_t> vram = core.gpuDevice().vram().all();
  const auto tile = [&](std::uint32_t texture) {
    const auto [at, fresh] = tiles_.try_emplace(texture);
    if (fresh) {
      const std::uint32_t pair = textures + texture * facts.recordSize + facts.fullBright;
      at->second = tileOf(vram, core.mem_r32(pair), core.mem_r32(pair + 4));
    }
    return &at->second;
  };
  std::vector<NearSector> sectors;
  for (std::uint32_t i = 0; i < count; ++i) {
    if (const std::uint32_t address = core.mem_r32(table + 4 * i); address != 0) {
      sectors.push_back(
          readNearSector(core, {.shift = facts.heightShift, .mask = facts.heightMask}, address));
      farMeshes_.push_back(readFarSector(core, facts.farMesh, address));
    }
  }
  spanLattice(sectors);
  for (std::size_t i = 0; i < sectors.size(); ++i) {
    const NearSector &sector = sectors[i];
    const std::uint32_t farColours = (sector.records - sector.colours) / 2;
    for (std::uint32_t r = sector.records; r < sector.end; r += polygon::kSize) {
      const std::uint32_t texture = textureOf(core, facts, r);
      if (texture == 0xFFFFFFFFu) {
        continue;
      }
      const PackedIndices ids(core.mem_r32(r + polygon::kIndices));
      const PackedIndices colours(core.mem_r32(r + polygon::kColours));
      const std::array<std::uint32_t, 4> corner{
          ids.first / 4, ids.second / 4, ids.third / 4, ids.fourth / 4};
      const std::array<std::uint32_t, 4> colour{
          colours.first, colours.second, colours.third, colours.fourth};
      if (*std::ranges::max_element(corner) >= sector.vertices.size()) {
        continue;
      }
      const std::uint32_t dropped = facts.textureByte ? core.mem_r32(r + polygon::kLinks) >> 8 & 3u
                                                      : core.mem_r32(r + polygon::kDraw) >> 12 & 3u;
      Face face{.corners = ids.triangle() ? std::size_t{3} : std::size_t{4},
                .tile = tile(texture),
                .sector = i,
                .path = std::ranges::find(level.paths, texture) != level.paths.end(),
                .translucent = sector.translucent};
      if (face.path && !map_) {
        continue;
      }
      for (std::size_t v = 0; v < face.corners; ++v) {
        face.corner[v] = sector.vertices[corner[v]];
        face.square[v] = ids.triangle() ? kTriangleSquare[dropped][v] : kQuadSquare[v];
        face.near[v] = colourOf(core.mem_r32(sector.colours + colour[v]));
        face.far[v] = colourOf(core.mem_r32(sector.colours + farColours + colour[v]));
      }
      faces_.push_back(face);
    }
  }
}

Lawn LawnPlacement::stand() {
  for (const Face &face : faces_) {
    standOn(face);
  }
  if (!map_) {
    trimRim();
  }
  return filed();
}

Lawn LawnPlacement::filed() {
  Lawn lawn{.unit = scale_, .census = census_};
  // Patch by patch, casters' squares first (a caster's holds whole patches): a caster is a run of
  // patches, a patch a run of tufts.
  constexpr std::int64_t kSides = static_cast<std::int64_t>(kCasterSide / kPatch);
  constexpr std::int64_t kSquares = std::int64_t{1} << 20;
  struct Filed {
    std::int64_t caster = 0;
    std::int64_t patch = 0;
    std::uint32_t tuft = 0;
  };
  std::vector<Filed> files;
  files.reserve(stood_.size());
  for (std::size_t at = 0; at < stood_.size(); ++at) {
    const std::array<float, 3> &root = stood_[at].tuft.root;
    const auto x = static_cast<std::int64_t>(std::max(root[0], 0.0f) / (kPatch * scale_));
    const auto z = static_cast<std::int64_t>(std::max(root[2], 0.0f) / (kPatch * scale_));
    files.push_back({.caster = z / kSides * kSquares + x / kSides,
                     .patch = z * kSquares + x,
                     .tuft = static_cast<std::uint32_t>(at)});
  }
  std::ranges::sort(files, {}, [](const Filed &one) {
    return std::tuple{one.caster, one.patch, one.tuft};
  });
  auto cover = std::make_shared<psx::present::GroundCover>();
  cover->tufts.reserve(stood_.size());
  for (std::size_t at = 0; at < stood_.size(); ++at) {
    if (at == 0 || files[at].patch != files[at - 1].patch) {
      lawn.patches.push_back({.first = static_cast<std::uint32_t>(at)});
    }
    if (at == 0 || files[at].caster != files[at - 1].caster) {
      lawn.casters.push_back({.first = static_cast<std::uint32_t>(at)});
    }
    ++lawn.patches.back().count;
    ++lawn.casters.back().count;
    cover->tufts.push_back(stood_[files[at].tuft].tuft);
  }
  const auto middle = [&cover](std::uint32_t first, std::uint32_t tufts) {
    std::array<float, 3> low = cover->tufts[first].root;
    std::array<float, 3> high = low;
    for (std::uint32_t at = first; at < first + tufts; ++at) {
      for (std::size_t axis = 0; axis < 3; ++axis) {
        low[axis] = std::min(low[axis], cover->tufts[at].root[axis]);
        high[axis] = std::max(high[axis], cover->tufts[at].root[axis]);
      }
    }
    const std::array<float, 3> half{
        (high[0] - low[0]) / 2, (high[1] - low[1]) / 2, (high[2] - low[2]) / 2};
    return std::pair{std::array<float, 3>{low[0] + half[0], low[1] + half[1], low[2] + half[2]},
                     std::hypot(half[0], half[1], half[2])};
  };
  for (LawnPatch &patch : lawn.patches) {
    const auto [centre, radius] = middle(patch.first, patch.count);
    patch.centre = centre;
    // A tuft of the far ground stands as far off as its lift.
    float lift = 0.0f;
    for (std::uint32_t at = patch.first; at < patch.first + patch.count; ++at) {
      lift = std::max(lift, cover->tufts[at].farLift);
    }
    patch.radius = radius + 30.0f * scale_ + lift;
  }
  for (LawnCaster &caster : lawn.casters) {
    caster.centre = middle(caster.first, caster.count).first;
  }
  if (!cover->tufts.empty()) {
    lawn.cover = std::move(cover);
  }
  return lawn;
}

std::shared_ptr<const psx::present::ShadowMesh> castingMesh(const Lawn &lawn,
                                                            const LawnCaster &caster) {
  auto mesh = std::make_shared<psx::present::ShadowMesh>();
  mesh->corners.reserve(std::size_t{3} * kCastBlades * caster.count);
  for (std::uint32_t at = caster.first; at < caster.first + caster.count; ++at) {
    const psx::present::CoverTuft &tuft = lawn.cover->tufts[at];
    const std::array<float, 2> slope = tuft.unpackSlope();
    std::uint32_t seed = mix(at);
    for (std::uint32_t blade = 0; blade < kCastBlades; ++blade) {
      seed = mix(seed);
      const float angle = 6.2831853f * unit(seed);
      const float out = tuft.spread * std::sqrt(unit(mix(seed + 1)));
      const float x = out * std::cos(angle);
      const float z = out * std::sin(angle);
      const std::array<float, 3> root{
          tuft.root[0] + x, tuft.root[1] + x * slope[0] + z * slope[1], tuft.root[2] + z};
      const float turn = 6.2831853f * unit(mix(seed + 2));
      const float wx = 1.8f * lawn.unit * std::cos(turn);
      const float wz = 1.8f * lawn.unit * std::sin(turn);
      const float high = lawn.unit * (6.0f + 5.0f * unit(mix(seed + 3))) *
                         static_cast<float>(tuft.far >> 24) / 255.0f;
      mesh->corners.push_back({root[0] - wx, root[1], root[2] - wz});
      mesh->corners.push_back({root[0] + wx, root[1], root[2] + wz});
      mesh->corners.push_back({root[0] - 0.3f * high * std::sin(turn),
                               root[1] + high,
                               root[2] + 0.3f * high * std::cos(turn)});
    }
  }
  return mesh;
}

} // namespace spyro::guest_terrain
