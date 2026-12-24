#include "spyro2/render/hud_anchor.h"

#include "core.h"
#include "core/boot_prefix_frame_driver.h"
#include "game.h"
#include "native_dispatch.h"
#include "render/hud/ui_anchor.h"
#include "spyro2/core/title_state.h"
#include "spyro2/render/hud_element.h"

#include <algorithm>
#include <optional>
#include <span>

namespace spyro2::hud_anchor {
namespace {

using spyro::ui_anchor::Anchor;

PassState &passState(Core &core) {
  return titleState(core).hud;
}

std::int32_t signedOf(std::uint32_t word) {
  return static_cast<std::int32_t>(word);
}

bool fromLevelMap(std::uint32_t returnAddress) {
  return returnAddress >= kLevelMap && returnAddress < kLevelMapEnd;
}

// The side of what the level's HUD draws at (x, y) from a call returning to `returnAddress`;
// nullopt for a call from a resident drawer, whose x is already moved, and for one outside the HUD
// pass.
std::optional<Anchor>
levelAnchor(Core &core, std::uint32_t returnAddress, std::int32_t x, std::int32_t y) {
  if (!passState(core).running()) {
    return std::nullopt;
  }
  if (fromLevelMap(returnAddress)) {
    return Anchor::LeftEdge;
  }
  return returnAddress >= kOverlayCode ? std::optional(sideOf(x, y)) : std::nullopt;
}

// A drawer that lays a whole element out from the x in argument register `XArgument` and the y in
// the next.
template <std::uint32_t Drawer, std::uint32_t XArgument> void elementDrawer(Core *core) {
  if (passState(*core).running()) {
    spyro::ui_anchor::shiftArgument(
        *core,
        XArgument,
        {.name = "hud-element", .index = Drawer},
        sideOf(signedOf(core->r[XArgument]), signedOf(core->r[XArgument + 1])));
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, Drawer);
}

// FUN_800520CC(image, x, y, size): the emitted x is $a1; its y lies where the caller's slide put
// it.
void spriteEmitter(Core *core) {
  const std::uint32_t returnAddress = core->r[31];
  const bool meter =
      std::ranges::find(kMeterEmitterReturns, returnAddress) != kMeterEmitterReturns.end();
  const std::optional<Anchor> anchor =
      meter ? std::optional(Anchor::RightEdge)
            : levelAnchor(*core, returnAddress, signedOf(core->r[5]), signedOf(core->r[6]));
  if (anchor) {
    spyro::ui_anchor::shiftArgument(
        *core, 5, {.name = "hud-sprite", .index = returnAddress}, *anchor);
  }
  spyro::HudSlide &slide =
      core->game->frameDriverAs<spyro::BootPrefixFrameDriver>().motion().hudSlide();
  hud_element::draw(*core, slide.takeRemainder(*core).y);
}

// FUN_8004D2D8(x0, x1, y0, y1).
void box(Core *core) {
  const std::uint32_t returnAddress = core->r[31];
  if (const auto anchor =
          levelAnchor(*core, returnAddress, signedOf(core->r[4]), signedOf(core->r[6]))) {
    const spyro::ui_anchor::Element element{.name = "hud-box", .index = returnAddress};
    spyro::ui_anchor::shiftArgument(*core, 4, element, *anchor);
    spyro::ui_anchor::shiftArgument(*core, 5, element, *anchor);
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, kBox);
}

// The x halfwords of the two untextured polygons a HUD links itself: the bars' POLY_F4 and the map
// arrow's POLY_G3.
constexpr std::array<std::uint32_t, 4> kFlatQuadX = {0x08u, 0x0Cu, 0x10u, 0x14u};
constexpr std::array<std::uint32_t, 3> kShadedTriangleX = {0x08u, 0x10u, 0x18u};

std::span<const std::uint32_t> cornersOf(std::uint8_t command) {
  switch (command & 0xFCu) {
  case 0x28u:
    return kFlatQuadX;
  case 0x30u:
    return kShadedTriangleX;
  default:
    return {};
  }
}

} // namespace

void drawPass(Core &core) {
  passState(core).begin();
  (void)psx::cpu::callOriginalOrPropagate(core, kHudPass);
  passState(core).end();
}

void placePacket(Core &core, std::uint32_t packet) {
  const std::span<const std::uint32_t> corners = cornersOf(core.mem_r8(packet + 7u));
  if (corners.empty()) {
    return;
  }
  const std::uint32_t returnAddress = core.r[31];
  const auto halfAt = [&](std::uint32_t at) {
    return static_cast<std::int16_t>(core.mem_r16(packet + at));
  };
  const std::optional<Anchor> anchor =
      levelAnchor(core, returnAddress, halfAt(corners.front()), halfAt(corners.front() + 2u));
  if (!anchor) {
    return;
  }
  const std::int32_t shift =
      spyro::ui_anchor::correction(core, {.name = "hud-packet", .index = returnAddress}, *anchor);
  if (shift == 0) {
    return;
  }
  for (const std::uint32_t at : corners) {
    core.mem_w16(packet + at, static_cast<std::uint16_t>(halfAt(at) + shift));
  }
}

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(
      core, kCounterDrawer, "spyro2-hud-counter", elementDrawer<kCounterDrawer, 6>);
  psx::cpu::installNativeOverride(
      core, kRatioDrawer, "spyro2-hud-ratio", elementDrawer<kRatioDrawer, 6>);
  psx::cpu::installNativeOverride(
      core, kClockDrawer, "spyro2-hud-clock", elementDrawer<kClockDrawer, 5>);
  psx::cpu::installNativeOverride(core, kBox, "spyro2-hud-box", box);
  psx::cpu::installNativeOverride(core, kSpriteEmitter, "spyro2-hud-sprite", spriteEmitter);
}

} // namespace spyro2::hud_anchor
