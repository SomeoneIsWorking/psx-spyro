#include "spyro2/core/debug_menu.h"

#include "spyro2/core/boot_facts.h"
#include "spyro2/core/continue_menu.h"
#include "spyro2/core/warp.h"
#include "spyro2/render/render_facts.h"

#include "core.h"
#include "core/session.h"

namespace spyro2 {
namespace {

// The cheat matcher 0x800543DC, run by the pause menu 0x800176A4, calls the effect with the matched
// table row; row 1 rolls the credits (0x8001A910, state 10).
constexpr spyro::CreditsCheat kCreditsCheat{.effect = 0x80054518u, .credits = 1u};

} // namespace

DebugMenu::DebugMenu()
    : spyro::DebugMenu(
          &Warp::worlds,
          &mobys_,
          kBootPrefixFacts.cut,
          {.title = kTitleScreenGameState},
          kCreditsCheat),
      mobys_({.gameState = kGameState,
              .mobysWord = kMobyFacts.firstRecordWord,
              .spyro = kDrawMotion.spyro}) {
  section("Save");
  verb({
      .name = "save",
      .summary = "Write a save slot through the pause menu's save menu",
      .params = {psx::game::DebugParam::integer("slot", 0, 2)},
      .run =
          [this](const psx::game::DebugCall &call) {
            const std::uint32_t slot = call.values.u32(0);
            call.reply = spyro::session(call.core)
                             .warp->arm(call.core,
                                        call.core.mem_r32(kBootPrefixFacts.cut.levelId),
                                        {.ready = [this](Core &core) { return mobys_.inActiveField(core); },
                                         .apply = [slot](Core &core) {
                                           return continue_menu::openSaveMenu(core, slot);
                                         }});
          },
      .refusal =
          [this](Core &core) {
            return mobys_.inActiveField(core) ? std::string() : "gameplay is not in an active field";
          },
  });
}

} // namespace spyro2
