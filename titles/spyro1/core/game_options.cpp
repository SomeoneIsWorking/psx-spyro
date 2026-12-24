#include "spyro1/core/game_options.h"

#include "core.h"
#include "guest_call.h"

#include <array>

namespace spyro1 {
namespace {

// open-spyro names.
constexpr std::uint32_t kMusicVolume = 0x80075748u;  // g_nMusicVolume
constexpr std::uint32_t kSfxVolume = 0x80075754u;    // g_nSfxVolume
constexpr std::uint32_t kMonoMix = 0x80076240u;      // g_nSoundMonoMixFlag
constexpr std::uint32_t kCameraMode = 0x80075914u;   // g_dwActiveCameraOptions
constexpr std::uint32_t kSfxMix = 0x80076228u;       // g_nSfxMixVolume_blk
constexpr std::uint32_t kSoundMaster = 0x8007622Cu;  // g_nSoundMasterVolume
constexpr std::uint32_t kCdVolume = 0x80076224u;     // g_nCdAudioVolume_blk
constexpr std::uint32_t kCommonAttr = 0x80075F08u;   // g_abSpuCommonAttr: its mask, then at 0x10
constexpr std::uint32_t kCdVolumeLeft = 0x80075F18u; // and 0x12 the CD's two volumes
constexpr std::uint32_t kCdVolumeRight = 0x80075F1Au;
constexpr std::uint32_t kCdMixBytes = 0x800776D0u; // left to left, left to right, right to right,
                                                   // right to left
constexpr std::uint32_t kSetSpuCommonAttr = 0x8005CC58u;
constexpr std::uint32_t kCdMix = 0x80063FF0u;

constexpr std::uint32_t kSpuVolumeMax = 0x3FFFu;
constexpr std::uint32_t kVolumeSteps = 10;
constexpr std::uint32_t kCdVolumeMask = 0xC0u;
constexpr std::uint32_t kMusicVolumeShift = 11;
constexpr std::uint32_t kSoundMasterShift = 12;
constexpr std::uint32_t kCdMixOwnSide = 0x007F007Fu;
constexpr std::uint32_t kCdMixHalf = 0x3F3F3F3Fu;

// CAM_OPT_PASSIVE and CAM_OPT_ACTIVE.
constexpr std::uint32_t kCameraPassive = 0x52u;
constexpr std::uint32_t kCameraActive = 2u;

void applyMusic(Core &core, std::uint32_t volume) {
  const std::uint32_t level = volume << kMusicVolumeShift;
  core.mem_w32(kCommonAttr, kCdVolumeMask);
  core.mem_w32(kCdVolume, level);
  core.mem_w16(kCdVolumeLeft, static_cast<std::uint16_t>(level));
  core.mem_w16(kCdVolumeRight, static_cast<std::uint16_t>(level));
  psx::cpu::callGuestNow(core, "options", kSetSpuCommonAttr, kCommonAttr);
}

void applyEffects(Core &core, std::uint32_t volume) {
  const std::uint32_t mix = volume * kSpuVolumeMax / kVolumeSteps;
  core.mem_w32(kSfxMix, mix);
  core.mem_w32(kSoundMaster, (mix << kSoundMasterShift) / kSpuVolumeMax);
}

void applySpeakers(Core &core, std::uint32_t mono) {
  core.mem_w32(kCdMixBytes, mono != 0u ? kCdMixHalf : kCdMixOwnSide);
  psx::cpu::callGuestNow(core, "options", kCdMix, kCdMixBytes);
}

constexpr std::array kOptions{
    spyro::GuestOption{
        .name = "music volume", .address = kMusicVolume, .bytes = 4, .apply = applyMusic},
    spyro::GuestOption{
        .name = "effects volume", .address = kSfxVolume, .bytes = 4, .apply = applyEffects},
    spyro::GuestOption{.name = "mono",
                       .address = kMonoMix,
                       .bytes = 4,
                       .choices = {{0u, 1u}},
                       .apply = applySpeakers},
    spyro::GuestOption{.name = "camera",
                       .address = kCameraMode,
                       .bytes = 4,
                       .choices = {{kCameraPassive, kCameraActive}}}};

} // namespace

std::span<const spyro::GuestOption> gameOptions() {
  return kOptions;
}

} // namespace spyro1
