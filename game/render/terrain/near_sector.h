// near_sector.h — a level sector's near mesh read whole from guest RAM, as the detail pass projects
// it (guest_terrain_mesh.h): what added grass stands on and what casts the terrain's real shadows.
#pragma once

#include <cstdint>
#include <vector>

class Core;

namespace spyro::guest_terrain {

// A sector vertex in vertex units, a quarter of a world unit's scale: the world's (x, y, z) is this
// (z, x, y).
struct SectorVertex {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::int32_t z = 0;
  bool operator==(const SectorVertex &) const = default;
};

// How an image packs a vertex's height: (word << shift) & mask.
struct HeightPacking {
  std::uint32_t shift = 0;
  std::uint32_t mask = 0;
};

// Its vertices, and where its vertex words, colour table and polygon records lie.
struct NearSector {
  std::vector<SectorVertex> vertices;
  std::uint32_t words = 0;
  std::uint32_t colours = 0;
  std::uint32_t records = 0;
  std::uint32_t end = 0;
  bool translucent = false;
};

[[nodiscard]] NearSector readNearSector(Core &core, HeightPacking height, std::uint32_t sector);

} // namespace spyro::guest_terrain
