#include "core/single_card.h"

#include "core.h"
#include "core/session.h"
#include "emulated_time.h"
#include "execution_control.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"

namespace spyro {
namespace {

// libmcrd's commands that ask whether a card is there, and its answer that none is.
constexpr std::uint32_t kCommandExist = 1;
constexpr std::uint32_t kCommandAccept = 2;
constexpr std::uint32_t kCardNotExist = 1;
constexpr std::uint32_t kSecondPort = 0x10;
constexpr std::uint32_t kFinished = 1;

// MemCardSync(0) waits for the running command across fields: the bound a wait has.
constexpr std::uint64_t kWaitCycles = std::uint64_t{psx::frame::kNominalPsxCpuHz} * 4u;

} // namespace

void syncSingleCard(Core &core, const CardLibrary &library) {
  const std::uint32_t command = core.r[psx::cpu::kA1];
  const std::uint32_t result = core.r[psx::cpu::kA2];
  if (!psx::cpu::completeOrPropagate(
          core,
          psx::cpu::callOriginal(
              core, library.sync, psx::cpu::ExecutionBudget::fromCycles(kWaitCycles)))) {
    return;
  }
  if (!session(core).continueMenu.singleCard || command == 0u || result == 0u ||
      psx::cpu::guestReturnValue(core) != kFinished) {
    return;
  }
  const std::uint32_t finished = core.mem_r32(command);
  if ((finished == kCommandExist || finished == kCommandAccept) &&
      core.mem_r32(library.probedPort) == kSecondPort) {
    core.mem_w32(result, kCardNotExist);
  }
}

SingleCardScope::SingleCardScope(Core &core) : core_(core) {
  session(core_).continueMenu.singleCard = true;
}

SingleCardScope::~SingleCardScope() {
  session(core_).continueMenu.singleCard = false;
}

} // namespace spyro
