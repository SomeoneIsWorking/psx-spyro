#include "spyro3/core/game_options.h"

#include "core.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "spyro3/core/save_screens.h"

#include <array>

namespace spyro3 {
namespace {

constexpr std::uint32_t kSoundVolume = 0x8006C3F8u;
constexpr std::uint32_t kMusicVolume = 0x8006C3FCu;
constexpr std::uint32_t kStereo = 0x8006C400u;
constexpr std::uint32_t kVoice = 0x8006C7B0u;
constexpr std::uint32_t kActiveCamera = 0x8006FB92u;
constexpr std::uint32_t kCdVolume = 0x8006E4ACu;    // the music's level, of 0x5FFF
constexpr std::uint32_t kApplyCamera = 0x800142ACu; // sets the camera's axis word from the option

constexpr std::uint32_t kCdVolumeMax = 0x5FFFu;
constexpr std::uint32_t kVolumeSteps = 10;

// The pause menu: its page chosen as it opens, its input, its box of rows; the state, the page and
// the row, and the table of pages, each a title and its items by number, ended by 0xFF.
constexpr std::uint32_t kChoosePage = 0x800565A0u;
constexpr std::uint32_t kPauseInput = 0x80057340u;
constexpr std::uint32_t kDrawPage = 0x80020530u; // (the page's items)
constexpr std::uint32_t kStateFrames = 0x8006FBC4u;
constexpr std::uint32_t kState = 0x8006FBC8u;
constexpr std::uint32_t kRow = 0x8006FBCCu;
constexpr std::uint32_t kPage = 0x8006FBD0u;
constexpr std::uint32_t kStepFrames = 0x8006FBD4u;
constexpr std::uint32_t kPages = 0x80067570u;
constexpr std::uint32_t kPageBytes = 12;
constexpr std::uint32_t kPageEnd = 0xFFu;
// Pages 1-6: Continue, Atlas, Options, Help and one way out.
constexpr std::uint32_t kFirstPausedPage = 1;
constexpr std::uint32_t kLastPausedPage = 6;
constexpr std::uint32_t kItemSave =
    3; // no retail page has it, but its name is in the table of names
constexpr std::uint32_t kItemOptions = 4;
constexpr std::uint32_t kSaveRow = 3;
// The warp list's page, whose box grows with its rows.
constexpr std::uint32_t kGrowingPage = 13;

// The two ways the pause ends by itself; the input leaves the rows alone then.
constexpr std::uint32_t kClosing = 0x8007014Eu;
constexpr std::uint32_t kGameOver = 0x8006FB94u;
constexpr std::uint32_t kPressed = 0x8006E53Cu;
constexpr std::uint32_t kPadCross = 0x40u;
constexpr std::uint32_t kPadTaken = 0x850u; // Start, Triangle and Cross
constexpr std::uint32_t kSoundSelect = 0x8002A6E4u;

// A save fairy's pause: the options overlay loads and opens on its save page, and goes back to the
// game after it.
constexpr std::uint32_t kPauseKind = 0x80070148u;
constexpr std::uint32_t kPauseToSave = 2;
constexpr std::uint32_t kSavePage = 7;
constexpr std::uint32_t kLoadOptions = 0x15;
// Puts the options overlay it read in the place of the level's.
constexpr std::uint32_t kEnterOptions = 0x80056CF0u;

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
    spyro::GuestOption{.name = "voice", .address = kVoice, .bytes = 4, .choices = {{1u, 0u}}}};

bool onPausedPage(Core &core) {
  const std::uint32_t page = core.mem_r32(kPage);
  return page >= kFirstPausedPage && page <= kLastPausedPage;
}

// Save Game between Atlas and Options.
void choosePage(Core *core) {
  if (!psx::cpu::callOriginalOrPropagate(*core, kChoosePage)) {
    return;
  }
  const std::uint32_t items = kPages + core->mem_r32(kPage) * kPageBytes;
  if (!onPausedPage(*core) || core->mem_r8(items + kSaveRow) == kItemSave) {
    return;
  }
  std::uint32_t moved = kItemSave;
  for (std::uint32_t row = kSaveRow; row < kPageBytes; ++row) {
    const std::uint32_t item = core->mem_r8(items + row);
    core->mem_w8(items + row, static_cast<std::uint8_t>(moved));
    if (moved == kPageEnd) {
      return;
    }
    moved = item;
  }
}

void pauseInput(Core *core) {
  const bool chosen = onPausedPage(*core) && (core->mem_r32(kPressed) & kPadTaken) == kPadCross &&
                      core->mem_r8(kClosing) == 0u && core->mem_r8(kGameOver) == 0u;
  const std::uint32_t item =
      chosen ? core->mem_r8(kPages + core->mem_r32(kPage) * kPageBytes + core->mem_r32(kRow)) : 0u;
  if (item == kItemOptions) {
    psx::cpu::callGuestNow(*core, "options", kSoundSelect);
    spyro::openOptions(*core);
    return;
  }
  if (item == kItemSave) {
    psx::cpu::callGuestNow(*core, "options", kSoundSelect);
    core->mem_w32(kPauseKind, kPauseToSave);
    core->mem_w32(kRow, 1u);
    core->mem_w32(kPage, kSavePage);
    core->mem_w32(kState, kLoadOptions);
    core->mem_w32(kStateFrames, 0u);
    core->mem_w32(kStepFrames, 0u);
    return;
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, kPauseInput);
}

void enterOptions(Core *core) {
  if (psx::cpu::callOriginalOrPropagate(*core, kEnterOptions)) {
    save_screens::rewordOptions(*core);
  }
}

void drawPage(Core *core) {
  const std::uint32_t page = core->mem_r32(kPage);
  const bool grows = onPausedPage(*core);
  if (grows) {
    core->mem_w32(kPage, kGrowingPage);
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, kDrawPage);
  if (grows) {
    core->mem_w32(kPage, page);
  }
}

} // namespace

std::span<const spyro::GuestOption> gameOptions() {
  return kOptions;
}

void registerPauseOptions(Core &core) {
  psx::cpu::installNativeOverride(core, kChoosePage, "spyro3-pause-page", choosePage);
  psx::cpu::installNativeOverride(core, kPauseInput, "spyro3-pause-input", pauseInput);
  psx::cpu::installNativeOverride(core, kDrawPage, "spyro3-pause-rows", drawPage);
  psx::cpu::installNativeOverride(core, kEnterOptions, "spyro3-options-texts", enterOptions);
}

} // namespace spyro3
