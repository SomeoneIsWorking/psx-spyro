#include "render/real_shadows.h"

#include "core.h"
#include "enhancement_gate.h"
#include "gte_registers.h"
#include "host_entry_words.h"

#include <lucent/log.h>

namespace spyro::real_shadows {
namespace {

psx::config::Var<long> cv_real_shadows("real_shadows", 0, psx::config::kSaved);
// How far back from Spyro the light's eye stands, in camera distances, and half the shadow map's width across the
// light at the far cascade: the level the shadows reach.
psx::config::Var<long> cv_eye_distance("real_shadows_eye", 5, psx::config::kSaved);
psx::config::Var<long> cv_reach("real_shadows_reach", 16384, psx::config::kSaved);
const psx::config::Registration kRegistration{cv_real_shadows, cv_eye_distance, cv_reach};
const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "real_shadows",
                                          .label = "Real shadows",
                                          .unit = "",
                                          .var = &cv_real_shadows,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn};

constexpr float kMatrixOne = 4096.0F;
constexpr float kFixed = 65536.0F;
// The draws' view units are world units >> 2.
constexpr float kViewUnit = 4.0F;

} // namespace

const psx::game::TitleIntSetting &setting() {
  return kSetting;
}

bool enabled() {
  return psx::config::enh_int(cv_real_shadows) != 0;
}

double eyeDistance() {
  return static_cast<double>(psx::config::enh_int(cv_eye_distance));
}

float reach() {
  return static_cast<float>(psx::config::enh_int(cv_reach));
}

bool replacesBlobs(Core &core) {
  return core.shadowScenes.lighting() || core.shadowScenes.current().has_value();
}

psx::present::SceneCamera sceneCamera(Core &core,
                                      const std::array<std::uint32_t, 5> &matrix,
                                      const std::array<std::int32_t, 3> &position) {
  psx::present::SceneCamera camera;
  for (std::size_t r = 0; r < 3; ++r) {
    std::array<float, 3> row{};
    for (std::size_t c = 0; c < 3; ++c) {
      const std::size_t i = r * 3 + c;
      row.at(c) =
          static_cast<float>(static_cast<std::int16_t>(matrix.at(i / 2) >> (16u * (i % 2)))) /
          kMatrixOne;
    }
    // The matrix turns (-y, -z, x) of an offset from the camera; the scene camera turns world
    // offsets.
    camera.rotation.at(r * 3) = row[2];
    camera.rotation.at(r * 3 + 1) = -row[0];
    camera.rotation.at(r * 3 + 2) = -row[1];
  }
  for (std::size_t r = 0; r < 3; ++r) {
    float offset = 0.0F;
    for (std::size_t c = 0; c < 3; ++c) {
      offset -= camera.rotation.at(r * 3 + c) * static_cast<float>(position.at(c)) / kViewUnit;
    }
    camera.translation.at(r) = offset;
  }
  psx::cpu::Gte &gte = core.gte();
  camera.focal = static_cast<float>(gte.readControl(psx::gte::kH) & 0xFFFFu);
  camera.centreX =
      static_cast<float>(static_cast<std::int32_t>(gte.readControl(psx::gte::kOfx))) / kFixed;
  camera.centreY =
      static_cast<float>(static_cast<std::int32_t>(gte.readControl(psx::gte::kOfy))) / kFixed;
  return camera;
}

psx::present::SceneCamera sceneCamera(Core &core, const guest_render_globals::Globals &globals) {
  std::array<std::uint32_t, 5> words{};
  for (std::uint32_t i = 0; i < 9; ++i) {
    words.at(i / 2) |= static_cast<std::uint32_t>(core.mem_r16(globals.cameraRotation + 2u * i))
                       << (16u * (i % 2));
  }
  std::array<std::int32_t, 3> place{};
  for (std::uint32_t axis = 0; axis < 3; ++axis) {
    place.at(axis) = static_cast<std::int32_t>(core.mem_r32(globals.cameraPosition + 4u * axis));
  }
  return sceneCamera(core, words, place);
}

void linkScene(Core &core, std::uint32_t head, const psx::present::SceneCamera &view) {
  const std::optional<std::uint32_t> id = core.shadowScenes.current();
  if (!id || core.shadowScenes.lighting()) {
    return;
  }
  const auto words = psx::gpu::HostEntryWords::shadowScene({.id = *id, .view = view});
  core.hostPackets.insertBefore(core, head, head, words);
  lucent::debug("shadow",
                "scene {} linked before {:08X}, view focal {} centre ({},{})",
                *id,
                head,
                view.focal,
                view.centreX,
                view.centreY);
}

} // namespace spyro::real_shadows
