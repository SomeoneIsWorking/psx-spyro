#include "spyro1/render/terrain_casters.h"

#include "core.h"
#include "render/terrain/guest_terrain_polygon.h"
#include "render/terrain/near_sector.h"
#include "spyro1/core/guest_globals.h"
#include "spyro1/render/terrain_facts.h"

#include <lucent/log.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <span>

namespace spyro1::terrain {
namespace {

namespace polygon = spyro::guest_terrain::polygon;
using Corner = std::array<float, 3>;

// The sector's flags word (+4): no near mesh (80025B80).
constexpr std::uint32_t kFlags = 0x04;
constexpr std::uint32_t kNoNearMesh = 0x4000u;
// A near record's texture byte: 0xFF untextured, else bit 7 semi-transparent (terrain_detail.cpp).
constexpr std::uint8_t kUntextured = 0xFF;
constexpr std::uint8_t kSemiTextured = 0x80;

// The far mesh (terrain_far.cpp): origin, layout and packed vertices in world units >> 4.
namespace far_mesh {
constexpr std::uint32_t kOrigin = 0x08; // x high, y low
constexpr std::uint32_t kOriginZ = 0x0E;
constexpr std::uint32_t kLayout = 0x10; // vertex count, colour bytes, record bytes
constexpr std::uint32_t kData = 0x1C;
constexpr std::uint32_t kRecordBytes = 8;
constexpr std::uint32_t kSemi = 4; // in a record's second word
constexpr float kNearUnits = 4.0F; // near vertex units a far one
} // namespace far_mesh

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

} // namespace

TerrainCasters::Sector TerrainCasters::build(Core &core, std::uint32_t address) {
  Sector out{.address = address};
  const auto keep = [&](std::size_t part, std::uint32_t from, std::uint32_t end) {
    const std::span<const std::uint8_t> bytes = guestBytes(core, from, end - from);
    out.read.at(part) = {.address = from, .bytes = {bytes.begin(), bytes.end()}};
  };
  const auto add = [&out](const std::vector<Corner> &vertices,
                          const std::array<std::uint32_t, 3> &corners) {
    if (std::ranges::all_of(corners, [&](std::uint32_t c) {
          return c < vertices.size();
        })) {
      for (const std::uint32_t corner : corners) {
        out.corners.push_back(vertices[corner]);
      }
    }
  };
  std::vector<Corner> vertices;
  if ((core.mem_r32(address + kFlags) & kNoNearMesh) == 0) {
    const auto &packing = kSharedFacts.vegetation;
    const spyro::guest_terrain::NearSector sector = spyro::guest_terrain::readNearSector(
        core, {.shift = packing.heightShift, .mask = packing.heightMask}, address);
    keep(0, sector.words, sector.colours);
    keep(1, sector.records, sector.end);
    // The packing's z, x and height are the world's x, y and z.
    for (const spyro::guest_terrain::SectorVertex &v : sector.vertices) {
      vertices.push_back(
          {static_cast<float>(v.z), static_cast<float>(v.x), static_cast<float>(v.y)});
    }
    for (std::uint32_t r = sector.records; r < sector.end; r += polygon::kSize) {
      const std::uint8_t texture = core.mem_r8(r + polygon::kLinks);
      if (texture != kUntextured && (texture & kSemiTextured) != 0) {
        continue;
      }
      const spyro::guest_terrain::PackedIndices ids(core.mem_r32(r + polygon::kIndices));
      // A quad's halves as the GPU draws its (first, second, fourth, third) packet.
      add(vertices, {ids.first / 4, ids.second / 4, ids.fourth / 4});
      if (!ids.triangle()) {
        add(vertices, {ids.second / 4, ids.third / 4, ids.fourth / 4});
      }
    }
    return out;
  }
  const std::uint32_t origin = core.mem_r32(address + far_mesh::kOrigin);
  const std::uint32_t originZ = core.mem_r16(address + far_mesh::kOriginZ);
  const std::uint32_t layout = core.mem_r32(address + far_mesh::kLayout);
  const std::uint32_t first = address + far_mesh::kData;
  const std::uint32_t colours = first + 4 * (layout & 0xFFu);
  const std::uint32_t records = colours + ((layout >> 6u) & 0x3FCu);
  const std::uint32_t end = records + ((layout >> 13u) & 0x7F8u);
  keep(0, first, colours);
  keep(1, records, end);
  for (std::uint32_t at = first; at < colours; at += 4) {
    const std::uint32_t word = core.mem_r32(at);
    vertices.push_back(
        {far_mesh::kNearUnits * static_cast<float>((origin >> 16u) + (word >> 21u)),
         far_mesh::kNearUnits * static_cast<float>((origin & 0xFFFFu) + ((word >> 10u) & 0x7FFu)),
         far_mesh::kNearUnits * static_cast<float>(originZ + (word & 0x3FFu))});
  }
  for (std::uint32_t r = records; r < end; r += far_mesh::kRecordBytes) {
    if ((core.mem_r32(r + 4) & far_mesh::kSemi) != 0) {
      continue;
    }
    const std::uint32_t word = core.mem_r32(r);
    const std::array<std::uint32_t, 4> cell{
        (word >> 26u) & 0x3Fu, (word >> 20u) & 0x3Fu, (word >> 14u) & 0x3Fu, (word >> 8u) & 0x3Fu};
    add(vertices, {cell[0], cell[1], cell[2]});
    if (cell[2] != cell[3]) {
      add(vertices, {cell[1], cell[3], cell[2]});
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

void TerrainCasters::follow(Core &core) {
  const std::uint32_t level = core.mem_r32(guest::kLevelId);
  const std::uint32_t table = core.mem_r32(kFacts.lodTable + lod::kSectors);
  const std::uint32_t count = core.mem_r32(kFacts.lodTable + lod::kSectorCount);
  bool same = level == level_ && count == sectors_.size();
  for (std::uint32_t i = 0; same && i < count; ++i) {
    same = core.mem_r32(table + 4 * i) == sectors_[i].address;
  }
  if (!same) {
    level_ = level;
    sectors_.clear();
    for (std::uint32_t i = 0; i < count; ++i) {
      sectors_.push_back(build(core, core.mem_r32(table + 4 * i)));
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
    sector = build(core, sector.address);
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

void TerrainCasters::place(Core &core) {
  const std::optional<std::uint32_t> scene = core.shadowScenes.current();
  if (!scene || core.shadowScenes.lighting() || scene == placedScene_) {
    return;
  }
  placedScene_ = scene;
  follow(core);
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

} // namespace spyro1::terrain
