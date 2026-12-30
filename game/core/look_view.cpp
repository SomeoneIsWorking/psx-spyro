#include "core/look_view.h"

#include "core.h"
#include "core/boot_prefix_runtime.h"
#include "core/guest_camera.h"
#include "core/stick_camera.h"
#include "native_dispatch.h"

#include <optional>

namespace spyro {
namespace {

using namespace guest_camera;

constexpr std::uint32_t kLookMode = 7u;
// 0 and 1 bring the camera to its place, 2 looks, 3 aims and 4 holds the aim after Triangle.
constexpr std::uint32_t kLooking = 2u;
constexpr std::uint32_t kAiming = 3u;
constexpr FreeLookLimits kAimLimits{.turn = 0x300, .up = 0x200, .down = 0x200};
constexpr FreeLookLimits kAimAroundLimits{
    .turn = 0x800, .up = 0x200, .down = 0x200, .around = true};
// What a full push of the left stick adds in a tick: half its 0x7F, a quarter while aiming.
constexpr std::int32_t kLookStick = 0x3F;
constexpr std::int32_t kAimStick = 0x1F;

const LookViewFacts &factsOf(const Core &core) {
  return static_cast<const BootPrefixRuntime &>(core.runtime).lookView();
}

std::int32_t readAngle(Core &core, std::uint32_t address) {
  return static_cast<std::int32_t>(core.mem_r32(address));
}

std::optional<FreeLookStep> turnLook(Core &core, const LookViewFacts &facts, std::uint32_t camera) {
  const std::uint32_t substate = core.mem_r32(camera + kSubstate);
  if (core.mem_r32(camera + kMode) != kLookMode || substate < kLooking ||
      core.mem_r32(camera + kLocked) != 0u) {
    return std::nullopt;
  }
  const bool around =
      facts.freeTurnBit != 0u && (core.mem_r32(facts.freeTurn) & facts.freeTurnBit) != 0u;
  const bool aiming = around || substate >= kAiming;
  const FreeLookLimits &limits = around ? kAimAroundLimits : aiming ? kAimLimits : kFreeLookLimits;
  const FreeLookStep step = moveFreeLook(
      core,
      {.turn = readAngle(core, camera + kLookTurn), .lift = readAngle(core, camera + kLookLift)},
      limits,
      aiming ? kAimStick : kLookStick);
  core.mem_w32(camera + kLookTurn, static_cast<std::uint32_t>(step.to.turn));
  core.mem_w32(camera + kLookLift, static_cast<std::uint32_t>(step.to.lift));
  return step;
}

// The camera springs toward its target; the mouse has already said how far, so its part moves the
// camera's own angles too and shows in this tick.
void cameraTarget(Core *core) {
  const LookViewFacts &facts = factsOf(*core);
  const std::uint32_t camera =
      static_cast<const BootPrefixRuntime &>(core->runtime).followCamera().camera;
  if (facts.otherAims != nullptr) {
    facts.otherAims(*core);
  }
  const std::optional<FreeLookStep> step = turnLook(*core, facts, camera);
  if (!psx::cpu::callOriginalOrPropagate(*core, facts.cameraTarget) || !step) {
    return;
  }
  // A falling azimuth looks right.
  turnAngle(*core, camera + kAzimuth, -step->turned);
  turnAngle(*core, camera + kElevation, step->look.elevation);
  turnAngle(*core, camera + kBias, step->look.bias);
}

} // namespace

void registerLookView(Core &core, const LookViewFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.cameraTarget, "spyro-look-view", cameraTarget);
}

} // namespace spyro
