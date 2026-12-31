// terrain_casters.h — the level's terrain as real-shadow casters (plan 0258, issues 0269, 0299):
// every sector's mesh placed whole in the frame's shadow scene, so what casts does not depend on
// where the camera or the light's eye stands.
//
// A sector casts its near mesh, or its far mesh when it has no near one; semi-transparent polygons
// cast nothing. Sectors the level never moves share one mesh, kept until the level changes; one
// whose vertices or records change (guest_terrain_animation.h) casts a mesh of its own from then
// on.
#pragma once

#include "shadow_scene.h"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

class Core;

namespace spyro::guest_terrain {

struct VegetationFacts;

class TerrainCasters {
public:
  // The level's terrain added to the current shadow scene, once a scene; nothing without one or
  // while the draw is from the light.
  void place(Core &core, const VegetationFacts &facts);

private:
  // A stretch of guest RAM a sector's mesh was built from, and what it held.
  struct Read {
    std::uint32_t address = 0;
    std::vector<std::uint8_t> bytes;
  };
  struct Sector {
    std::uint32_t address = 0;
    std::array<Read, 2> read; // vertices, polygon records
    std::vector<std::array<float, 3>> corners;
    // Its own mesh once it changed; before that it is part of still_.
    std::shared_ptr<const psx::present::ShadowMesh> own;
  };

  static Sector build(Core &core, const VegetationFacts &facts, std::uint32_t address);
  [[nodiscard]] static bool unchanged(Core &core, const Sector &sector);
  // Every sector read again when the table names other sectors or another level.
  void follow(Core &core, const VegetationFacts &facts);
  void meldStill();

  std::uint32_t level_ = 0xFFFFFFFFu;
  std::vector<Sector> sectors_;
  std::shared_ptr<const psx::present::ShadowMesh> still_;
  std::optional<std::uint32_t> placedScene_;
};

} // namespace spyro::guest_terrain
