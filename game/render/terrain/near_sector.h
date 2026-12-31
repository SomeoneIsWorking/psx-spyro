// near_sector.h — a level sector's near mesh and its low-detail one read whole from guest RAM, as
// the detail and far passes project them (guest_terrain_mesh.h, guest_terrain_far.cpp): what added
// grass stands on and what casts the terrain's real shadows.
#pragma once

#include <array>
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

// How an image packs the low-detail mesh: a vertex's height in ten bits, or ten bits doubled, and a
// polygon's four vertex indices, `indexBits` each below bit `indexTop` (its colours' below 32).
struct FarPacking {
  bool heightDoubled = false;
  std::uint32_t indexTop = 32;
  std::uint32_t indexBits = 6;
  std::uint32_t blendBit = 0; // of a record's second word: it is drawn blended (Spyro 1)
};

// A low-detail triangle: its corners and their colour words.
struct FarTriangle {
  std::array<SectorVertex, 3> corner{};
  std::array<std::uint32_t, 3> colour{};
  bool blended = false;
};
// Where a low-detail mesh's vertex words, colour table and polygon records lie.
struct FarSector {
  std::uint32_t words = 0;
  std::uint32_t colours = 0;
  std::uint32_t records = 0;
  std::uint32_t end = 0;
};
[[nodiscard]] FarSector farSector(Core &core, std::uint32_t sector);
[[nodiscard]] std::vector<FarTriangle>
readFarSector(Core &core, FarPacking packing, std::uint32_t sector);

[[nodiscard]] NearSector readNearSector(Core &core, HeightPacking height, std::uint32_t sector);

} // namespace spyro::guest_terrain
