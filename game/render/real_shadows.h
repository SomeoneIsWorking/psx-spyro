// real_shadows.h — what Spyro 1/2/3 share for psxport's shadow pass (plan 0258): the settings row,
// the sun, where the light's eye stands, the camera a draw projects through as a
// present::SceneCamera, and the scene entry the frame's chain starts with.
#pragma once

#include "frame_record.h"
#include "shadow_scene.h"
#include "render/field/guest_render_globals.h"
#include "title_settings.h"

#include <array>
#include <cstdint>

class Core;

namespace spyro::real_shadows {

const psx::game::TitleIntSetting &setting();
[[nodiscard]] bool enabled();
// The light's eye distance from Spyro in camera distances, and the shadow map's half width across the light.
[[nodiscard]] double eyeDistance();
[[nodiscard]] float reach();

// The sun's way down: SCUS_942.28's g_anWorldLightDirVec (InitLightVectorConstants 0x80058C7C), the
// light Spyro 1's moby shading loads, a sun about 39 degrees up on the other side. Spyro 2 and 3
// load none (their GTE light matrix only ever holds the camera's, SCUS_944.25 0x8004A91C, and their
// models carry baked colours), so they cast from the same sun.
inline constexpr std::array<double, 3> kLightVector{-0x9D5, -0x99A, -0xB20};

// Where one draw from the light looks from: on the light's line through Spyro, eyeDistance()
// camera distances back from him.
struct LightEye {
  std::array<std::int32_t, 3> eye{};
  // The light's way in the camera matrix's order, (-y, -z, x) of a world vector, unit length.
  std::array<double, 3> turned{};
  // What lay within a depth of the camera lies within that depth plus this of the eye.
  std::uint32_t further = 0;
};
[[nodiscard]] LightEye lightEye(Core &core, std::uint32_t spyro, std::uint32_t cameraPosition);
// An angle in the guest's unit, 4096 a turn.
[[nodiscard]] std::uint32_t guestAngle(double radians);
// The light psxport casts from, the draw at `eye` projecting through `projection`.
[[nodiscard]] psx::present::ShadowLight light(Core &core,
                                              const std::array<std::uint32_t, 5> &projection,
                                              const std::array<std::int32_t, 3> &eye);

// The guest's blob shadows give way while a draw runs from the light or shades against it.
[[nodiscard]] bool replacesBlobs(Core &core);

// A camera matrix in the GTE's control-word packing and its world position: the draw's view is the
// matrix times the offset (y, z, x) of a world point from the position, y and z negated, >> 2, near
// view units (the terrain's sphere test and the moby walk form it so), through the GTE's H and
// screen offset.
[[nodiscard]] psx::present::SceneCamera sceneCamera(Core &core,
                                                    const std::array<std::uint32_t, 5> &matrix,
                                                    const std::array<std::int32_t, 3> &position);
// The same read from the image's camera matrix halfwords and position words.
[[nodiscard]] psx::present::SceneCamera sceneCamera(Core &core,
                                                    const guest_render_globals::Globals &globals);

// The frame's chain from `head` starts with the current shadow scene's entry, seen through `view`;
// nothing while no scene is current or the draw is from the light.
void linkScene(Core &core, std::uint32_t head, const psx::present::SceneCamera &view);

} // namespace spyro::real_shadows
