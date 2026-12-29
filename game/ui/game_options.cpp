#include "ui/game_options.h"

#include "core.h"
#include "game.h"

#include <lucent/log.h>

namespace spyro {
namespace {

// Retail's defaults: InitNewGameState and BeginStoryIntro in Spyro 1, the executables' data in 2
// and 3.
constexpr long kVolumeMax = 10;
psx::config::Var<long> cvMusicVolume("spyro_music_volume", kVolumeMax, psx::config::kSaved);
psx::config::Var<long> cvEffectsVolume("spyro_effects_volume", kVolumeMax, psx::config::kSaved);
psx::config::Var<long> cvMono("spyro_mono", 0, psx::config::kSaved);
psx::config::Var<long> cvActiveCamera("spyro_active_camera", 0, psx::config::kSaved);
psx::config::Var<long> cvVoicesOff("spyro_voices_off", 0, psx::config::kSaved);
psx::config::Var<long> cvLevelMap("spyro_level_map", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{
    cvMusicVolume, cvEffectsVolume, cvMono, cvActiveCamera, cvVoicesOff, cvLevelMap};

const std::array<const char *, 2> kSpeakers{"Stereo", "Mono"};
const std::array<const char *, 2> kCameras{"Passive", "Active"};
const std::array<const char *, 2> kOnOff{"On", "Off"};
const std::array<const char *, 2> kOffOn{"Off", "On"};

constexpr psx::config::SteppedRange kVolumeRange{.min = 0, .max = kVolumeMax, .step = 1};
constexpr psx::config::SteppedRange kChoiceRange{.min = 0, .max = 1, .step = 1};

std::uint32_t read(Core &core, const GuestOption &option) {
  return option.bytes == 1u ? core.mem_r8(option.address) : core.mem_r32(option.address);
}

void write(Core &core, const GuestOption &option, std::uint32_t value) {
  if (option.bytes == 1u) {
    core.mem_w8(option.address, static_cast<std::uint8_t>(value));
  } else {
    core.mem_w32(option.address, value);
  }
}

} // namespace

psx::game::TitleIntSetting gameOptionSetting(GameOption option) {
  switch (option) {
  case GameOption::MusicVolume:
    return {.id = "music_volume",
            .label = "Music",
            .unit = "",
            .var = &cvMusicVolume,
            .range = kVolumeRange,
            .preset = psx::game::presetLeftAlone()};
  case GameOption::EffectsVolume:
    return {.id = "effects_volume",
            .label = "Sound effects",
            .unit = "",
            .var = &cvEffectsVolume,
            .range = kVolumeRange,
            .preset = psx::game::presetLeftAlone()};
  case GameOption::Speakers:
    return {.id = "speakers",
            .label = "Speakers",
            .unit = "",
            .var = &cvMono,
            .range = kChoiceRange,
            .labels = kSpeakers,
            .preset = psx::game::presetLeftAlone()};
  case GameOption::FollowCamera:
    return {.id = "follow_camera",
            .label = "Camera",
            .unit = "",
            .var = &cvActiveCamera,
            .range = kChoiceRange,
            .labels = kCameras,
            .preset = psx::game::presetLeftAlone()};
  case GameOption::Voices:
    return {.id = "voices",
            .label = "Voices",
            .unit = "",
            .var = &cvVoicesOff,
            .range = kChoiceRange,
            .labels = kOnOff,
            .preset = psx::game::presetLeftAlone()};
  case GameOption::LevelMap:
    break;
  }
  return {.id = "level_map",
          .label = "Map",
          .unit = "",
          .var = &cvLevelMap,
          .range = kChoiceRange,
          .labels = kOffOn,
          .preset = psx::game::presetLeftAlone()};
}

void syncGameOptions(Core &core, std::span<const GuestOption> options) {
  for (std::size_t i = 0; i < options.size(); ++i) {
    const GuestOption &option = options[i];
    const psx::game::TitleIntSetting setting = gameOptionSetting(static_cast<GameOption>(i));
    const auto chosen = static_cast<std::uint32_t>(setting.range.clamp(setting.var->get()));
    const std::uint32_t wanted = option.choices ? option.choices->at(chosen) : chosen;
    const std::uint32_t held = read(core, option);
    if (held == wanted) {
      continue;
    }
    write(core, option, wanted);
    if (option.apply != nullptr) {
      option.apply(core, wanted);
    }
    lucent::info("game-options", "{}: {} -> {}", option.name, held, wanted);
  }
}

void openOptions(Core &core, std::string_view row) {
  if (row.empty()) {
    core.game->rml_overlay.setVisible(true);
  } else {
    (void)core.game->rml_overlay.revealMenuRow(row);
  }
  lucent::info("game-options", "opened from the game");
}

} // namespace spyro
