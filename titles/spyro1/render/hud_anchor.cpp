#include "spyro1/render/hud_anchor.h"

#include "core.h"
#include "native_dispatch.h"
#include "replay_frame.h"
#include "spyro1/render/terrain_facts.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace spyro1::hud_anchor {
namespace {

// A POLY_FT4's four x halfwords.
constexpr std::array<std::uint32_t, 4> kQuadX = {0x08, 0x10, 0x18, 0x20};

// The flight HUD's records: Actor type, screen-space bin bias, behaviour state and state block.
constexpr std::uint32_t kType = 0x36u;      // halfword
constexpr std::uint32_t kBinBias = 0x47u;   // byte
constexpr std::uint32_t kMode = 0x48u;      // byte
constexpr std::uint8_t kScreenBias = 0x20u; // text and result screens are at 0x7F
constexpr std::uint32_t kFirstDigit = 0x104u;
constexpr std::uint32_t kPeriod = 327u;
// Ring, target, chest, banker, bobber, cycler, rider and flame.
constexpr std::array<std::uint32_t, 8> kTargetIcons = {
    387u, 388u, 389u, 393u, 394u, 396u, 490u, 491u};

// The icon's flight, open-spyro TallyState: the radius and phase halfwords of the block the
// record's first word points at. To the ring the phase falls from 0x800 to 0 by 0x40 a tick; the
// spiral at the ring ends with a negative radius, a flight to a slot never does.
constexpr std::uint32_t kRadius = 0x0Cu;
constexpr std::uint32_t kPhase = 0x10u;
constexpr float kFlightPhase = 0x800;
constexpr float kPhaseTick = 0x40;
enum class IconMode : std::uint8_t { Parked = 4, ToRing = 6, Spiral = 7 };

std::int16_t halfword(Core &core, std::uint32_t at) {
  return static_cast<std::int16_t>(core.mem_r16(at));
}

// How much of the left edge's shift an icon still has: all of it but on its way to the ring, none
// there. An in-between lies between the last tick's phase and this one's.
float leftShare(Core &core, std::uint32_t record) {
  const std::uint32_t flight = core.mem_r32(record);
  switch (static_cast<IconMode>(core.mem_r8(record + kMode))) {
  case IconMode::ToRing: {
    const std::optional<float> t = core.runtime.replayFrame(core)->replaying();
    const float phase = static_cast<float>(halfword(core, flight + kPhase)) +
                        (1.0f - t.value_or(1.0f)) * kPhaseTick;
    return std::clamp(phase / kFlightPhase, 0.0f, 1.0f);
  }
  case IconMode::Spiral:
    return 0.0f;
  case IconMode::Parked:
    return halfword(core, flight + kRadius) < 0 ? 0.0f : 1.0f;
  default:
    return 1.0f;
  }
}

void texturedQuad(Core *core) {
  const std::uint32_t packet = core->mem_r32(terrain::kRenderGlobals.primitiveCursor);
  const std::uint32_t returnAddress = core->r[31];
  if (!psx::cpu::callOriginalOrPropagate(*core, kTexturedQuad)) {
    return;
  }
  const std::optional<spyro::ui_anchor::Anchor> anchor = quadAnchor(returnAddress);
  if (!anchor) {
    return;
  }
  const std::int32_t shift = spyro::ui_anchor::correction(
      *core, {.name = "spyro1-hud-quad", .index = returnAddress}, *anchor);
  if (shift == 0) {
    return;
  }
  for (const std::uint32_t at : kQuadX) {
    const auto x = static_cast<std::int16_t>(core->mem_r16(packet + at));
    core->mem_w16(packet + at, static_cast<std::uint16_t>(x + shift));
  }
}

} // namespace

std::optional<std::int32_t> flightShift(Core &core, std::uint32_t record) {
  if (core.mem_r8(record + kBinBias) != kScreenBias) {
    return std::nullopt;
  }
  const std::uint32_t type = core.mem_r16(record + kType);
  const bool targetIcon = std::ranges::find(kTargetIcons, type) != kTargetIcons.end();
  if (iconIndex(record)) {
    return targetIcon ? std::optional(0) : std::nullopt;
  }
  if (type - kFirstDigit < 10u || type == kPeriod) {
    return spyro::ui_anchor::correction(core,
                                        {.name = "spyro1-flight-clock", .index = record},
                                        spyro::ui_anchor::Anchor::RightEdge);
  }
  if (!targetIcon) {
    return std::nullopt;
  }
  const std::int32_t left = spyro::ui_anchor::correction(
      core, {.name = "spyro1-flight-icon", .index = record}, spyro::ui_anchor::Anchor::LeftEdge);
  return static_cast<std::int32_t>(std::lround(static_cast<float>(left) * leftShare(core, record)));
}

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kTexturedQuad, "spyro1-hud-quad", texturedQuad);
}

} // namespace spyro1::hud_anchor
