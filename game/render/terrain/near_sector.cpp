#include "render/terrain/near_sector.h"

#include "core.h"
#include "render/terrain/guest_terrain_mesh.h"

namespace spyro::guest_terrain {

NearSector readNearSector(Core &core, HeightPacking height, std::uint32_t sector) {
  NearSector out;
  out.translucent = (core.mem_r32(sector + 4) & 0x5000u) == 0x5000u;
  const std::uint32_t zx = core.mem_r32(sector + near_sector::kOriginZX);
  const std::uint32_t y = core.mem_r32(sector + near_sector::kOriginY);
  const std::uint32_t layout = core.mem_r32(sector + near_sector::kLayout);
  out.words = sector + near_sector::kData + ((layout >> 22u) & 0x3FCu);
  const std::uint32_t count = layout & 0xFFu;
  out.vertices.reserve(count);
  for (std::uint32_t v = 0; v < count; ++v) {
    const std::uint32_t word = core.mem_r32(out.words + 4 * v);
    out.vertices.push_back(
        {.x = static_cast<std::int32_t>(((zx & 0xFFFFu) << 2u) + ((word >> 8u) & 0x1FFCu)),
         .y = static_cast<std::int32_t>((y >> 14u) + ((word << height.shift) & height.mask)),
         .z = static_cast<std::int32_t>((zx >> 14u) + ((word >> 19u) & 0x1FFCu))});
  }
  out.colours = out.words + 4 * count;
  out.records = out.colours + 2 * ((layout >> 6u) & 0x3FCu);
  out.end = out.records + ((layout >> 12u) & 0xFF0u);
  return out;
}

FarSector farSector(Core &core, std::uint32_t sector) {
  const std::uint32_t layout = core.mem_r32(sector + 0x10);
  FarSector out{.words = sector + 0x1C};
  out.colours = out.words + 4 * (layout & 0xFFu);
  out.records = out.colours + ((layout >> 6u) & 0x3FCu);
  out.end = out.records + ((layout >> 13u) & 0x7F8u);
  return out;
}

std::vector<FarTriangle> readFarSector(Core &core, FarPacking packing, std::uint32_t sector) {
  constexpr std::int32_t kNearUnits = 4; // vertex units a low-detail one
  const std::uint32_t zx = core.mem_r32(sector + 0x08);
  const auto y = static_cast<std::int32_t>(core.mem_r16(sector + 0x0E));
  const FarSector at = farSector(core, sector);
  std::vector<SectorVertex> vertices;
  for (std::uint32_t v = at.words; v < at.colours; v += 4) {
    const std::uint32_t word = core.mem_r32(v);
    const std::uint32_t height = packing.heightDoubled ? (word << 1u) & 0x7FFu : word & 0x3FFu;
    vertices.push_back(
        {.x = kNearUnits * static_cast<std::int32_t>((zx & 0xFFFFu) + ((word >> 10u) & 0x7FFu)),
         .y = kNearUnits * (y + static_cast<std::int32_t>(height)),
         .z = kNearUnits * static_cast<std::int32_t>((zx >> 16u) + (word >> 21u))});
  }
  std::vector<FarTriangle> triangles;
  for (std::uint32_t r = at.records; r < at.end; r += 8) {
    const std::uint32_t word = core.mem_r32(r);
    const std::uint32_t colourWord = core.mem_r32(r + 4);
    const std::uint32_t mask = (1u << packing.indexBits) - 1u;
    std::array<std::uint32_t, 4> cell{};
    std::array<std::uint32_t, 4> colour{};
    bool held = true;
    for (std::uint32_t k = 0; k < 4; ++k) {
      cell[k] = (word >> (packing.indexTop - packing.indexBits * (k + 1))) & mask;
      colour[k] = core.mem_r32(at.colours +
                               4 * ((colourWord >> (32u - packing.indexBits * (k + 1))) & mask));
      held = held && cell[k] < vertices.size();
    }
    if (!held) {
      continue;
    }
    const auto add = [&](std::size_t a, std::size_t b, std::size_t c) {
      triangles.push_back({.corner = {vertices[cell[a]], vertices[cell[b]], vertices[cell[c]]},
                           .colour = {colour[a], colour[b], colour[c]},
                           .blended = (colourWord & packing.blendBit) != 0});
    };
    add(0, 1, 2);
    if (cell[2] != cell[3]) {
      add(1, 3, 2);
    }
  }
  return triangles;
}

} // namespace spyro::guest_terrain
