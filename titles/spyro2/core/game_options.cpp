#include "spyro2/core/game_options.h"

#include "core.h"
#include "guest_call.h"
#include "native_dispatch.h"

#include <array>

namespace spyro2 {
namespace {

constexpr std::uint32_t kSoundVolume = 0x80066D48u;
constexpr std::uint32_t kMusicVolume = 0x80066D4Cu;
constexpr std::uint32_t kStereo = 0x80066D50u;
constexpr std::uint32_t kVoice = 0x80067144u;
constexpr std::uint32_t kLevelMap = 0x800676A0u;
constexpr std::uint32_t kActiveCamera = 0x800698BAu;
constexpr std::uint32_t kCdVolume = 0x80068314u;    // the music's level, of 0x3FFF
constexpr std::uint32_t kApplyCamera = 0x8001FA24u; // sets the camera's axis word from the option

constexpr std::uint32_t kCdVolumeMax = 0x3FFFu;
constexpr std::uint32_t kVolumeSteps = 10;

// The pause menu's update, and its record; on submenu 0 in phase 1 it takes buttons from this
// frame on, unless it is being closed.
constexpr std::uint32_t kPauseUpdate = 0x800176A4u;
constexpr std::uint32_t kPauseFrames = 0x800698ECu;
constexpr std::uint32_t kPausePhase = 0x800698F0u;
constexpr std::uint32_t kPauseItem = 0x800698F4u;
constexpr std::uint32_t kPauseSubmenu = 0x800698F8u;
constexpr std::uint32_t kPauseClosing = 0x80069914u;
constexpr std::uint32_t kMenuPhase = 1;
constexpr std::uint32_t kInputFrames = 6;
constexpr std::uint32_t kItemOptions = 3;
constexpr std::uint32_t kItemSound = 4;
constexpr std::uint32_t kPressed = 0x800683A4u;
constexpr std::uint32_t kPadCross = 0x40u;
constexpr std::uint32_t kPadTaken = 0x5850u; // Up, Down, Start, Triangle and Cross
constexpr std::uint32_t kSoundOpen = 0x80054170u;

void applyMusic(Core &core, std::uint32_t volume) {
  core.mem_w32(kCdVolume, volume * kCdVolumeMax / kVolumeSteps);
}

void applyCamera(Core &core, std::uint32_t) {
  psx::cpu::callGuestNow(core, "options", kApplyCamera);
}

constexpr std::array kOptions{
    spyro::GuestOption{
        .name = "music volume", .address = kMusicVolume, .bytes = 4, .apply = applyMusic},
    spyro::GuestOption{.name = "effects volume", .address = kSoundVolume, .bytes = 4},
    spyro::GuestOption{.name = "stereo", .address = kStereo, .bytes = 4, .choices = {{1u, 0u}}},
    spyro::GuestOption{.name = "active camera",
                       .address = kActiveCamera,
                       .bytes = 1,
                       .choices = {{0u, 1u}},
                       .apply = applyCamera},
    spyro::GuestOption{.name = "voice", .address = kVoice, .bytes = 4, .choices = {{1u, 0u}}},
    spyro::GuestOption{.name = "map", .address = kLevelMap, .bytes = 4, .choices = {{0u, 1u}}}};

bool opensOptions(Core &core) {
  const std::uint32_t item = core.mem_r32(kPauseItem);
  return core.mem_r32(kPausePhase) == kMenuPhase && core.mem_r32(kPauseSubmenu) == 0u &&
         core.mem_r32(kPauseClosing) == 0u && core.mem_r32(kPauseFrames) + 1u >= kInputFrames &&
         (core.mem_r32(kPressed) & kPadTaken) == kPadCross &&
         (item == kItemOptions || item == kItemSound);
}

void pauseUpdate(Core *core) {
  if (!opensOptions(*core)) {
    (void)psx::cpu::callOriginalOrPropagate(*core, kPauseUpdate);
    return;
  }
  psx::cpu::callGuestNow(*core, "options", kSoundOpen);
  spyro::openOptions(*core, core->mem_r32(kPauseItem) == kItemSound ? "title:music_volume" : "");
  const std::uint32_t pressed = core->mem_r32(kPressed);
  core->mem_w32(kPressed, 0u);
  (void)psx::cpu::callOriginalOrPropagate(*core, kPauseUpdate);
  core->mem_w32(kPressed, pressed);
}

} // namespace

std::span<const spyro::GuestOption> gameOptions() {
  return kOptions;
}

void registerPauseOptions(Core &core) {
  psx::cpu::installNativeOverride(core, kPauseUpdate, "spyro2-pause-options", pauseUpdate);
}

} // namespace spyro2
