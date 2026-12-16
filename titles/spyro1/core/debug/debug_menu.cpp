#include "spyro1/core/debug/debug_menu.h"

#include "spyro1/core/debug/warp.h"
#include "spyro1/core/frame/continue_menu.h"
#include "spyro1/core/frame/frame_driver.h"
#include "spyro1/core/guest_functions.h"
#include "spyro1/core/guest_globals.h"

#include "core.h"
#include "core/session.h"
#include "guest_call.h"

#include <lucent/log.h>

#include <limits>

namespace spyro1 {
namespace {

using psx::game::DebugCall;
using psx::game::DebugParam;
using psx::game::WarpPlace;

constexpr std::uint32_t kFirstWorld = 1u;
constexpr std::uint32_t kLastWorld = 6u;
constexpr std::uint32_t kLevelsPerWorld = 6u;
// A world coordinate is a signed word.
constexpr std::int64_t kMinWorld = std::numeric_limits<std::int32_t>::min();
constexpr std::int64_t kMaxWorld = std::numeric_limits<std::int32_t>::max();

// EnterPauseMenu(1), what Start in play calls (GamestateUpdate 0x8003385C), and PauseMenu_Update,
// which takes Cross (the title's pad bit 0x40) on the row once g_nMenuDrawFrames reaches 5.
constexpr std::uint32_t kEnterPauseMenu = 0x8002C420u;
constexpr std::uint32_t kPauseMenuUpdate = 0x8002E12Cu;
constexpr std::uint32_t kPadCross = 0x40u;
constexpr std::uint32_t kPauseInputDraws = 5u;
// The save host (actor type 110) whose prompt BeginSaveMenuFromWorld opens (open-spyro save_menu.h).
constexpr std::uint32_t kSaveHostClass = 110u;

std::uint32_t levelIndex(std::uint32_t level) {
  return (level / 10u - 1u) * kLevelsPerWorld + level % 10u;
}

// The level is loaded and playing, and `also` holds where given.
spyro::Warp::Placement placementIn(std::uint32_t level,
                                   std::function<std::string(Core &)> apply,
                                   std::function<bool(Core &)> also = {}) {
  return {
      .ready =
          [level, also = std::move(also)](Core &core) {
            return teleport::inActiveField(core) && core.mem_r32(guest::kLevelId) == level &&
                   (!also || also(core));
          },
      .apply = std::move(apply),
  };
}

// Pause in `level`, then EXIT LEVEL once the menu takes input: the player's way into GS_ExitLevel.
spyro::Warp::Placement exitPlacement(std::uint32_t level) {
  spyro::Warp::Placement pause = placementIn(level, [](Core &placed) {
    psx::cpu::callGuestNow(placed, "debug-pause", kEnterPauseMenu, 1u);
    return std::string("paused");
  });
  pause.next = [level] {
    return spyro::Warp::Placement{
        .ready =
            [level](Core &core) {
              return core.mem_r32(guest::kGamestate) == guest::kGamestatePauseMenu &&
                     core.mem_r32(guest::kLevelId) == level &&
                     core.mem_r32(guest::kMenuDraws) >= kPauseInputDraws;
            },
        .apply =
            [](Core &core) {
              const std::uint32_t pressed = core.mem_r32(guest::kPad);
              core.mem_w32(guest::kPauseMenuCursor, guest::kPauseRowExit);
              core.mem_w32(guest::kPad, kPadCross);
              psx::cpu::callGuestNow(core, "debug-exit-level", kPauseMenuUpdate);
              core.mem_w32(guest::kPad, pressed);
              return lucent::format("exit level: gamestate {}", core.mem_r32(guest::kGamestate));
            },
    };
  };
  return pause;
}

} // namespace

DebugMenu::DebugMenu()
    : spyro::DebugMenu(
          [this](Core &core) {
            return worlds(core);
          },
          &mobys_,
          kFrameCutFacts,
          {.title = guest::kGamestateTitleScreen, .pause = guest::kGamestatePauseMenu},
          {.effect = guest::kCheatApplyEffect, .credits = guest::kCheatCredits}) {
  section("Save");
  verb({
      .name = "save",
      .summary = "Write a save slot through the level's save host's prompt",
      .params = {DebugParam::integer("slot", 0, 2)},
      .run =
          [this](const DebugCall &call) {
            const std::uint32_t slot = call.values.u32(0);
            call.reply = spyro::session(call.core)
                             .warp->arm(call.core,
                                        call.core.mem_r32(guest::kLevelId),
                                        {.ready = [](Core &core) { return teleport::inActiveField(core); },
                                         .apply = [this, slot](Core &core) {
                                           const auto hosts = mobys_.ofClass(core, kSaveHostClass);
                                           if (hosts.empty()) {
                                             return std::string("this level has no save host");
                                           }
                                           return continue_menu::openSaveMenu(core, hosts.front().address, slot);
                                         }});
          },
      .refusal =
          [](Core &core) {
            return teleport::inActiveField(core) ? std::string() : "gameplay is not in an active field";
          },
  });
  section("Portals and Dragons");
  verb({
      .name = "gates",
      .summary = "List the level's portals and their paths",
      .run =
          [](const DebugCall &call) {
            call.reply = teleport::listGates(call.core);
          },
      .inMenu = false,
  });
  verb({
      .name = "where",
      .summary = "Spyro's position and heading",
      .run =
          [](const DebugCall &call) {
            call.reply = teleport::where(call.core);
          },
      .inMenu = false,
  });
  verb({
      .name = "spyro-at",
      .summary = "Place Spyro at a world position and heading",
      .params = {DebugParam::integer("x", kMinWorld, kMaxWorld),
                 DebugParam::integer("y", kMinWorld, kMaxWorld),
                 DebugParam::integer("z", kMinWorld, kMaxWorld),
                 DebugParam::integer("heading", 0, teleport::kHeadingTurn - 1)},
      .run =
          [](const DebugCall &call) {
            call.reply =
                teleport::toPosition(call.core,
                                     {.x = static_cast<std::int32_t>(call.values.value(0)),
                                      .y = static_cast<std::int32_t>(call.values.value(1)),
                                      .z = static_cast<std::int32_t>(call.values.value(2))},
                                     static_cast<std::uint32_t>(call.values.value(3)));
          },
      .refusal =
          [](Core &core) {
            return teleport::inActiveField(core) ? std::string()
                                                 : "gameplay is not in an active field";
          },
      .inMenu = false,
  });
  verb({
      .name = "dragons",
      .summary = "List the level's crystal dragons",
      .run =
          [this](const DebugCall &call) {
            call.reply = mobys_.list(call.core, guest::kMobyClassCrystalDragon);
          },
      .inMenu = false,
  });
}

std::vector<spyro::WarpWorld> DebugMenu::worlds(Core &core) const {
  std::vector<spyro::WarpWorld> worlds;
  for (std::uint32_t world = kFirstWorld; world <= kLastWorld; ++world) {
    std::string worldName = spyro::guestName(core, guest::kTitleCardNames + world * 4u);
    if (worldName.empty()) {
      return {};
    }
    spyro::WarpWorld entry{.name = worldName};
    for (std::uint32_t level = world * 10u; level < world * 10u + kLevelsPerWorld; ++level) {
      if (!Warp::levelExists(level)) {
        continue;
      }
      const std::uint32_t index = levelIndex(level);
      const bool homeworld = level % 10u == 0u;
      spyro::WarpLevel warpLevel{
          .id = level,
          .name = homeworld ? worldName : spyro::guestName(core, guest::kLevelNames + index * 4u),
      };
      if (warpLevel.name.empty()) {
        return {};
      }
      if (homeworld) {
        const std::uint32_t talker = guest::kMobyClassHomeTalker + world - kFirstWorld;
        warpLevel.arrivals.push_back({
            .name = "balloonist",
            .arrive =
                [this, level, talker](Core &target) {
                  // Out of the talker's rearm range first, then in front of it once rearmed.
                  spyro::Warp::Placement approach =
                      placementIn(level, [this, talker](Core &placed) {
                        return teleport::toTalkerApproach(placed, mobys_, talker);
                      });
                  approach.next = [this, level, talker] {
                    return placementIn(
                        level,
                        [this, talker](Core &placed) {
                          return teleport::toTalker(placed, mobys_, talker);
                        },
                        [this, talker](Core &placed) {
                          return teleport::talkerReady(placed, mobys_, talker);
                        });
                  };
                  return spyro::session(target).warp->arm(target, level, std::move(approach));
                },
        });
      } else {
        const std::uint32_t hub = world * 10u;
        warpLevel.arrivals.push_back({
            .name = "portal",
            .arrive =
                [hub, level](Core &target) {
                  return spyro::session(target).warp->arm(
                      target, hub, placementIn(hub, [level](Core &placed) {
                        return teleport::toPortal(placed, level);
                      }));
                },
        });
        warpLevel.arrivals.push_back({
            .name = "exit",
            .arrive =
                [level](Core &target) {
                  return spyro::session(target).warp->arm(target, level, exitPlacement(level));
                },
        });
      }
      const std::uint32_t dragons = core.mem_r8(guest::kLevelDragonTotals + index);
      for (std::uint32_t dragon = 0; dragon < dragons; ++dragon) {
        warpLevel.arrivals.push_back({
            .name = lucent::format("dragon {}", dragon + 1u),
            .arrive =
                [this, level, dragon](Core &target) {
                  return spyro::session(target).warp->arm(
                      target, level, placementIn(level, [this, dragon](Core &placed) {
                        return mobys_.teleport(placed, guest::kMobyClassCrystalDragon, dragon);
                      }));
                },
        });
      }
      entry.levels.push_back(std::move(warpLevel));
    }
    worlds.push_back(std::move(entry));
  }
  return worlds;
}

} // namespace spyro1
