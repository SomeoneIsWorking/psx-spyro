#include "spyro1/core/frame/title_menu_draw.h"

#include "core.h"
#include "core/continue_row.h"
#include "r3000.h"
#include "spyro1/core/frame/save_screens.h"
#include "spyro1/core/frame/title_menu_facts.h"
#include "spyro1/core/frame/title_sprites.h"

#include <array>
#include <cstdint>
#include <optional>

namespace spyro1::title_menu_draw {
namespace {

using namespace title_menu;
using namespace title_sprites;

// The frame Titlescreen_Draw sets at (108, 9): one line parts it into a panel and a strip under it,
// a second the strip into two cells. Offsets from the frame's corner, which are the picture's own.
constexpr std::int32_t kMirroredX = 255 - 108; // the right half's corner
constexpr std::int32_t kStripLineX = 15;
constexpr std::int32_t kStripLineY = 77;
constexpr std::int32_t kCellLineX = 146;
constexpr std::int32_t kCellLineY = 79;
// Rows of plain panel, from the rim to the middle. A mirrored picture starts one column further.
constexpr Part kStripLineCover{.u = 15, .v = 40, .width = 133, .height = 2};
constexpr Part kMirroredStripLineCover{.u = 14, .v = 40, .width = 134, .height = 2};
constexpr Part kCellLineCover{.u = 40, .v = 40, .width = 4, .height = 16};

enum class Frame : std::uint8_t { Open, Strip, Cells };

// The list: each option's letters start at the same column.
constexpr std::int32_t kListX = 146;
constexpr std::int32_t kListY = 31;
constexpr std::int32_t kListStep = 24;
constexpr std::int32_t kAloneX = 220; // New Game alone, in the middle of the frame
struct Option {
  spyro::MenuChoice choice;
  std::uint32_t sprite;
  std::int32_t ink; // the empty columns before its letters
};
constexpr std::array kOptions{
    Option{.choice = spyro::MenuChoice::Continue, .sprite = kContinue, .ink = 28},
    Option{.choice = spyro::MenuChoice::NewGame, .sprite = kNewGame, .ink = 29},
    Option{.choice = spyro::MenuChoice::LoadGame, .sprite = kLoadGame, .ink = 24}};

// Where retail draws save i's picture, dragons and count, and where the list has the one it shows.
constexpr std::int32_t kSaveX = 140;
constexpr std::int32_t kSaveStep = 80;
constexpr std::int32_t kNewestX = 282;
constexpr std::int32_t kNewestDown = 8;

constexpr std::int32_t kStripTextY = 88;
constexpr std::uint32_t kBlinkMask = 0xFu;
constexpr std::uint32_t kBlinkLit = 8u;

bool onMenu(Core &core, std::uint32_t menu) {
  return core.mem_r32(kMode) == kSaveSelect && core.mem_r32(kMenu) == menu;
}

Frame frameOf(Core &core) {
  if (save_screens::asksOnCells(core) || onMenu(core, kOverwrite)) {
    return Frame::Cells;
  }
  const bool picking =
      onMenu(core, kLoadSlot) || (onMenu(core, kNewSlot) && !save_screens::takesUnusedSave(core));
  return picking ? Frame::Strip : Frame::Open;
}

// The two halves are down: lines this screen has no use for go back to plain panel.
void coverLines(Core &core, std::int32_t x, std::int32_t y) {
  const Frame frame = frameOf(core);
  if (frame == Frame::Cells) {
    return;
  }
  if (!drawPart(core,
                kBorder,
                kCellLineCover,
                {.x = x + kCellLineX, .y = y + kCellLineY, .colour = kNormal}) ||
      frame == Frame::Strip) {
    return;
  }
  (void)(drawPart(core,
                  kBorder,
                  kStripLineCover,
                  {.x = x + kStripLineX, .y = y + kStripLineY, .colour = kNormal}) &&
         drawPart(core,
                  kMirroredBorder,
                  kMirroredStripLineCover,
                  {.x = x + kMirroredX, .y = y + kStripLineY, .colour = kNormal}));
}

void drawList(Core &core, const spyro::ContinueRow &row) {
  const spyro::MenuChoice chosen = spyro::menuChoice(row, core.mem_r32(kSelection) == 0u);
  const bool lit = (core.mem_r32(kAnimTimer) & kBlinkMask) < kBlinkLit;
  std::int32_t y = kListY;
  for (const Option &option : kOptions) {
    const std::uint32_t colour = lit && option.choice == chosen ? kHighlight : kNormal;
    if (!row.slot) {
      if (option.choice == spyro::MenuChoice::NewGame) {
        (void)draw(core,
                   option.sprite,
                   {.x = kAloneX - option.ink, .y = kListY + kListStep, .colour = colour});
        return;
      }
      continue;
    }
    if (!draw(core, option.sprite, {.x = kListX - option.ink, .y = y, .colour = colour})) {
      return;
    }
    y += kListStep;
  }
}

// One of retail's sprites for its three saves: only those of the save Continue loads are kept,
// lit while Continue is chosen.
void drawNewestSave(Core &core, const spyro::ContinueRow &row, std::uint32_t sprite) {
  if (!row.slot) {
    return;
  }
  const auto x = static_cast<std::int32_t>(core.r[psx::cpu::kA0]) - kSaveX -
                 static_cast<std::int32_t>(*row.slot) * kSaveStep;
  if (x < 0 || x >= kSaveStep) {
    return;
  }
  (void)draw(core,
             sprite,
             {.x = kNewestX + x,
              .y = static_cast<std::int32_t>(core.r[psx::cpu::kA1]) + kNewestDown,
              .colour = row.selected ? kNormal : kDimmed});
}

} // namespace

bool drawSprite(Core &core, const spyro::ContinueRow &row) {
  const std::uint32_t sprite = core.r[psx::cpu::kA2];
  const auto x = static_cast<std::int32_t>(core.r[psx::cpu::kA0]);
  const auto y = static_cast<std::int32_t>(core.r[psx::cpu::kA1]);
  const bool list = onMenu(core, kNewOrLoad);
  if (sprite == kBorder) {
    return false;
  }
  if (sprite == kMirroredBorder) {
    if (draw(core, sprite, {.x = x, .y = y, .colour = core.r[psx::cpu::kA3]})) {
      coverLines(core, x - kMirroredX, y);
      if (list) {
        drawList(core, row);
      }
    }
    return true;
  }
  if (list) {
    if (sprite != kNewGame && sprite != kLoadGame && !save_screens::isMessage(sprite)) {
      drawNewestSave(core, row, sprite);
    }
    return true;
  }
  if (onMenu(core, kNewSlot) && save_screens::takesUnusedSave(core)) {
    return true;
  }
  if (onMenu(core, kNewSlot) || onMenu(core, kLoadSlot)) {
    if (sprite == kNewGame || sprite == kLoadGame) {
      return true;
    }
    if (save_screens::isMessage(sprite)) {
      core.r[psx::cpu::kA1] = static_cast<std::uint32_t>(kStripTextY);
    }
  }
  return false;
}

} // namespace spyro1::title_menu_draw
