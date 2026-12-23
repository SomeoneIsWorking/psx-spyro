// front_end_facts.h — the boot overlay's front end (FUN_8007566C): the screen, the screen the last
// update ended on, the screen's step, the option chosen; and the card file image it reads: three
// 0x900-byte slots after the 0x280-byte head, a slot's byte 8 zero while it is empty
// (FUN_8007928C).
#pragma once

#include "spyro3/core/boot_facts.h"

#include <cstdint>

namespace spyro3::front_end {

inline constexpr std::uint32_t kScreen = kTitleState;
inline constexpr std::uint32_t kScreenSeen = 0x8007F12Du;
inline constexpr std::uint32_t kStep = kTitleStep;
inline constexpr std::uint32_t kChoice = 0x8007F130u;

inline constexpr std::uint32_t kSlots = 3;
inline constexpr std::uint32_t kSlotImage = 0x8007F3D4u;
inline constexpr std::uint32_t kSlotBytes = 0x900u;
inline constexpr std::uint32_t kSlotUsed = 8u;

// Screens, and steps that take input.
inline constexpr std::uint8_t kNewOrLoad = 0xC;
inline constexpr std::uint8_t kNewSlot = 0xD; // the choice is the slot
inline constexpr std::uint8_t kNewSlotInput = 2;
inline constexpr std::uint8_t kLoadPicker = 0x11;
// The menu's choice.
inline constexpr std::uint8_t kChoiceLoadGame = 0;
inline constexpr std::uint8_t kChoiceNewGame = 1;
// The front end's frames on this step, for the blink.
inline constexpr std::uint32_t kStepFrames = 0x8007F134u;

inline constexpr std::uint32_t kPadCross = 0x0040u;

} // namespace spyro3::front_end
