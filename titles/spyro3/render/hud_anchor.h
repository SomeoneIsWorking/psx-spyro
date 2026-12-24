// hud_anchor.h — Spyro 3's HUD in widescreen: each widget moved as one piece to the side it stood
// at in 4:3, by `spyro::ui_anchor`.
//
// FUN_8002803C puts a widget in one of eight 0x54-byte slots from 80067248, placed from the table
// its slot indexes: the gem counter at the top left, the lives at the top centre, the eggs at the
// top right, and a level's own widgets in those and at the middle and bottom. Byte 0x18 says which
// side it is laid out from: 4 the left, 8 the right, neither the centre. The HUD pass FUN_80029E48
// calls each slot's drawer (its word 0x34, resident or the level's), and every drawer starts at the
// slot's x; so the pass runs with that x moved, and sliding or flying parts move with it.
#pragma once

#include "core/session.h"
#include "render/hud/ui_anchor.h"

#include <cstdint>
#include <optional>
#include <utility>

class Core;

namespace spyro3::hud_anchor {

inline constexpr std::uint32_t kHudPass = 0x80029E48u;

// The two emitters the widget drawers draw through.
inline constexpr std::uint32_t kIconEmitter = 0x800289C8u;
inline constexpr std::uint32_t kValueEmitter = 0x800291B8u;

constexpr spyro::ui_anchor::Anchor widgetAnchor(std::uint8_t placement, std::int16_t y) {
  if ((placement & 4u) != 0) {
    return spyro::ui_anchor::leftAt(y);
  }
  if ((placement & 8u) != 0) {
    return spyro::ui_anchor::Anchor::RightEdge;
  }
  return spyro::ui_anchor::Anchor::Centred;
}

class DrawState {
public:
  // The earlier tick's slide FUN_80029708 handed on, for the digit drawer its caller (at `sp`)
  // calls next inside the same replay run with the slide `handed`.
  struct SlideCarry {
    std::uint32_t run = 0;
    std::uint32_t sp = 0;
    std::int32_t handed = 0;
    std::int32_t earlier = 0;
  };
  void carry(const SlideCarry &carry) {
    carry_ = carry;
  }
  void dropCarry() {
    carry_.reset();
  }
  [[nodiscard]] std::optional<std::int32_t>
  takeCarry(std::uint32_t run, std::uint32_t sp, std::int32_t handed) {
    const std::optional<SlideCarry> taken = std::exchange(carry_, std::nullopt);
    if (!taken || taken->run != run || taken->sp != sp || taken->handed != handed) {
      return std::nullopt;
    }
    return taken->earlier;
  }

private:
  std::optional<SlideCarry> carry_;
};

// FUN_80029E48, its widgets moved to their sides.
void drawPass(Core &core);

// Install the emitter overrides for this Core's resident SCUS_944.67 image.
void registerOverrides(Core &core);

} // namespace spyro3::hud_anchor
