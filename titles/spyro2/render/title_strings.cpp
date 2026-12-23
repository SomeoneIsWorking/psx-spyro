#include "spyro2/render/title_strings.h"

#include "core.h"
#include "core/session.h"
#include "game.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "spyro2/core/save_screens.h"
#include "spyro2/core/title_menu_draw.h"
#include "spyro2/render/render_facts.h"

namespace spyro2::title_strings {
namespace {

constexpr std::uint32_t kPressStartImage = 0xBu;

// The drawer's sprite: u, v, width, height.
constexpr std::uint32_t kSpriteU = 0xC;
constexpr std::uint32_t kSpriteWidth = 0x10;

// FUN_80079878(x, y, image, colour).
void imageDrawer(Core *core) {
  const std::uint32_t image = core->r[psx::cpu::kA2];
  if (title_menu_draw::drawImage(*core, spyro::session(*core).continueMenu.row) ||
      save_screens::drawTitleImage(*core) ||
      (image == kPressStartImage && core->game->nobodyPlays)) {
    return;
  }
  (void)draw(*core,
             core->r[psx::cpu::kA2],
             {.x = static_cast<std::int32_t>(core->r[psx::cpu::kA0]),
              .y = static_cast<std::int32_t>(core->r[psx::cpu::kA1]),
              .colour = core->r[psx::cpu::kA3]});
}

} // namespace

bool draw(Core &core, std::uint32_t image, const Place &place) {
  const std::uint32_t ra = core.r[psx::cpu::kRa];
  const std::uint32_t packet = core.mem_r32(kRenderGlobals.primitiveCursor);
  core.r[psx::cpu::kA0] = static_cast<std::uint32_t>(place.x);
  core.r[psx::cpu::kA1] = static_cast<std::uint32_t>(place.y);
  core.r[psx::cpu::kA2] = image;
  core.r[psx::cpu::kA3] = place.colour;
  if (!psx::cpu::callOriginalOrPropagate(core, kImageDrawer)) {
    return false;
  }
  core.r[psx::cpu::kRa] = ra;
  if (image >= kFirstImage && image <= kLastImage) {
    spyro::session(core).layers.linkedGlyph(packet + kSpriteOffset, kTitleStringFont);
  }
  return true;
}

bool drawPart(Core &core, std::uint32_t image, const Part &part, const Place &place) {
  const std::uint32_t sprite = core.mem_r32(kRenderGlobals.primitiveCursor) + kSpriteOffset;
  if (!draw(core, image, place)) {
    return false;
  }
  const std::uint32_t u = sprite + kSpriteU;
  core.mem_w8(u, static_cast<std::uint8_t>(core.mem_r8(u) + part.u));
  core.mem_w8(u + 1u, static_cast<std::uint8_t>(core.mem_r8(u + 1u) + part.v));
  core.mem_w16(sprite + kSpriteWidth, part.width);
  core.mem_w16(sprite + kSpriteWidth + 2u, part.height);
  return true;
}

void landed(Core &core, const psx::code_module::Digest &content) {
  if (content.hex == kBootOverlaySha256) {
    (void)psx::cpu::tryInstallNativeOverride(
        core, kImageDrawer, "spyro2-title-strings", imageDrawer);
  }
}

} // namespace spyro2::title_strings
