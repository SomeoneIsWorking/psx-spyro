#include "spyro1/core/frame/title_sprites.h"

#include "core.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "spyro1/core/frame/title_menu_facts.h"

namespace spyro1::title_sprites {
namespace {

// g_aTitlescreenSprites: tpage, clut, width, height, u, v.
constexpr std::uint32_t kTable = 0x8006FACCu;
constexpr std::uint32_t kEntryBytes = 8;
constexpr std::uint32_t kWidth = 4; // and the height, u and v after it

} // namespace

bool draw(Core &core, std::uint32_t sprite, const Place &place) {
  const std::uint32_t ra = core.r[psx::cpu::kRa];
  core.r[psx::cpu::kA0] = static_cast<std::uint32_t>(place.x);
  core.r[psx::cpu::kA1] = static_cast<std::uint32_t>(place.y);
  core.r[psx::cpu::kA2] = sprite;
  core.r[psx::cpu::kA3] = place.colour;
  const bool returned = psx::cpu::callOriginalOrPropagate(core, title_menu::kEmitSprite);
  if (returned) {
    core.r[psx::cpu::kRa] = ra;
  }
  return returned;
}

bool drawPart(Core &core, std::uint32_t sprite, const Part &part, const Place &place) {
  const std::uint32_t entry = sprite == kMirroredBorder ? kBorder : sprite;
  const std::uint32_t size = kTable + entry * kEntryBytes + kWidth;
  const std::uint32_t whole = core.mem_r32(size);
  core.mem_w8(size, part.width);
  core.mem_w8(size + 1u, part.height);
  core.mem_w8(size + 2u, static_cast<std::uint8_t>((whole >> 16u) + part.u));
  core.mem_w8(size + 3u, static_cast<std::uint8_t>((whole >> 24u) + part.v));
  const bool returned = draw(core, sprite, place);
  core.mem_w32(size, whole);
  return returned;
}

} // namespace spyro1::title_sprites
