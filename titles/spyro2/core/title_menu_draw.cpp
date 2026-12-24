#include "spyro2/core/title_menu_draw.h"

#include "core.h"
#include "core/continue_row.h"
#include "r3000.h"
#include "spyro2/core/save_screens.h"
#include "spyro2/core/title_menu_facts.h"
#include "spyro2/render/title_strings.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

namespace spyro2::title_menu_draw {
namespace {

using namespace title_menu;
using title_strings::Part;
using title_strings::Place;

constexpr std::uint32_t kPanelLeft = 1;
constexpr std::uint32_t kPanelRight = 2;
constexpr std::uint32_t kPickNewSave = 0x3E;
constexpr std::uint32_t kPickLoadSave = 0x3F;
constexpr std::uint32_t kContinue = 0x47;
constexpr std::uint32_t kNewGame = 0x48;
constexpr std::uint32_t kLoadGame = 0x49;
constexpr std::uint32_t kOverwriteWord = 0x4A;
constexpr std::uint32_t kFirstWords = 0x20;

constexpr std::uint32_t kPlain = 0;
constexpr std::uint32_t kLit = 1;
constexpr std::uint32_t kDimmed = 2;

// The panel's halves, 160 x 104 each: a bar with a post in its middle parts it into a panel and two
// cells. A frame without them is set from the rows above the bar, the columns at the sides and the
// foot, whose rail hides the post's end. x is in the half.
struct Piece {
  std::uint8_t x;
  Part part;
};
constexpr std::uint8_t kBarY = 75;
constexpr std::uint8_t kPostY = 81;
constexpr std::uint8_t kFootY = 95;
constexpr Piece whole(std::uint8_t y, std::uint8_t end) {
  return {.x = 0,
          .part = {.u = 0, .v = y, .width = 160, .height = static_cast<std::uint8_t>(end - y)}};
}
// The column, which widens over its foot.
constexpr Piece column(bool right, std::uint8_t y, std::uint8_t end, std::uint8_t width) {
  const auto x = static_cast<std::uint8_t>(right ? 160 - width : 0);
  return {.x = x,
          .part = {.u = x, .v = y, .width = width, .height = static_cast<std::uint8_t>(end - y)}};
}
constexpr std::uint8_t kColumn = 28;
constexpr std::uint8_t kColumnFoot = 33;
constexpr std::uint8_t kColumnFootY = 85;
constexpr std::uint8_t kFootRows = 9;

constexpr std::array<Piece, 6> open(bool right) {
  return {whole(0, kBarY),
          column(right, kBarY, kColumnFootY, kColumn),
          column(right, kColumnFootY, kFootY, kColumnFoot),
          right ? Piece{.x = 4, .part = {.u = 4, .v = kFootY, .width = 156, .height = kFootRows}}
                : Piece{.x = 0, .part = {.u = 0, .v = kFootY, .width = 155, .height = kFootRows}},
          right ? Piece{.x = 0, .part = {.u = 50, .v = kFootY, .width = 4, .height = kFootRows}}
                : Piece{.x = 155, .part = {.u = 100, .v = kFootY, .width = 5, .height = kFootRows}},
          Piece{}};
}
constexpr std::array<Piece, 6> strip(bool right) {
  std::array<Piece, 6> pieces = open(right);
  pieces[1] = column(right, kPostY, kColumnFootY, kColumn);
  pieces[5] = whole(kBarY, kPostY);
  return pieces;
}
constexpr std::array kOpen{open(false), open(true)};
constexpr std::array kStrip{strip(false), strip(true)};

// The list: each option's letters start at the same column.
constexpr std::int32_t kListX = 146;
constexpr std::int32_t kListY = 28;
constexpr std::int32_t kListStep = 18;
constexpr std::int32_t kAloneX = 215; // New Game and Options alone, in the middle of the frame
constexpr std::int32_t kAloneY = 42;
constexpr std::int32_t kAloneStep = 24;
struct Cut {
  std::int32_t x;
  std::int32_t y;
  std::uint32_t image;
  Part part;
};
constexpr Cut letters(std::int32_t x, std::uint32_t image, std::uint8_t start, std::uint8_t width) {
  return {.x = x,
          .y = 0,
          .image = image,
          .part = {.u = start, .v = 0, .width = width, .height = title_strings::kLineHeight}};
}
constexpr Cut drawn(std::int32_t x, const title_strings::DrawnLetter &letter) {
  constexpr std::int32_t kSmallLetterY = 4;
  return {.x = x,
          .y = kSmallLetterY,
          .image = title_strings::kDrawnImage,
          .part = {.u = letter.start, .v = 0, .width = letter.width, .height = letter.height}};
}
// Each line from its first letter; Options is set from Overwrite's O and Continue's letters.
constexpr std::array kContinueLine{letters(0, kContinue, 31, 97)};
constexpr std::array kNewGameLine{letters(0, kNewGame, 24, 104)};
constexpr std::array kLoadGameLine{letters(0, kLoadGame, 22, 106)};
constexpr std::array kOptionsLine{letters(0, kOverwriteWord, 27, 11),
                                  drawn(13, title_strings::kLetterP),
                                  letters(22, kContinue, 59, 6),
                                  letters(31, kContinue, 68, 2),
                                  letters(35, kContinue, 41, 6),
                                  letters(44, kContinue, 72, 6),
                                  drawn(52, title_strings::kLetterS)};
struct Option {
  spyro::MenuChoice choice;
  std::span<const Cut> line;
};
constexpr std::array kOptions{Option{.choice = spyro::MenuChoice::Continue, .line = kContinueLine},
                              Option{.choice = spyro::MenuChoice::NewGame, .line = kNewGameLine},
                              Option{.choice = spyro::MenuChoice::LoadGame, .line = kLoadGameLine},
                              Option{.choice = spyro::MenuChoice::Options, .line = kOptionsLine}};

// Where retail draws save i's picture and percentage, and where the list has the one it shows.
constexpr std::int32_t kSaveX = 0x85;
constexpr std::int32_t kSaveStep = 0x53;
constexpr std::int32_t kNewestX = 282;
constexpr std::int32_t kNewestDown = 13;

constexpr std::int32_t kStripTextY = 0x55;
constexpr std::uint32_t kBlinkMask = 0xFu;
constexpr std::uint32_t kBlinkLit = 0xBu;

bool onMenu(Core &core, std::uint32_t menu) {
  return core.mem_r32(kMode) == kSaveSelect && core.mem_r32(kMenu) == menu;
}

// The pieces of a panel half for this screen; none leaves the half as it is, for a question on the
// two cells.
std::span<const Piece> piecesOf(Core &core, bool right) {
  if (save_screens::asksOnCells(core) || onMenu(core, kOverwrite)) {
    return {};
  }
  const bool picking =
      onMenu(core, kLoadSlot) || (onMenu(core, kNewSlot) && !save_screens::takesUnusedSave(core));
  return (picking ? kStrip : kOpen)[right ? 1 : 0];
}

bool drawPanel(Core &core, std::uint32_t image, std::int32_t x, std::int32_t y) {
  const std::span<const Piece> pieces = piecesOf(core, image == kPanelRight);
  if (pieces.empty()) {
    return title_strings::draw(core, image, {.x = x, .y = y, .colour = kPlain});
  }
  for (const Piece &piece : pieces) {
    if (piece.part.width != 0u &&
        !title_strings::drawPart(
            core, image, piece.part, {.x = x + piece.x, .y = y + piece.part.v, .colour = kPlain})) {
      return false;
    }
  }
  return true;
}

void drawList(Core &core, const spyro::ContinueRow &row) {
  const spyro::MenuChoice chosen = spyro::menuChoice(row, core.mem_r32(kSelection) == 0u);
  const bool lit = (core.mem_r32(kMenuFrames) & kBlinkMask) < kBlinkLit;
  Place place{.x = row.slot ? kListX : kAloneX, .y = row.slot ? kListY : kAloneY, .colour = kPlain};
  for (const Option &option : kOptions) {
    if (!spyro::offers(row, option.choice)) {
      continue;
    }
    place.colour = lit && option.choice == chosen ? kLit : kPlain;
    const bool returned = std::ranges::all_of(option.line, [&](const Cut &cut) {
      return title_strings::drawPart(
          core,
          cut.image,
          cut.part,
          {.x = place.x + cut.x, .y = place.y + cut.y, .colour = place.colour});
    });
    if (!returned) {
      return;
    }
    place.y += row.slot ? kListStep : kAloneStep;
  }
}

// One of retail's images for its three saves: only those of the save Continue loads are kept, lit
// while Continue is chosen.
void drawNewestSave(Core &core, const spyro::ContinueRow &row, std::uint32_t image) {
  if (!row.slot) {
    return;
  }
  const auto x = static_cast<std::int32_t>(core.r[psx::cpu::kA0]) - kSaveX -
                 static_cast<std::int32_t>(*row.slot) * kSaveStep;
  if (x < 0 || x >= kSaveStep) {
    return;
  }
  (void)title_strings::draw(core,
                            image,
                            {.x = kNewestX + x,
                             .y = static_cast<std::int32_t>(core.r[psx::cpu::kA1]) + kNewestDown,
                             .colour = row.selected ? kPlain : kDimmed});
}

} // namespace

bool drawImage(Core &core, const spyro::ContinueRow &row) {
  const std::uint32_t image = core.r[psx::cpu::kA2];
  const bool list = onMenu(core, kNewOrLoad);
  if (image == kPanelLeft || image == kPanelRight) {
    if (drawPanel(core,
                  image,
                  static_cast<std::int32_t>(core.r[psx::cpu::kA0]),
                  static_cast<std::int32_t>(core.r[psx::cpu::kA1])) &&
        list && image == kPanelRight) {
      drawList(core, row);
    }
    return true;
  }
  if (list) {
    if (image < kFirstWords) {
      drawNewestSave(core, row, image);
    }
    return true;
  }
  if (onMenu(core, kNewSlot) && save_screens::takesUnusedSave(core)) {
    return true;
  }
  if (onMenu(core, kNewSlot) || onMenu(core, kLoadSlot)) {
    if (image == kNewGame || image == kLoadGame) {
      return true;
    }
    if (image == kPickNewSave || image == kPickLoadSave) {
      core.r[psx::cpu::kA1] = static_cast<std::uint32_t>(kStripTextY);
    }
  }
  return false;
}

} // namespace spyro2::title_menu_draw
