// terrain_vegetation.h — added grass on the level's lawn faces (G006, plan more-vegetation): the
// level's load stands every tuft of it once (lawn_placement.h), in a table the GPU keeps
// (psx::present::GroundCover); each terrain draw names its camera and the patches in view with how
// many blades each still shows, drawn right after the deepest terrain by psxport's cover pass.
// Writes no guest memory.
#pragma once

#include "ground_cover.h"
#include "host_packets.h"
#include "render/terrain/lawn_placement.h"
#include "title_settings.h"

#include <lucent/operation_meter.h>

#include <array>
#include <cstdint>
#include <future>
#include <optional>
#include <vector>

class Core;

namespace spyro::guest_terrain {

struct TerrainFrame;

// The settings row: Off / On, off by default.
const psx::game::TitleIntSetting &moreVegetationSetting();

class Vegetation {
public:
  // The terrain drawer drew `frame`: the lawn its camera sees goes after the deepest terrain.
  void draw(TerrainFrame &frame, const VegetationFacts &facts);
  // The flatten returned `root`, the chain the walk draws: the lawn is linked there.
  void link(Core &core, std::uint32_t root);

private:
  // Where the player has stood lately, newest last, each with the display field it was sampled in.
  struct Foot {
    std::array<float, 3> at{};
    std::uint64_t field = 0;
  };

  // The lawn of the level the terrain drawer draws, as it stands now: begun at the level's load, it
  // is there kReadyDraws draws later.
  const Lawn &lawnOf(Core &core, const VegetationFacts &facts);
  // The patches `view` sees, nearest first, each with the blades its distance leaves it.
  void pickRuns(const TerrainFrame &frame, psx::present::CoverView &view);
  // The lawn about `eye` added to the current shadow scene, once a scene.
  void castShadows(Core &core, const std::array<float, 3> &eye);
  // The motion the draw hands the cover: the sway, and the player's feet the blades bend under.
  void move(Core &core, const VegetationFacts &facts, psx::present::CoverView &view);
  static std::array<float, 3> playerAt(Core &core, const VegetationFacts &facts);

  // The perf meter's operation: what a level's load reads for its placement.
  std::optional<lucent::perf::OperationMeter::Operation> placeWork_;
  std::uint32_t placedLevel_ = 0xFFFFFFFFu;
  std::uint32_t placedTable_ = 0;
  bool placedMap_ = false;
  std::future<Lawn> coming_;
  std::uint32_t comesIn_ = 0; // draws
  Lawn lawn_;
  std::optional<std::uint32_t> castScene_;
  std::vector<Foot> trail_;
  // The last draw's view and the packet it is drawn after, until linked.
  std::uint32_t view_ = 0;
  std::uint32_t anchor_ = 0;
};

} // namespace spyro::guest_terrain
