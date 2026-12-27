#include "core/boot_prefix_runtime.h"

#include "core.h"
#include "core/session.h"
#include "game.h"
#include "guest_code_module.h"
#include "host_input.h"

#include <cstdint>
#include <optional>

namespace spyro {
namespace {

// Both games number these states of their game state word alike.
constexpr std::uint32_t kPlaying = 0;
constexpr std::uint32_t kPauseMenu = 4;

} // namespace

BootPrefixRuntime::BootPrefixRuntime(const psx::game::Crt0Image &crt0, const BootPrefixFacts &facts)
    : crt0_(crt0), facts_(facts) {}

void BootPrefixRuntime::startProgram(Core &core) {
  psx::game::Crt0Boot{crt0_}.run(core);
  core.game->frameDriverAs<BootPrefixFrameDriver>().initialize();
}

std::unique_ptr<psx::game::FrameDriver> BootPrefixRuntime::createFrameDriver(Game &game) {
  return std::make_unique<BootPrefixFrameDriver>(
      game, facts_, drawSection(), drawMotion(), light());
}

void BootPrefixRuntime::stockCdReadLanded(Core &core, const psx::cd::StockReadLanding &landing) {
  if (const std::optional<psx::code_module::Digest> content =
          psx::code_module::publishStockReadLanding(core, landing)) {
    codeLanded(core, *content);
  }
}

bool BootPrefixRuntime::sealedFrameIsCut(Core &core) const {
  // A session's first record, sealed before its driver exists, is a cut.
  return core.game->frameDriver == nullptr ||
         core.game->frameDriverAs<BootPrefixFrameDriver>().cut().isCut();
}

psx::present::ReplayFrame *BootPrefixRuntime::replayFrame(Core &core) {
  return core.game->frameDriver == nullptr
             ? nullptr
             : &core.game->frameDriverAs<BootPrefixFrameDriver>().replay();
}

void BootPrefixRuntime::reportRun(Core &core) const {
  if (core.game->frameDriver != nullptr) {
    core.game->frameDriverAs<BootPrefixFrameDriver>().reportDeclined();
  }
}

psx::input::EscapeStep BootPrefixRuntime::escapeStep(Core &core) const {
  using psx::input::EscapeStep;
  switch (core.mem_r32(facts_.countedScreens.gameState)) {
  case kPlaying:
    return EscapeStep::pause(psx::input::kButtonStart);
  case kPauseMenu:
    return EscapeStep::back(psx::input::kButtonTriangle);
  default:
    return {};
  }
}

bool BootPrefixRuntime::skippable(Core &core) const {
  const auto &scene = facts_.cut.scriptedCamera;
  return !core.game->frameDriverAs<BootPrefixFrameDriver>().pastBootPrefix() ||
         (scene && core.mem_r32(facts_.countedScreens.gameState) == scene->gameState);
}

psx::state::NativeStatePort *BootPrefixRuntime::nativeState(Core &core) const {
  return &core.game->frameDriverAs<BootPrefixFrameDriver>();
}

} // namespace spyro
