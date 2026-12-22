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

} // namespace spyro::guest_terrain
