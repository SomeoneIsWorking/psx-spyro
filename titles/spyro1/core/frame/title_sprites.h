// title_sprites.h — the title overlay's picture table (g_aTitlescreenSprites, TITLE_SPR_*) and its
// draw of one, Titlescreen_EmitSpriteQuad, whole or as a cut. For natives that own that function:
// each draw calls the original and returns to the caller the registers name.
#pragma once

#include <cstdint>

class Core;

namespace spyro1::title_sprites {

inline constexpr std::uint32_t kBorder = 1; // the left half; -1 draws it mirrored
inline constexpr std::uint32_t kMirroredBorder = 0u - kBorder;
inline constexpr std::uint32_t kPressStart = 11;
inline constexpr std::uint32_t kStartNewGame = 52;
inline constexpr std::uint32_t kContinue = 57;
inline constexpr std::uint32_t kLoadGame = 58;
inline constexpr std::uint32_t kNewGame = 59;
inline constexpr std::uint32_t kOverwritePicture = 62;

inline constexpr std::uint32_t kNormal = 0;
inline constexpr std::uint32_t kHighlight = 1;
inline constexpr std::uint32_t kDimmed = 3;

struct Place {
  std::int32_t x;
  std::int32_t y;
  std::uint32_t colour;
};

// The part of a picture a cut shows.
struct Part {
  std::uint8_t u;
  std::uint8_t v;
  std::uint8_t width;
  std::uint8_t height;
};

// The rows a cut of a text line shows.
inline constexpr std::uint8_t kTextRows = 15;

// False when the original left for host work instead of returning.
bool draw(Core &core, std::uint32_t sprite, const Place &place);
bool drawPart(Core &core, std::uint32_t sprite, const Part &part, const Place &place);

} // namespace spyro1::title_sprites
