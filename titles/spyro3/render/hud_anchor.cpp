#include "spyro3/render/hud_anchor.h"

#include "core.h"
#include "native_dispatch.h"
#include "render/hud/ui_anchor.h"
#include "spyro3/render/hud_slide.h"
#include "spyro3/render/sprite_fonts.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace spyro3::hud_anchor {
namespace {

constexpr std::uint32_t kFirstWidget = 0x80067248u;
constexpr std::uint32_t kWidgetBytes = 0x54u;
constexpr std::size_t kWidgetCount = 8;
constexpr std::uint32_t kPlacement = 0x18u; // byte
constexpr std::uint32_t kDrawer = 0x34u;    // word, 0 in an empty slot

std::uint32_t widgetAt(std::size_t slot) {
  return kFirstWidget + static_cast<std::uint32_t>(slot) * kWidgetBytes;
}

// The slot's x is its first halfword and its y the next.
void moveWidget(Core &core, std::uint32_t widget, std::int32_t columns) {
  if (columns != 0) {
    core.mem_w16(widget, static_cast<std::uint16_t>(core.mem_r16(widget) + columns));
  }
}

void iconEmitter(Core *core) {
  const std::uint32_t sprite = core->r[4];
  const std::uint32_t firstPacket = hud_slide::primitiveCursor(*core);
  if (psx::cpu::callOriginalOrPropagate(*core, kIconEmitter)) {
    hud_slide::placeEmitted(*core, firstPacket);
    sprite_fonts::emitted(*core, sprite, firstPacket);
  }
}

void valueEmitter(Core *core) {
  hud_slide::drawValue(*core);
}

} // namespace

void drawPass(Core &core) {
  std::array<std::int32_t, kWidgetCount> moved{};
  for (std::size_t slot = 0; slot < kWidgetCount; ++slot) {
    const std::uint32_t widget = widgetAt(slot);
    if (core.mem_r32(widget + kDrawer) != 0) {
      moved[slot] = spyro::ui_anchor::correction(
          core,
          {.name = "hud-widget", .index = slot},
          widgetAnchor(core.mem_r8(widget + kPlacement),
                       static_cast<std::int16_t>(core.mem_r16(widget + 2u))));
      moveWidget(core, widget, moved[slot]);
    }
  }
  (void)psx::cpu::callOriginalOrPropagate(core, kHudPass);
  for (std::size_t slot = 0; slot < kWidgetCount; ++slot) {
    moveWidget(core, widgetAt(slot), -moved[slot]);
  }
}

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kIconEmitter, "spyro3-hud-icon", iconEmitter);
  psx::cpu::installNativeOverride(core, kValueEmitter, "spyro3-hud-value", valueEmitter);
}

} // namespace spyro3::hud_anchor
