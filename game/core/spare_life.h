// spare_life.h — Infinite Lives over the routine each title's death goes through, which takes the
// life or starts the game over.
#pragma once

#include "core.h"
#include "infinite_lives.h"
#include "native_dispatch.h"

#include <cstdint>
#include <optional>

namespace spyro {

struct DeathProgram {
  std::uint32_t takeLife = 0;
  std::uint32_t lives = 0; // a word
  // Where a caller that gave the life itself, for a respawn that costs none, gets back; 0 for no
  // such caller.
  std::uint32_t paidReturn = 0;
};

template <const DeathProgram &Program> void installSpareLife(Core &core) {
  psx::cpu::installNativeOverride(core, Program.takeLife, "spare-life", [](Core *running) {
    std::optional<psx::game::SpareLife> spare;
    if (running->r[31] != Program.paidReturn) {
      spare.emplace(*running, psx::game::LifeCount{.address = Program.lives});
    }
    (void)psx::cpu::callOriginalOrPropagate(*running, Program.takeLife);
  });
}

} // namespace spyro
