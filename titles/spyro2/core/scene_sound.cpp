#include "spyro2/core/scene_sound.h"

#include "core.h"
#include "native_dispatch.h"

#include <cstdint>

namespace spyro2::scene_sound {
namespace {

// A scene plays from chunks of 120 fields, read one ahead. Each holds two seconds of sound for one
// half of a looped buffer of two (0x1010 and 0x7280, 0x6270 bytes each), which the player
// 0x800742F8 uploads (0x80073C64) as soon as the poll 0x80013690 says the chunk is read.
constexpr std::uint32_t kReadBusy = 0x80013690u;
constexpr std::uint32_t kPlayerReturn = 0x8007473Cu;
constexpr std::uint32_t kChunkField = 0x80068C4Cu;

// The voice still plays the last fields of the half when its next two seconds may come, and
// libspu's 64-byte steps carry 16 bytes of the chunk's other data over the first block of the half
// after it. The drive's reading time kept the upload behind the voice; without it those bytes are
// played, and one with the end flag stops the scene's sound. The voice is under 12 fields behind by
// the end of the longest scene; the drive took about 20.
constexpr std::uint32_t kUploadField = 20u;

void readBusy(Core *core) {
  if (core->r[31] == kPlayerReturn && core->mem_r32(kChunkField) < kUploadField) {
    core->r[2] = 1;
    return;
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, kReadBusy);
}

} // namespace

void registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kReadBusy, "spyro2-scene-read", readBusy);
}

} // namespace spyro2::scene_sound
