#include "render/terrain/terrain_vegetation.h"

#include "core.h"
#include "enhancement_gate.h"
#include "game.h"
#include "gte_registers.h"
#include "host_entry_words.h"
#include "host_packets.h"
#include "render/field/guest_render_globals.h"
#include "render/field/guest_word.h"
#include "render/terrain/guest_terrain_frame.h"

#include <lucent/log.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

namespace spyro::guest_terrain {
namespace {

constexpr lucent::Channel kVegetationChannel{"vegetation"};

psx::config::Var<long> cv_more_vegetation("more_vegetation", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cv_more_vegetation};
const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "more_vegetation",
                                          .label = "More grass",
                                          .unit = "",
                                          .var = &cv_more_vegetation,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn,
                                          .preset = psx::game::presetReimagined(0, 1)};

// The lawn's numbers, in its units (Lawn::unit).
// Every blade stands to kWhole from the eye, bent along its length to kBent; none past kGone.
constexpr float kWhole = 300.0f;
constexpr float kBent = 270.0f;
constexpr float kGone = 6000.0f;
constexpr float kNearest = 6.0f;
// Past this no blade's shadow is wide enough to see.
constexpr float kCastReach = 620.0f;
// A tuft reaches this many spreads from its root over ground of any slope, and its blades this much
// farther.
constexpr float kTuftReach = 1.5f;
constexpr float kBladeReach = 16.0f;
// How far a tip sways (a share of its height); the player's trail: a point per this far moved,
// fading over this many fields; and how far a foot parts the lawn.
constexpr float kSway = 0.16f;
constexpr float kFootStep = 14.0f;
constexpr float kTrailFields = 40.0f;
constexpr float kFootReach = 20.0f;
// The draws from a level's first to its lawn's.
constexpr std::uint32_t kReadyDraws = 8;
// The lawn's draw site: KSEG2, where no guest function or render-list entry lies.
constexpr std::uint32_t kBladeSite = 0xC0000000u;

} // namespace

const psx::game::TitleIntSetting &moreVegetationSetting() {
  return kSetting;
}

const Lawn &Vegetation::lawnOf(Core &core, const VegetationFacts &facts) {
  const std::uint32_t levelId = core.mem_r32(facts.levelId);
  const std::uint32_t table = core.mem_r32(facts.sectorTable);
  const bool map = lucent::channel_on("vegetationmap");
  if (levelId != placedLevel_ || table != placedTable_ || map != placedMap_) {
    lucent::perf::OperationMeter &meter = core.game->perf.operations();
    if (!placeWork_) {
      placeWork_ = meter.operation("vegetation-place");
    }
    const lucent::perf::OperationMeter::Scope work(meter, *placeWork_);
    // A level without a table still grows lawn; the table only names its paths.
    const auto found = std::ranges::find(facts.levels, levelId, &VegetationLevel::level);
    const VegetationLevel level =
        found == facts.levels.end() ? VegetationLevel{.level = levelId} : *found;
    lawn_ = {};
    castScene_.reset();
    coming_ = std::async(std::launch::async,
                         [placement = std::make_shared<LawnPlacement>(core, facts, level, map)] {
                           return placement->stand();
                         });
    comesIn_ = kReadyDraws;
    placedLevel_ = levelId;
    placedTable_ = table;
    placedMap_ = map;
  }
  // Taken at one draw whatever the host's speed, so every run shows the same.
  if (coming_.valid() && --comesIn_ == 0) {
    lawn_ = coming_.get();
    const auto tally = [this](LawnStatus status) {
      return lawn_.census[static_cast<std::size_t>(status)];
    };
    lucent::info("vegetation",
                 "level {}: {} tufts in {} patches; bare for no collision near {}, water {}, a "
                 "special surface {}, objects {}, translucent {}",
                 levelId,
                 lawn_.cover ? lawn_.cover->tufts.size() : 0,
                 lawn_.patches.size(),
                 tally(LawnStatus::Bare),
                 tally(LawnStatus::Water),
                 tally(LawnStatus::Special),
                 tally(LawnStatus::Object),
                 tally(LawnStatus::Translucent));
  }
  return lawn_;
}

void Vegetation::castShadows(Core &core, const std::array<float, 3> &eye) {
  const std::optional<std::uint32_t> scene = core.shadowScenes.current();
  if (!scene || scene == castScene_) {
    return;
  }
  castScene_ = scene;
  for (LawnCaster &caster : lawn_.casters) {
    if (std::hypot(caster.centre[0] - eye[0],
                   caster.centre[1] - eye[1],
                   caster.centre[2] - eye[2]) > kCastReach * lawn_.unit) {
      continue;
    }
    if (!caster.mesh) {
      caster.mesh = castingMesh(lawn_, caster);
    }
    // The cover's axes are the world's y, z and x.
    core.shadowScenes.place(
        {.mesh = caster.mesh, .rotation = {0, 0, 1, 1, 0, 0, 0, 1, 0}, .translation = {}});
  }
}

void Vegetation::pickRuns(const TerrainFrame &frame, psx::present::CoverView &view) {
  const psx::present::SceneCamera &camera = view.camera;
  // The drawn window's sides (the title's margins and rows) from the camera's centre.
  const float left = static_cast<float>(frame.bounds.left()) - camera.centreX;
  const float right = static_cast<float>(frame.bounds.right()) - camera.centreX;
  const float top = static_cast<float>(frame.bounds.topRow()) - camera.centreY;
  const float bottom = static_cast<float>(frame.bounds.bottomRow()) - camera.centreY;
  const auto inside = [&camera](float place, float depth, float side, float radius) {
    return camera.focal * place - side * depth > -radius * std::hypot(camera.focal, side);
  };
  // The column a ball's edge `x` across is seen in, its nearer or farther face showing it farthest
  // out.
  const auto column = [&camera, &view](float x, float depth, float radius, bool outward) {
    return camera.centreX +
           camera.focal * x / std::max(outward ? depth - radius : depth + radius, view.nearest);
  };
  std::vector<std::pair<float, psx::present::CoverRun>> seen;
  // Tufts [first, first + count), all within `radius` of `centre`, where any may show; `finer`
  // takes the ones near enough to bend instead.
  const auto show = [&](std::uint32_t first,
                        std::uint32_t count,
                        const std::array<float, 3> &centre,
                        float r,
                        auto &&finer) {
    std::array<float, 3> at{};
    for (std::size_t row = 0; row < 3; ++row) {
      at[row] = camera.rotation[row * 3] * centre[0] + camera.rotation[row * 3 + 1] * centre[1] +
                camera.rotation[row * 3 + 2] * centre[2] + camera.translation[row];
    }
    if (at[2] < view.nearest - r || !inside(at[0], at[2], left, r) ||
        !inside(-at[0], at[2], -right, r) || !inside(at[1], at[2], top, r) ||
        !inside(-at[1], at[2], -bottom, r)) {
      return;
    }
    const float distance = std::max(
        std::hypot(centre[0] - view.eye[0], centre[1] - view.eye[1], centre[2] - view.eye[2]) - r,
        0.0f);
    if (distance >= view.gone || finer(distance)) {
      return;
    }
    // In steps of a third of a doubling up, so neighbours share a run.
    constexpr auto kBlades = static_cast<float>(psx::present::kCoverBlades);
    const float standing = kBlades * psx::present::coverShare(view, distance) + 1.0f;
    const float step = std::exp2(std::ceil(3.0f * std::log2(standing)) / 3.0f);
    const psx::present::CoverRun run{
        .first = first,
        .count = count,
        .blades = static_cast<std::uint32_t>(std::min(std::ceil(step), kBlades)),
        .curved = distance < view.bent,
        .left = column(at[0] - r, at[2], r, at[0] < r),
        .right = column(at[0] + r, at[2], r, at[0] > -r)};
    if (!seen.empty() && !run.curved) {
      psx::present::CoverRun &last = seen.back().second;
      if (last.first + last.count == run.first && last.blades == run.blades && !last.curved) {
        last.count += run.count;
        last.left = std::min(last.left, run.left);
        last.right = std::max(last.right, run.right);
        seen.back().first = std::min(seen.back().first, distance);
        return;
      }
    }
    seen.emplace_back(distance, run);
  };
  // Near the camera each tuft is a run of its own: its bent blades are the dear ones, and a patch
  // there reaches across the whole view.
  for (const LawnPatch &patch : lawn_.patches) {
    show(patch.first, patch.count, patch.centre, patch.radius, [&](float distance) {
      if (distance >= view.bent) {
        return false;
      }
      for (std::uint32_t at = patch.first; at < patch.first + patch.count; ++at) {
        const psx::present::CoverTuft &tuft = lawn_.cover->tufts[at];
        show(at, 1, tuft.root, kTuftReach * tuft.spread + kBladeReach * lawn_.unit, [](float) {
          return false;
        });
      }
      return true;
    });
  }
  std::ranges::stable_sort(seen, {}, &std::pair<float, psx::present::CoverRun>::first);
  view.runs.reserve(seen.size());
  for (const auto &[distance, run] : seen) {
    view.runs.push_back(run);
  }
}

void Vegetation::draw(TerrainFrame &frame, const VegetationFacts &facts) {
  anchor_ = 0;
  Core &core = frame.core;
  if (facts.levels.empty() || psx::config::enh_int(cv_more_vegetation) == 0 ||
      core.shadowScenes.lighting()) {
    return;
  }
  const Lawn &lawn = lawnOf(core, facts);
  // The deepest terrain bin's first drawn packet.
  const std::uint32_t anchor = frame.memory.mem_r32(frame.markSlot(frame.deepestBin));
  if (!lawn.cover || anchor == 0) {
    return;
  }
  const psx::gte::RotationWords rw = frame.rotation();
  const auto element = [&rw](std::uint32_t index) {
    const std::uint32_t word = rw[index / 2];
    return static_cast<float>(
        static_cast<std::int16_t>(index % 2 == 0 ? word & 0xFFFFu : word >> 16));
  };
  // R11 R12 R13 / R21 R22 R23 / R31 R32 R33, 4.12 fixed point.
  std::array<float, 9> rot{};
  for (std::uint32_t i = 0; i < 9; ++i) {
    rot[i] = element(i) / 4096.0f;
  }
  const std::array<float, 3> camera{
      static_cast<float>(static_cast<std::int32_t>(frame.positionWord(0)) >>
                         guest_render_globals::kNearViewShift),
      static_cast<float>(static_cast<std::int32_t>(frame.positionWord(1)) >>
                         guest_render_globals::kNearViewShift),
      static_cast<float>(static_cast<std::int32_t>(frame.positionWord(2)) >>
                         guest_render_globals::kNearViewShift)};
  // The detail pass's view of a vertex (guest_terrain_mesh.cpp SectorProjector): R (cam1 - x,
  // cam2 - y, z - cam0), so the view is R' p + R (cam1, cam2, -cam0) with R's first two columns
  // negated.
  psx::present::SceneCamera view;
  for (std::size_t r = 0; r < 3; ++r) {
    view.rotation[r * 3] = -rot[r * 3];
    view.rotation[r * 3 + 1] = -rot[r * 3 + 1];
    view.rotation[r * 3 + 2] = rot[r * 3 + 2];
    view.translation[r] =
        rot[r * 3] * camera[1] + rot[r * 3 + 1] * camera[2] - rot[r * 3 + 2] * camera[0];
  }
  view.focal = static_cast<float>(core.gte().readControl(psx::gte::kH) & 0xFFFFu);
  view.centreX =
      static_cast<float>(static_cast<std::int32_t>(core.gte().readControl(psx::gte::kOfx))) /
      65536.0f;
  view.centreY =
      static_cast<float>(static_cast<std::int32_t>(core.gte().readControl(psx::gte::kOfy))) /
      65536.0f;
  const std::array<float, 3> eye{camera[1], camera[2], camera[0]};
  castShadows(core, eye);
  const float fadeEnd = facts.fadeEndWord != 0
                            ? static_cast<float>(core.mem_r32(facts.fadeEndWord)) / 4.0f
                            : static_cast<float>(facts.fadeEnd);
  constexpr float kFade = 4096.0f; // the detail passes' fade from near to far colour
  psx::present::CoverView shown{.cover = lawn.cover,
                                .camera = view,
                                .eye = eye,
                                .nearest = kNearest * lawn_.unit,
                                .unit = lawn_.unit,
                                .whole = kWhole * lawn_.unit,
                                .bent = kBent * lawn_.unit,
                                .gone = kGone * lawn_.unit,
                                .fadeFrom = fadeEnd - kFade,
                                .fadeTo = fadeEnd,
                                .farFrom = fadeEnd,
                                .farBack = facts.farBack};
  pickRuns(frame, shown);
  if (shown.runs.empty()) {
    return;
  }
  move(core, facts, shown);
  if (kVegetationChannel.enabled()) {
    std::size_t blades = 0;
    std::size_t curved = 0;
    for (const psx::present::CoverRun &run : shown.runs) {
      (run.curved ? curved : blades) += std::size_t{run.count} * run.blades;
    }
    lucent::debug("vegetation",
                  "eye ({}, {}, {}): {} runs, {} bent blades, {} straight",
                  eye[0],
                  eye[1],
                  eye[2],
                  shown.runs.size(),
                  curved,
                  blades);
  }
  view_ = core.coverViews.add(std::move(shown));
  anchor_ = anchor;
  core.depthTest.mark(kBladeSite, psx::present::DepthOrder::Object);
}

// The player's world x, y, z are the cover's z, x and y, a quarter the scale.
std::array<float, 3> Vegetation::playerAt(Core &core, const VegetationFacts &facts) {
  if (facts.player == 0) {
    return {};
  }
  const auto axis = [&core, &facts](std::uint32_t offset) {
    return static_cast<float>(guest_word::asSigned(guest_word::sra(
        core.mem_r32(facts.player + offset), guest_render_globals::kNearViewShift)));
  };
  return {axis(4), axis(8), axis(0)};
}

void Vegetation::move(Core &core, const VegetationFacts &facts, psx::present::CoverView &view) {
  constexpr float kPhasePerField = 0.045f;
  const std::uint64_t field = core.game->timing.displayField();
  view.wind =
      static_cast<float>(std::fmod(static_cast<double>(field) * kPhasePerField, 6283.185307));
  view.sway = kSway;
  if (facts.player == 0) {
    return;
  }
  const std::array<float, 3> here = playerAt(core, facts);
  const auto flat = [](const std::array<float, 3> &a, const std::array<float, 3> &b) {
    return std::hypot(a[0] - b[0], a[2] - b[2]);
  };
  if (!trail_.empty() &&
      (flat(trail_.back().at, here) > 700.0f * lawn_.unit || field < trail_.back().field)) {
    trail_.clear();
  }
  if (trail_.empty() ||
      (field != trail_.back().field && flat(trail_.back().at, here) > kFootStep * lawn_.unit)) {
    trail_.push_back({.at = here, .field = field});
    if (trail_.size() >= psx::present::kCoverFeet) {
      trail_.erase(trail_.begin());
    }
  }
  view.press = kFootReach * lawn_.unit;
  std::size_t foot = 0;
  for (const Foot &past : trail_) {
    const float age = static_cast<float>(field - std::min(field, past.field)) / kTrailFields;
    view.feet[foot++] = {past.at[0], past.at[1], past.at[2], std::clamp(1.0f - age, 0.0f, 1.0f)};
  }
  view.feet[foot] = {here[0], here[1], here[2], 1.0f};
}

void Vegetation::link(Core &core, std::uint32_t root) {
  if (anchor_ == 0) {
    return;
  }
  // A table flattened before and never walked keeps no stale lawn.
  core.hostPackets.discard(root);
  using psx::gpu::HostEntryWords;
  const auto scene = HostEntryWords::coverScene({.view = view_, .templates = 1});
  core.hostPackets.insertAfter(
      core,
      root,
      anchor_,
      psx::gpu::PacketBuffer<HostEntryWords::kCoverSceneWords>(std::span(scene)).view(),
      kBladeSite);
  // Its template: a point (no area) with the draw state the lawn is drawn in.
  const psx::gte::ProjectedVertex point = psx::gte::ProjectedVertex::nearest(GtePlace{
      .x = 0.0f, .y = 0.0f, .z = kNearest * lawn_.unit, .back = 0.0f, .model = kBladeSite});
  const std::array<psx::gpu::HostTriangle, 1> pattern{
      {{.corner = {point, point, point}, .colour = {0x808080u, 0x808080u, 0x808080u}}}};
  core.hostPackets.insertTrianglesAfter(core, root, anchor_, pattern, kBladeSite);
  anchor_ = 0;
}

} // namespace spyro::guest_terrain
