// title_menu_facts.h — the boot overlay's menu record (spyro-2 titlescreen_and_loading), which the
// title and the pause menu's save prompt share: mode, its menu, the menu's frame count, the
// selection; the loaded save's slot, flag and card port, the card port in use; the card file image
// and the three slot pointers into it.
#pragma once

#include <cstdint>

namespace spyro2::title_menu {

inline constexpr std::uint32_t kTick = 0x80067E00u;
inline constexpr std::uint32_t kMode = 0x80067E04u;
inline constexpr std::uint32_t kMenu = 0x80067E0Cu;
inline constexpr std::uint32_t kMenuFrames = 0x80067E10u;
inline constexpr std::uint32_t kSelection = 0x80067E14u;
inline constexpr std::uint32_t kLoaded = 0x80067E20u;
inline constexpr std::uint32_t kLoadedSlot = 0x80067E24u;
inline constexpr std::uint32_t kLoadedPort = 0x80067E28u;
inline constexpr std::uint32_t kPort = 0x80067E30u;
inline constexpr std::uint32_t kUnformatted = 0x80067E40u; // by port
inline constexpr std::uint32_t kFileImage = 0x80067E70u;
inline constexpr std::uint32_t kSlotPointers = 0x80067E78u;
inline constexpr std::uint32_t kPressed = 0x800683A4u;

inline constexpr std::uint32_t kSlots = 3;
inline constexpr std::uint32_t kSlotUsed = 0x11u; // slot byte, nonzero once saved

// Modes and the title save select's menus.
inline constexpr std::uint32_t kCardCheck = 1;
inline constexpr std::uint32_t kSaveSelect = 2;
inline constexpr std::uint32_t kNewOrLoad = 1;
inline constexpr std::uint32_t kLoadSlot = 2;
inline constexpr std::uint32_t kNewSlot = 3;
inline constexpr std::uint32_t kOverwrite = 4;
// The title takes input from this frame of a menu on, the save prompt from the later one.
inline constexpr std::uint32_t kMenuInputFrames = 4;
inline constexpr std::uint32_t kSaveInputFrames = 8;

inline constexpr std::uint32_t kPadCross = 0x0040u;
inline constexpr std::uint32_t kPadStart = 0x0800u;

} // namespace spyro2::title_menu
