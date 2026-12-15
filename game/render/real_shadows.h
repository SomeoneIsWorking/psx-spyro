// real_shadows.h — what Spyro 1/2/3 share for psxport's shadow pass (plan 0258): the settings row,
// the camera a draw projects through as a present::SceneCamera, and the scene entry the frame's
// chain starts with.
#pragma once

#include "frame_record.h"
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
