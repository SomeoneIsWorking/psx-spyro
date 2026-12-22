// save_screens.h — Spyro 2's memory card screens as a PC game shows them
// (docs/plans/fewer-memory-card-screens.md). The title's card check, the pause menu's and the file
// they create pass without a word, New Game takes the first unused save by itself, and what is
// still said speaks of saves in the game's own lettering: the title's from cuts of its message
// pictures, the pause menu's and the autosave's reworded in place.
#pragma once

#include <cstdint>

class Core;

namespace spyro2::save_screens {

// Before the title update: the buttons it should see, once a screen with one answer has been given
// it. `previousMenu` is the save-select menu the last update started in.
std::uint32_t answerTitle(Core &core, std::uint32_t previousMenu);

// The image drawer's arguments in the registers: true when the image is a card message, which is
// then left out or drawn in its new words.
bool drawTitleImage(Core &core);

// "Triangle to Return" out of the card line's picture, centred at `y`.
void drawReturnLine(Core &core, std::uint32_t y);

// After an update of the pause menu's save prompt that came to "create a save file?": answers it
// and returns true, so the update is run again before anything is drawn.
bool answerSavePrompt(Core &core, std::uint32_t previousMenu);

// Whether the save prompt's step passes by itself, so its box stays empty.
bool savePromptIsSilent(Core &core);

// The save prompt's and the autosave's strings, resident in the executable.
void rewordTexts(Core &core);

} // namespace spyro2::save_screens
