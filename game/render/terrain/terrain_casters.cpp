#include "render/terrain/terrain_casters.h"

#include "core.h"
#include "render/terrain/guest_terrain_polygon.h"
#include "render/terrain/lawn_placement.h"
#include "render/terrain/near_sector.h"

#include <lucent/log.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <span>

namespace spyro::guest_terrain {
namespace {

// The sector's flags word (+4): no near mesh (Spyro 1 80025B80, Spyro 2 80023E40), and in Spyro 2
// and 3 a near mesh drawn see-through (80023E2C).
constexpr std::uint32_t kFlags = 0x04;
constexpr std::uint32_t kNoNearMesh = 0x4000u;
constexpr std::uint32_t kSeeThrough = 0x1000u;
// A near record's texture byte: 0xFF untextured, else bit 7 semi-transparent (terrain_detail.cpp).
constexpr std::uint8_t kUntextured = 0xFF;
constexpr std::uint8_t kSemiTextured = 0x80;

std::span<const std::uint8_t>
guestBytes(const Core &core, std::uint32_t address, std::uint32_t size) {
  const std::optional<std::uint32_t> offset = psx::mainRamOffset(psx::physical(address));
  if (!offset || *offset + size > psx::kMainRamBytes) {
    lucent::error(
        "shadow", "a terrain sector's mesh at 0x{:08X} ({} bytes) lies outside RAM", address, size);
    std::abort();
  }
  return {&core.ram[*offset], size};
}

// A near record drawn blended: Spyro 1 by its texture byte, Spyro 2 and 3 by its texture's page
// word (guest_terrain_detail.cpp).
bool blended(Core &core, const VegetationFacts &facts, std::uint32_t record) {
  if (facts.textureByte) {
    const std::uint8_t texture = core.mem_r8(record + polygon::kLinks);
    return texture != kUntextured && (texture & kSemiTextured) != 0;
  }
  const std::uint32_t texture = core.mem_r32(record + polygon::kDraw) & kTextureRecordMask;
  const std::uint32_t page =
      core.mem_r32(facts.textureTable) + texture * facts.recordSize + facts.fullBright + 4;
  return (core.mem_r32(page) >> 31u) != 0;
}

} // namespace

TerrainCasters::Sector
TerrainCasters::build(Core &core, const VegetationFacts &facts, std::uint32_t address) {
  Sector out{.address = address};
  if (address == 0) {
    return out;
  }
  const auto keep = [&](std::size_t part, std::uint32_t from, std::uint32_t end) {
    const std::span<const std::uint8_t> bytes = guestBytes(core, from, end - from);
    out.read.at(part) = {.address = from, .bytes = {bytes.begin(), bytes.end()}};
  };
  // The packing's z, x and height are the world's x, y and z.
  const auto add = [&out](const SectorVertex &v) {
    out.corners.push_back(
        {static_cast<float>(v.z), static_cast<float>(v.x), static_cast<float>(v.y)});
  };
  const std::uint32_t flags = core.mem_r32(address + kFlags);
  if ((flags & kNoNearMesh) == 0) {
    if (!facts.textureByte && (flags & kSeeThrough) != 0) {
      return out;
    }
    const NearSector sector =
        readNearSector(core, {.shift = facts.heightShift, .mask = facts.heightMask}, address);
    keep(0, sector.words, sector.colours);
    keep(1, sector.records, sector.end);
    const auto triangle = [&](const std::array<std::uint32_t, 3> &corners) {
      if (std::ranges::all_of(corners, [&](std::uint32_t c) {
            return c < sector.vertices.size();
          })) {
        for (const std::uint32_t corner : corners) {
          add(sector.vertices[corner]);
        }
      }
    };
    for (std::uint32_t r = sector.records; r < sector.end; r += polygon::kSize) {
      if (blended(core, facts, r)) {
        continue;
      }
      const PackedIndices ids(core.mem_r32(r + polygon::kIndices));
      // A quad's halves as the GPU draws its (first, second, fourth, third) packet.
      triangle({ids.first / 4, ids.second / 4, ids.fourth / 4});
      if (!ids.triangle()) {
        triangle({ids.second / 4, ids.third / 4, ids.fourth / 4});
      }
    }
    return out;
  }
  const FarSector far = farSector(core, address);
  keep(0, far.words, far.colours);
  keep(1, far.records, far.end);
  for (const FarTriangle &one : readFarSector(core, facts.farMesh, address)) {
    if (!one.blended) {
      std::ranges::for_each(one.corner, add);
    }
  }
  return out;
}

bool TerrainCasters::unchanged(Core &core, const Sector &sector) {
  return std::ranges::all_of(sector.read, [&core](const Read &read) {
    const auto size = static_cast<std::uint32_t>(read.bytes.size());
    return size == 0 ||
           std::memcmp(guestBytes(core, read.address, size).data(), read.bytes.data(), size) == 0;
  });
}

void TerrainCasters::meldStill() {
  auto mesh = std::make_shared<psx::present::ShadowMesh>();
  for (const Sector &sector : sectors_) {
    if (!sector.own) {
      mesh->corners.insert(mesh->corners.end(), sector.corners.begin(), sector.corners.end());
    }
  }
  still_ = std::move(mesh);
}

void TerrainCasters::follow(Core &core, const VegetationFacts &facts) {
  const std::uint32_t level = core.mem_r32(facts.levelId);
  const std::uint32_t table = core.mem_r32(facts.sectorTable);
  const std::uint32_t count = core.mem_r32(facts.sectorTable + 4);
  bool same = level == level_ && count == sectors_.size();
  for (std::uint32_t i = 0; same && i < count; ++i) {
    same = core.mem_r32(table + 4 * i) == sectors_[i].address;
  }
  if (!same) {
    level_ = level;
    sectors_.clear();
    for (std::uint32_t i = 0; i < count; ++i) {
      sectors_.push_back(build(core, facts, core.mem_r32(table + 4 * i)));
    }
    meldStill();
    lucent::debug("shadow",
                  "level {}: {} sectors cast {} triangles",
                  level,
                  count,
                  still_->corners.size() / 3);
    return;
  }
  bool parted = false;
  for (Sector &sector : sectors_) {
    if (unchanged(core, sector)) {
      continue;
    }
    parted = parted || !sector.own;
    sector = build(core, facts, sector.address);
    auto mesh = std::make_shared<psx::present::ShadowMesh>();
    mesh->corners = sector.corners;
    sector.own = std::move(mesh);
  }
  if (parted) {
    meldStill();
    lucent::debug("shadow",
                  "{} of {} sectors move and cast their own mesh",
                  std::ranges::count_if(sectors_,
                                        [](const Sector &s) {
                                          return s.own != nullptr;
                                        }),
                  count);
  }
}

void TerrainCasters::place(Core &core, const VegetationFacts &facts) {
  const std::optional<std::uint32_t> scene = core.shadowScenes.current();
  if (!scene || core.shadowScenes.lighting() || scene == placedScene_) {
    return;
  }
  placedScene_ = scene;
  follow(core, facts);
  // The meshes stand in the scene's own space, the world's axes at a quarter of its scale.
  const auto cast = [&core](const std::shared_ptr<const psx::present::ShadowMesh> &mesh) {
    if (!mesh->corners.empty()) {
      core.shadowScenes.place(
          {.mesh = mesh, .rotation = {1, 0, 0, 0, 1, 0, 0, 0, 1}, .translation = {}});
    }
  };
  cast(still_);
  for (const Sector &sector : sectors_) {
    if (sector.own) {
      cast(sector.own);
    }
  }
}

} // namespace spyro::guest_terrain
