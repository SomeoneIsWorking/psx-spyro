#include "render/field/roomiest_pool.h"

#include "core.h"
#include "core/boot_prefix_frame_driver.h"
#include "game.h"

#include <lucent/log.h>

namespace spyro {

RoomiestPool::RoomiestPool(Core &core, const guest_render_globals::Globals &globals)
    : core_(core), globals_(globals), driver_(core.game->frameDriverAs<BootPrefixFrameDriver>()),
      idle_(driver_.section().idlePool(core)) {
  const Own own{.cursor = core.mem_r32(globals.primitiveCursor),
                .end = core.mem_r32(globals.scratchBaseWord)};
  const std::uint32_t next = driver_.idlePackets().next(idle_.start);
  const std::uint32_t end = idle_.start + idle_.bytes;
  if (static_cast<std::int32_t>(end - next) <= static_cast<std::int32_t>(own.end - own.cursor)) {
    return;
  }
  own_ = own;
  core.mem_w32(globals.primitiveCursor, next);
  core.mem_w32(globals.scratchBaseWord, end);
}

RoomiestPool::~RoomiestPool() {
  if (!own_) {
    return;
  }
  const std::uint32_t end = core_.mem_r32(globals_.primitiveCursor);
  lucent::debug(
      "packetpool",
      "a pass in the idle pool ends at 0x{:08X}, 0x{:X} bytes left; the own pool had 0x{:X}",
      end,
      idle_.start + idle_.bytes - end,
      own_->end - own_->cursor);
  driver_.idlePackets().drew(idle_.start, end);
  core_.mem_w32(globals_.primitiveCursor, own_->cursor);
  core_.mem_w32(globals_.scratchBaseWord, own_->end);
}

} // namespace spyro
