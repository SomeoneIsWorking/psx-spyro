// guest_terrain_screen.h — the horizontal screen tests of this engine family's terrain drawer (see
// guest_terrain_drawer.cpp), with no Core and no GTE.
//
// WHAT RETAIL TESTS. Every projected vertex the drawer keeps is classified against the authored
// window, and a polygon whose vertices are all outside one edge is not drawn. The image spells the
// horizontal half of that test three ways, each on the packed SXY word the GTE returns (x in the
// low halfword, y in the high one). Spyro 2's SCUS_944.25 and Spyro 3's SCUS_944.67 are
// instruction-for-instruction identical here, which is measured (their drawers decompile to the
// same C with one line different), so one restatement of the rule serves both:
//
//   outside either edge   (sxy & 0xFE00) != 0             x < 0 || x >= 512, as one mask
//   at or left of left    (int32)(sxy << 16) <= 0         x <= 0
//   at or right of right  (int32)((sxy << 16) - 0x2000000) >= 0    x >= 512
//
// The vertical tests compare the whole word against a title's top and bottom rows (y << 16) and are
// not touched by widescreen.
//
// WIDESCREEN. At 16:9 the presentation shows the guest's picture with `margin` extra columns on
// each side, so the window a vertex must leave before its polygon may be dropped is [-margin, 512 +
// margin). The three tests are restated against that window with the same integer shapes: the
// shifted comparisons keep retail's wrap-around arithmetic, and the mask becomes the signed range
// test it is equivalent to. With `margin == 0` each test computes exactly what retail computes, so
// 4:3 is bit-for-bit the image.
//
// The authored width is a per-title fact, not a constant here: it is the window that title's own
// display bootstrap states, and a drawer for a title with a different authored window must not
// inherit this one's.
#pragma once

#include "render/field/guest_word.h"

#include <cstdint>

namespace spyro::guest_terrain {

// A title's vertical window as its image tests it: `sxy - top <= 0` above, `sxy - bottom >= 0`
// below.
struct VerticalBounds {
  std::uint32_t top = 0;
  std::uint32_t bottom = 0;
};

// A drawer's own horizontal window: columns `left` up to, not including, `right`.
struct HorizontalEdges {
  std::int32_t left = 0;
  std::int32_t right = 0;
};

class ScreenBounds {
public:
  // A window `nativeWidth` wide, `margin` columns wider on each side. Never narrower than retail's.
  constexpr ScreenBounds(std::int32_t nativeWidth, std::int32_t margin, VerticalBounds vertical)
      : left_(margin > 0 ? -margin : 0), right_(nativeWidth + (margin > 0 ? margin : 0)),
        vertical_(vertical) {}

  // A window with these edges, as a drawer that clips to a smaller one tests it.
  [[nodiscard]] static constexpr ScreenBounds edges(HorizontalEdges horizontal,
                                                    VerticalBounds vertical) {
    ScreenBounds bounds(0, 0, vertical);
    bounds.left_ = horizontal.left;
    bounds.right_ = horizontal.right;
    return bounds;
  }

  [[nodiscard]] constexpr std::int32_t left() const {
    return left_;
  }
  [[nodiscard]] constexpr std::int32_t right() const {
    return right_;
  }

  // The window's first row and the row past its last, as the vertical tests above hold them.
  [[nodiscard]] constexpr std::int32_t topRow() const {
    return static_cast<std::int32_t>(vertical_.top) >> 16;
  }
  [[nodiscard]] constexpr std::int32_t bottomRow() const {
    return static_cast<std::int32_t>(vertical_.bottom) >> 16;
  }

  // `(sxy & 0xFE00) != 0`: x < left || x >= right.
  [[nodiscard]] constexpr bool outsideHorizontal(std::uint32_t sxy) const {
    const std::int32_t x = guest_word::asSigned(guest_word::signedHalf(sxy));
    return x < left_ || x >= right_;
  }

  // `sxy << 16`: x - left in the high halfword, for tests that combine several vertices' words.
  [[nodiscard]] constexpr std::uint32_t fromLeft(std::uint32_t sxy) const {
    return (sxy << 16) - (static_cast<std::uint32_t>(left_) << 16);
  }

  // `(sxy << 16) - 0x2000000`: x - right in the high halfword.
  [[nodiscard]] constexpr std::uint32_t fromRight(std::uint32_t sxy) const {
    return (sxy << 16) - (static_cast<std::uint32_t>(right_) << 16);
  }

  // `(int32)(sxy << 16) <= 0`: x <= left.
  [[nodiscard]] constexpr bool atOrLeftOfLeft(std::uint32_t sxy) const {
    return static_cast<std::int32_t>(fromLeft(sxy)) <= 0;
  }

  // `(int32)((sxy << 16) - 0x2000000) >= 0`: x >= right.
  [[nodiscard]] constexpr bool atOrRightOfRight(std::uint32_t sxy) const {
    return static_cast<std::int32_t>(fromRight(sxy)) >= 0;
  }

  [[nodiscard]] constexpr bool aboveTop(std::uint32_t sxy) const {
    return static_cast<std::int32_t>(sxy - vertical_.top) <= 0;
  }

  [[nodiscard]] constexpr bool belowBottom(std::uint32_t sxy) const {
    return static_cast<std::int32_t>(sxy - vertical_.bottom) >= 0;
  }

private:
  std::int32_t left_ = 0;
  std::int32_t right_ = 0;
  VerticalBounds vertical_;
};

} // namespace spyro::guest_terrain
