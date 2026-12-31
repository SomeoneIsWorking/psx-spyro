// scene_sound.h — Spyro 2's story scenes: their sound goes to sound RAM when the drive would have
// brought it.
#pragma once

class Core;

namespace spyro2::scene_sound {

void registerOverrides(Core &core);

} // namespace spyro2::scene_sound
