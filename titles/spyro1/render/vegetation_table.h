// vegetation_table.h — Spyro 1's reviewed vegetation tables (G006): per level, the near texture
// records whose faces grow added grass and the path records nothing grows beside. Each record was
// judged on its full-bright 32x32 crop from tools/vegetation_listing.py (page, uv, clut noted).
#pragma once

#include "render/terrain/terrain_vegetation.h"

#include <array>
#include <cstdint>

namespace spyro1::terrain {

// Stone Hill (level 11), `warp 0/1/0`.
// grows: 40 lawn, plain green (0x8018 (224,160)); 4 lawn with yellow specks (0x8018 (128,128)).
// paths: 11 brown dirt path; 30 sand; 15, 18 grey stone slabs.
inline constexpr std::array<std::uint8_t, 2> kStoneHillGrows{40, 4};
inline constexpr std::array<std::uint8_t, 4> kStoneHillPaths{11, 30, 15, 18};

// Town Square (level 13), `warp 0/3/0`.
// grows: 6 lawn, plain green (0x801C (160,128)); 5 lawn with yellow specks (0x801C (128,128));
// 11 lawn, plain green (0x801D (64,128)). Not 25, 27 or 9: grass fading into stone.
// paths: 28 pink cobbles; 51, 50, 60, 59 sandstone slabs; 49 sand.
inline constexpr std::array<std::uint8_t, 3> kTownSquareGrows{6, 5, 11};
inline constexpr std::array<std::uint8_t, 6> kTownSquarePaths{28, 51, 50, 60, 59, 49};

// Magic Crafters (level 30), `warp 2/0/0`.
// grows: 17 lawn, plain green (0x8019 (192,192)); 57 lawn with yellow specks (0x800B (160,64)).
// Not 33, 35, 31, 34 or 36: lawn with snow at its edges.
// paths: 45 grey stone; 37 checker tiles; 58 pale stone floor.
inline constexpr std::array<std::uint8_t, 2> kMagicCraftersGrows{17, 57};
inline constexpr std::array<std::uint8_t, 3> kMagicCraftersPaths{45, 37, 58};

// Dream Weavers (level 50), `warp 4/0/0`.
// grows: 43 lawn, plain green (0x800F (64,64)); 10 lawn with pale specks (0x8009 (192,64)).
// Not 11: lawn fading into cloud.
// paths: 21 grey stone; 37 pink brick.
inline constexpr std::array<std::uint8_t, 2> kDreamWeaversGrows{43, 10};
inline constexpr std::array<std::uint8_t, 2> kDreamWeaversPaths{21, 37};

// Artisans Home (level 10), `warp 0/0/0`.
// grows: 64 lawn, dark plain green (0x801E (64,160)); 39 lawn, bright plain green (0x801E (32,128)); 43 lawn with
// blue flowers; 31, 30 plain dark green. Not 35, 63, 29, 52: lawn under a wall's foot; not 32: spiral pattern.
// paths: 66, 67, 65 stones set in lawn.
inline constexpr std::array<std::uint8_t, 5> kArtisansGrows{64, 39, 43, 31, 30};
inline constexpr std::array<std::uint8_t, 3> kArtisansPaths{66, 67, 65};

// Dark Hollow (level 12), `warp 0/2/0`.
// grows: 9 lawn, dark green (0x801A (224,64)); 34 lawn, bright green (0x801B (160,96)); 10 lawn with specks; 32 plain
// lawn. Not 3, 31: lawn with a scalloped edge; not 8, 7, 6, 20, 19, 29: lawn fading into stone.
// paths: 24, 25, 1 stone; 18 dirt; 14, 15 gravel; 30 pale slabs; 21 checker tiles.
inline constexpr std::array<std::uint8_t, 4> kDarkHollowGrows{9, 34, 10, 32};
inline constexpr std::array<std::uint8_t, 8> kDarkHollowPaths{24, 25, 1, 18, 14, 15, 30, 21};

// Magic Crafters' levels with lawn (`warp 2/2/0`, `2/3/0`, `2/4/0`); their lawn with a snow edge does not grow.
// 32: 69 plain dark green. 33: 31 plain dark green. 34: 34 plain, 30 plain, 23 with yellow specks.
inline constexpr std::array<std::uint8_t, 1> kMagicCraftersTwoGrows{69};
inline constexpr std::array<std::uint8_t, 1> kMagicCraftersThreeGrows{31};
inline constexpr std::array<std::uint8_t, 3> kMagicCraftersFourGrows{34, 30, 23};

// Beast Makers' levels with lawn (`warp 3/2/0`, `3/3/0`, `3/4/0`); their tall-grass wall strips do not grow.
// 42: 38 dark green, 27 olive green. 43: 21 olive green. 44: 24 olive green.
inline constexpr std::array<std::uint8_t, 2> kBeastMakersTwoGrows{38, 27};
inline constexpr std::array<std::uint8_t, 1> kBeastMakersThreeGrows{21};
inline constexpr std::array<std::uint8_t, 1> kBeastMakersFourGrows{24};

// Gnasty's World (`warp 5/1/0`, `5/4/0`). 61: 90 muted green. 64: 17 green with blue flecks.
inline constexpr std::array<std::uint8_t, 1> kGnastyOneGrows{90};
inline constexpr std::array<std::uint8_t, 1> kGnastyFourGrows{17};

inline constexpr std::array<spyro::guest_terrain::VegetationLevel, 14> kVegetationLevels{{
    {.level = 10, .grows = kArtisansGrows, .paths = kArtisansPaths},
    {.level = 11, .grows = kStoneHillGrows, .paths = kStoneHillPaths},
    {.level = 12, .grows = kDarkHollowGrows, .paths = kDarkHollowPaths},
    {.level = 13, .grows = kTownSquareGrows, .paths = kTownSquarePaths},
    {.level = 30, .grows = kMagicCraftersGrows, .paths = kMagicCraftersPaths},
    {.level = 32, .grows = kMagicCraftersTwoGrows, .paths = {}},
    {.level = 33, .grows = kMagicCraftersThreeGrows, .paths = {}},
    {.level = 34, .grows = kMagicCraftersFourGrows, .paths = {}},
    {.level = 42, .grows = kBeastMakersTwoGrows, .paths = {}},
    {.level = 43, .grows = kBeastMakersThreeGrows, .paths = {}},
    {.level = 44, .grows = kBeastMakersFourGrows, .paths = {}},
    {.level = 50, .grows = kDreamWeaversGrows, .paths = kDreamWeaversPaths},
    {.level = 61, .grows = kGnastyOneGrows, .paths = {}},
    {.level = 64, .grows = kGnastyFourGrows, .paths = {}},
}};

} // namespace spyro1::terrain
