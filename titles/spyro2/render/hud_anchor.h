// hud_anchor.h — Spyro 2's HUD in widescreen: each element moved as one piece to the side it stood
// at in 4:3, by `spyro::ui_anchor`.
//
// The HUD pass FUN_80053E78 (from the object draw FUN_800155A0, bit 0x20) draws the counters
// FUN_8005251C(element, image, x, y) with the gems at x 0x28 and the orbs at 0x198, the health
// meter FUN_80052D84 at the right, the lives FUN_80052B88 and the message boxes across the centre,
// and last the level's own HUD through the pointer at 80067158. Every sprite and quad goes through
// FUN_800520CC(image, x, y, size).
//
// A level's HUD is overlay code. It draws counters, FUN_80052690(element, image, x, y, total)
// "n/m", the clock FUN_80052960(time, x, y), its own sprites, bars out of FUN_8004D2D8(x0, x1, y0,
// y1) and a packet of its own, and the level map FUN_80053454 at x 0x18. All of it is at the left
// (up to x 0x145, a speedway's last target icon in flight) or at the right (from x 0x148, that
// clock's 0x14A).
#pragma once

#include "render/hud/ui_anchor.h"

#include <array>
#include <cstdint>

class Core;

namespace spyro2::hud_anchor {

inline constexpr std::uint32_t kHudPass = 0x80053E78u;
inline constexpr std::uint32_t kSpriteEmitter = 0x800520CCu;
inline constexpr std::uint32_t kCounterDrawer = 0x8005251Cu;
inline constexpr std::uint32_t kRatioDrawer = 0x80052690u;
inline constexpr std::uint32_t kClockDrawer = 0x80052960u;
inline constexpr std::uint32_t kBox = 0x8004D2D8u;

// Where the level map's body starts and ends (80053454..8005389C).
inline constexpr std::uint32_t kLevelMap = 0x80053454u;
inline constexpr std::uint32_t kLevelMapEnd = 0x8005389Cu;

// The lowest address a level's overlay code runs at; every resident routine lies below.
inline constexpr std::uint32_t kOverlayCode = 0x8006D000u;

// The return addresses of the meter drawer FUN_80052D84's five `jal 0x800520CC`
// (80052E8C, 80052EA0, 80052EB4, 80052F0C, 80052F34).
inline constexpr std::array<std::uint32_t, 5> kMeterEmitterReturns = {
    0x80052E94u, 0x80052EA8u, 0x80052EBCu, 0x80052F14u, 0x80052F3Cu};

// The first x of the elements at the right.
inline constexpr std::int32_t kRightSide = 0x148;

constexpr spyro::ui_anchor::Anchor sideOf(std::int32_t x, std::int32_t y) {
  return x < kRightSide ? spyro::ui_anchor::leftAt(y) : spyro::ui_anchor::Anchor::RightEdge;
}

// Whether the HUD pass is running: overlay code draws menus and result screens through the same
// routines outside it, laid out for the whole screen.
class PassState {
public:
  void begin() {
    running_ = true;
  }
  void end() {
    running_ = false;
  }
  [[nodiscard]] bool running() const {
    return running_;
  }

private:
  bool running_ = false;
};

// FUN_80053E78, its elements moved to their sides.
void drawPass(Core &core);

// A packet the overlay link is called with, by its caller's return address: the bar fills a level's
// HUD links itself and the level map's arrow move to their sides.
void placePacket(Core &core, std::uint32_t packet);

// Install the drawer and emitter overrides for this Core's resident SCUS_944.25 image.
void registerOverrides(Core &core);

} // namespace spyro2::hud_anchor
