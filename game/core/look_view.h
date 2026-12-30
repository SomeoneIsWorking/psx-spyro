// look_view.h — the look view of Spyro 2 and 3 (camera mode 7, Triangle held; its substates 3 and 4
// are the aim of a held object or a power-up): the mouse's counts and the right stick added to the
// two angles the game turns the view by, within its own limits. The title's camera target function
// (S2 0x8001FA58, S3 0x800144B4) adds the directions to the same words and clamps them.
#pragma once

#include <cstdint>

class Core;

namespace spyro {

struct LookViewFacts {
  std::uint32_t cameraTarget; // sets the camera's target row from its mode, once a tick
  std::uint32_t freeTurn;     // a flag word whose `freeTurnBit` lets the aim turn all the way round
  std::uint32_t freeTurnBit;  // 0 for none
  // The title's aims outside mode 7, before the camera's target is set; may be null.
  void (*otherAims)(Core &core);
};

void registerLookView(Core &core, const LookViewFacts &facts);

} // namespace spyro
