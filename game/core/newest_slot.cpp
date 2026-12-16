#include "core/newest_slot.h"

#include "core.h"
#include "game.h"
#include "memcard.h"

#include <lucent/log.h>

#include <array>
#include <span>

namespace spyro {
namespace {

constexpr std::size_t kNameBytes = 32;

int fileBlock(Core &core, std::uint32_t fileName) {
  std::array<char, kNameBytes> name{};
  core.readCString(fileName, name.data(), name.size());
  return core.game->memcard.dirFind(name.data());
}

} // namespace

void stampNewestSlot(Core &core, std::uint32_t fileName, std::uint32_t slot) {
  Memcard &card = core.game->memcard;
  const int block = fileBlock(core, fileName);
  std::array<std::uint8_t, Memcard::kFrameSize> header{};
  if (block < 0 || !card.readFile(block, 0, header)) {
    lucent::warn("continue", "no card file to stamp slot {} in", slot);
    return;
  }
  header[kNewestSlotStamp] = kNewestSlotMagic;
  header[kNewestSlotStamp + 1] = static_cast<std::uint8_t>(slot + 1u);
  if (!card.writeFile(block, 0, header)) {
    lucent::warn("continue", "slot {} stamp not written", slot);
    return;
  }
  lucent::info("continue", "slot {} is the newest save", slot);
}

void carryNewestSlot(Core &core, std::uint32_t fileName, std::uint32_t header) {
  const int block = fileBlock(core, fileName);
  std::array<std::uint8_t, 2> stamp{};
  if (block < 0 || !core.game->memcard.readFile(block, kNewestSlotStamp, stamp) ||
      stamp[0] != kNewestSlotMagic) {
    return;
  }
  core.mem_w8(header + kNewestSlotStamp, stamp[0]);
  core.mem_w8(header + kNewestSlotStamp + 1u, stamp[1]);
}

std::optional<std::uint32_t> newestSlot(Core &core, std::uint32_t header, std::uint32_t slots) {
  const std::uint32_t named = core.mem_r8(header + kNewestSlotStamp + 1u);
  if (core.mem_r8(header + kNewestSlotStamp) != kNewestSlotMagic || named == 0u || named > slots) {
    return std::nullopt;
  }
  return named - 1u;
}

} // namespace spyro
