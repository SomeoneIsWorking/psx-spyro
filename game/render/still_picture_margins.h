// still_picture_margins.h — the game over's picture in a widened canvas (Spyro 2 and 3).
#pragma once

#include "core.h"
#include "core/draw_section.h"
#include "native_dispatch.h"

#include <cstdint>

namespace spyro::still_picture_margins {

// The game over's draw handler: step 0 is the fall, drawn in 3D; steps 1 and 2 draw the picture,
// four 128x216 sprites from the whole 512-dot half of VRAM, so nothing of it lies past the 4:3
// edges.
struct Facts {
  std::uint32_t handler = 0;
  std::uint32_t step = 0;
};

// After the handler and before the draw body's PutDrawEnv: while the picture shows on a widened
// canvas, both draw buffers clear to black. They hold the level's sky colour, which the picture
// covers at 4:3.
void blacken(Core &core, const Facts &facts, const DrawSectionFacts &section);

template <const Facts &facts, const DrawSectionFacts &section> void install(Core &core) {
  psx::cpu::installNativeOverride(core, facts.handler, "still-picture-margins", [](Core *running) {
    if (psx::cpu::callOriginalOrPropagate(*running, facts.handler)) {
      blacken(*running, facts, section);
    }
  });
}

} // namespace spyro::still_picture_margins
