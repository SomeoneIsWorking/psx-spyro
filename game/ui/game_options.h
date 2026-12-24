// game_options.h — the game's own options as rows of the port's menu (plan 0282). The settings file
// owns them and the guest's option words follow, whatever a new game or a loaded save put there.
#pragma once

#include "title_settings.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

class Core;

namespace spyro {

// In row order. Each title has the first of these its options screens had.
enum class GameOption : std::uint8_t {
  MusicVolume,
  EffectsVolume,
  Speakers,
  FollowCamera,
  Voices,
  LevelMap
};
inline constexpr std::size_t kGameOptions = 6;

// The word a title keeps an option in; a title lists them in GameOption's order.
struct GuestOption {
  const char *name;
  std::uint32_t address;
  std::uint8_t bytes; // 1 or 4
  // What the word holds for the setting's two choices; empty for a volume, which is held as it is.
  std::optional<std::array<std::uint32_t, 2>> choices{};
  // What the title's options screen did after writing the word.
  void (*apply)(Core &core, std::uint32_t value) = nullptr;
};

[[nodiscard]] psx::game::TitleIntSetting gameOptionSetting(GameOption option);

// Before a logic frame: writes and applies the options that differ from the settings.
void syncGameOptions(Core &core, std::span<const GuestOption> options);

// The port's menu over the game's screen, which waits; on the page of setting `row` where given.
void openOptions(Core &core, std::string_view row = {});

} // namespace spyro
