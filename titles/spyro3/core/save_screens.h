// save_screens.h — Spyro 3's memory card screens as a PC game shows them
// (docs/plans/fewer-memory-card-screens.md). The front end's card check and the file it creates
// pass without a word, New Game takes the first unused save by itself, and what is still said
// speaks of saved games. The words are each overlay's own strings reworded in memory as it lands;
// an empty first line silences a message, which the drawer ends at its first empty line.
#pragma once

#include <cstdint>

class Core;

namespace spyro3::save_screens {

// The line under a save picker, in the overlay's strings.
inline constexpr std::uint32_t kPickSaveText = 0x80074708u;

// One of the three saves is unused, which New Game takes by itself.
bool takesUnusedSave(Core &core);

// The front end's slot picker (screen 0xD, step 2) on an unused save: Cross for the buttons
// `pressed`.
std::uint32_t answerPicker(Core &core, std::uint32_t pressed);

// After a front end update that came to "create a save file?": goes on to creating it.
void answerCreate(Core &core);

void rewordFrontEnd(Core &core);
void rewordLoading(Core &core);
// The options overlay's copy of the front end's strings, if it is the one that landed.
void rewordOptions(Core &core);

} // namespace spyro3::save_screens
