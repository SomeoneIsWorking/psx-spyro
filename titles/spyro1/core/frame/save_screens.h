// save_screens.h — Spyro 1's memory card screens as a PC game shows them
// (docs/plans/fewer-memory-card-screens.md), open-spyro names. The title's card check and the file
// it creates pass without a word, New Game takes the first unused save by itself, and what is still
// said speaks of saves in the title's own lettering, set from cuts of its message pictures. The
// save prompt's texts (SaveLoadMenu_Draw) are reworded in place.
#pragma once

#include <cstdint>

class Core;

namespace spyro1::save_screens {

// Before Titlescreen_Update: the buttons it should see, once a screen with one answer has been
// given it. `previousMenu` is the SAVE_SELECT menu the last update started in.
std::uint32_t answerTitle(Core &core, std::uint32_t previousMenu);

// The card check's step puts a question on the frame's two cells.
bool asksOnCells(Core &core);

// The save picker's chosen save is unused, which New Game takes by itself.
bool takesUnusedSave(Core &core);

// One of the title's lines about the card.
bool isMessage(std::uint32_t sprite);

// Titlescreen_EmitSpriteQuad's arguments in the registers, for a sprite other than the frame: true
// when it is a card message, which is then left out or drawn in its new words.
bool drawTitleMessage(Core &core);

// The save prompt's strings.
void rewordSavePrompt(Core &core);

} // namespace spyro1::save_screens
