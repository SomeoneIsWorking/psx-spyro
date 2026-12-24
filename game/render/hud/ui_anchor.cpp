#include "render/hud/ui_anchor.h"

#include "core.h"
#include "guest_widescreen_projection.h"

#include <lucent/log.h>

namespace spyro::ui_anchor {

std::int32_t correction(Core &core, const Element &element, Anchor anchor) {
  const bool top = anchor == Anchor::TopLeftEdge;
  const psx::present::HorizontalMargins margins =
      psx::present::hudMargins(core, top ? psx::present::HudRow::Top : psx::present::HudRow::Other);
  const std::int32_t shift = top || anchor == Anchor::LeftEdge ? -margins.left
                             : anchor == Anchor::RightEdge     ? margins.right
                                                               : 0;
  lucent::debug("uihud",
                "element={} index={} anchor={} correction={}",
                element.name,
                element.index,
                name(anchor),
                shift);
  return shift;
}

void shiftArgument(Core &core, std::uint32_t reg, const Element &element, Anchor anchor) {
  core.r[reg] = static_cast<std::uint32_t>(static_cast<std::int32_t>(core.r[reg]) +
                                           correction(core, element, anchor));
}

} // namespace spyro::ui_anchor
