// roomiest_pool.h — a pass of the draw run in whichever of the two packet pools has more room
// (Spyro 2 and 3). A widened view fills the draw buffer's own pool, which is as large as a 4:3 view
// needs; the idle buffer's holds only packets the device has already drawn.
#pragma once

#include "core/draw_section.h"
#include "render/field/guest_render_globals.h"

#include <cstdint>
#include <optional>

class Core;

namespace spyro {

class BootPrefixFrameDriver;

// While it lives, the packet cursor and the scratch block's end name the roomiest pool; after it
// they name the draw buffer's own again, as they were.
class RoomiestPool {
public:
  RoomiestPool(Core &core, const guest_render_globals::Globals &globals);
  ~RoomiestPool();
  RoomiestPool(const RoomiestPool &) = delete;
  RoomiestPool &operator=(const RoomiestPool &) = delete;

private:
  // The draw buffer's own pool as the pass found it, while the idle one is in its place.
  struct Own {
    std::uint32_t cursor = 0;
    std::uint32_t end = 0;
  };

  Core &core_;
  const guest_render_globals::Globals &globals_;
  BootPrefixFrameDriver &driver_;
  DrawSection::PacketPool idle_;
  std::optional<Own> own_;
};

} // namespace spyro
