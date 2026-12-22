// portals.h — SCUS_942.28's portal drawer 0x80050BD0: each level portal's outline projected, and
// from afar its opening filled with flat triangles clipped to that outline (0x8004FEA0); near one
// the portal's own sky is drawn through it (0x8004F4BC, 0x80050240), each sky polygon cut to the
// outline (0x8004F7E8).
#pragma once

#include "gte_registers.h"
#include "projected_vertex.h"
#include "render/field/guest_working_memory.h"
#include "render/terrain/guest_camera_builder.h"
#include "render/terrain/guest_terrain_screen.h"
#include "spyro1/render/actor_facts.h"
#include "spyro1/render/sky.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

class Core;

namespace spyro1::portals {

// Portal (cyclorama.h): its sky, point count, plane normal, world sector, then its points.
namespace portal {
inline constexpr std::uint32_t kSky = 0x00;
inline constexpr std::uint32_t kPointCount = 0x04;
inline constexpr std::uint32_t kNormal = 0x08;
inline constexpr std::uint32_t kSector = 0x14;
inline constexpr std::uint32_t kPoints = 0x20;
inline constexpr std::uint32_t kPointBytes = 0x0C;
} // namespace portal
// The portal sky's flat colour (PortalDataSky::copyBgColor).
inline constexpr std::uint32_t kSkyColour = 0x10;

// D_80078DD8: each point's screen x, y and depth, a word each, 16 points at most.
inline constexpr std::uint32_t kProjected = 0x80078DD8u;
inline constexpr std::uint32_t kProjectedBytes = 0xC0u;
// D_80077EA0: the outline's edges, 0x18 bytes each, ended by a zero flag.
inline constexpr std::uint32_t kEdges = 0x80077EA0u;
inline constexpr std::uint32_t kEdgesBytes = 0x108u;
inline constexpr std::uint32_t kEdgeBytes = 0x18u;
// D_80075934: the depth bin the fill is linked into.
inline constexpr std::uint32_t kBin = 0x80075934u;
// The fill queues the pieces a clip splits off here, four words each (8004FF00).
inline constexpr std::uint32_t kPieces = actors::kWorkBlock + 0x800u;
inline constexpr std::uint32_t kPieceBytes = 0x10u;
// D_80075798: where the clipped pieces the near sky queues start.
inline constexpr std::uint32_t kPieceQueue = 0x80075798u;
// D_8007AA00: the outline's bounding window, top, bottom, right and left, each << 16.
inline constexpr std::uint32_t kWindow = 0x8007AA00u;
inline constexpr std::uint32_t kWindowBytes = 0x10u;
// D_8007575C and D_800757D4: how far into the fade band the portal is, and the colour it fades to.
inline constexpr std::uint32_t kFadeStep = 0x8007575Cu;
inline constexpr std::uint32_t kFadeColour = 0x800757D4u;
// D_80075858 and D_800758FC: the near sky's yaw and pitch spin.
inline constexpr std::uint32_t kSkyYaw = 0x80075858u;
inline constexpr std::uint32_t kSkyPitch = 0x800758FCu;

// Past this a portal is only filled; below it its sky is drawn too, faded in over the last 0x1000.
inline constexpr std::int32_t kNearDistance = 0x4000;
inline constexpr std::int32_t kFadeDistance = 0x3000;

// What the near sky reuses from the far pass.
struct Approach {
  std::uint32_t portal = 0;
  std::uint32_t distance = 0;
  std::uint32_t colour = 0;
  std::uint32_t winding = 0;
  std::array<std::uint32_t, 3> centre{};
  std::array<std::uint32_t, 2> average{};
};

// The near sky's spin, a 12-bit yaw and pitch.
struct SkySpin {
  std::uint32_t yaw = 0;
  std::uint32_t pitch = 0;
};

class Portals final : public sky::TriangleCut {
public:
  // `screen` is the window the outline is tested and the fill spans: retail's 512 wide, or the
  // presented one.
  Portals(Core &core,
          const psx::present::EmitMemory &memory,
          spyro::guest_terrain::ScreenBounds screen);

  // 80050E90..800518CC for portal `index`: the outline and, when it shows, the fill. Nullopt when
  // the portal is skipped whole.
  std::optional<Approach> drawFar(std::uint32_t index);
  // 800518CC..80051F5C: within kNearDistance, the outline pushed out and the portal's sky drawn
  // through it with `rotations`.
  void drawNear(const Approach &approach, const sky::Rotations &rotations);

  void cut(const sky::SkyTriangle &triangle, sky::Cyclorama &sky) override;
  void finishSector(sky::Cyclorama &sky) override;

private:
  struct Box {
    std::int32_t minX = 0;
    std::int32_t maxX = 0;
    std::int32_t minY = 0;
    std::int32_t maxY = 0;
  };
  struct Point {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
  };

  // A screen point and the colour word carried with it.
  struct Corner {
    psx::gte::ProjectedVertex point;
    std::uint32_t colour = 0;
  };
  // The outline's points, edges and queued pieces as kProjected, kEdges and kPieces lay them out.
  static constexpr std::size_t kOutlinePoints = kProjectedBytes / portal::kPointBytes;

  [[nodiscard]] Point projected(std::uint32_t i) const;
  [[nodiscard]] std::uint32_t
  neighbour(std::uint32_t i, std::uint32_t count, std::uint32_t winding) const;
  // The edge from point i to j appended at `edges` unless both lie past one screen side; their
  // spans in x and y when it was.
  std::optional<std::array<std::uint32_t, 2>>
  appendEdge(std::uint32_t i, std::uint32_t j, std::uint32_t &edges);
  [[nodiscard]] std::uint32_t
  coverage(const Box &box, std::uint32_t edges, std::uint32_t onScreen) const;
  [[nodiscard]] bool facesCamera(const std::array<std::uint32_t, 3> &centre) const;
  void publishWindow(Box box, std::uint32_t edges);
  // Strictly inside the screen on both axes.
  [[nodiscard]] bool insideOpen(const Point &point) const;
  // A screen-triangle corner moved from retail's edge onto the window's.
  [[nodiscard]] Corner spanned(Corner corner) const;
  // 1/z over the screen of the plane through the outline's points in front of the eye, from the
  // three spanning the most screen area; none when fewer than three lie in front.
  void fitOutlinePlane(std::uint32_t count);
  // `point` at the outline plane's depth under it, the depth the fill and the sky through the
  // opening test at; depth 0, slot order, with no plane.
  [[nodiscard]] psx::gte::ProjectedVertex onOutlinePlane(psx::gte::ProjectedVertex point) const;
  // The outline pushed out; its sky and whether it fades, when it shows.
  std::optional<std::pair<std::uint32_t, bool>> outlineNear(const Approach &approach);
  // 0x8004F4BC, or 0x80050240 when `fading`: sky `sky` through the outline, linked into the
  // portal's bin.
  void drawSky(std::uint32_t sky, bool fading, const sky::Rotations &rotations);
  // 0x8004FEA0: the two screen triangles clipped to the outline, flat in `colour`.
  void fill(std::uint32_t colour);
  void clip(std::array<Corner, 3> corners,
            std::uint32_t edge,
            std::uint32_t &queued,
            std::uint32_t &cursor,
            std::uint32_t command,
            std::uint32_t slot);
  // 0x8004F7E8: a sky triangle cut by each edge from `edge` on, then drawn.
  void cutShaded(std::array<Corner, 3> corners, std::uint32_t edge, sky::Cyclorama &sky);
  // Twice the area `point`'s place spans with `edge`, positive inside it.
  [[nodiscard]] float insideEdge(const psx::gte::ProjectedVertex &point, std::uint32_t edge) const;
  // Retail's NCLIP verdict against `edge`, on the unrounded places: kFirstOut << n set for each
  // corner n outside it.
  [[nodiscard]] std::uint32_t outsideCorners(const std::array<Corner, 3> &corners,
                                             std::uint32_t edge) const;
  // 0x8004FDAC: where the segment from `inside` to `outside` crosses `edge`, and the colour there.
  [[nodiscard]] Corner crossing(Corner inside, Corner outside, std::uint32_t edge);
  // ColorLerp 0x80017E54.
  [[nodiscard]] std::uint32_t
  colourToward(std::uint32_t colour, std::uint32_t target, std::uint32_t amount);
  // func_80016D08: the highest set bit, 0 for 0.
  [[nodiscard]] std::uint32_t topBit(std::uint32_t value);

  Core &core_;
  const psx::present::EmitMemory &memory_;
  spyro::guest_terrain::ScreenBounds screen_;
  // Each outline point's place; kProjected keeps its x and y as separate words.
  std::array<GtePlace, kOutlinePoints> outline_{};
  // 1/z = a x + b y + c over the screen.
  struct InversePlane {
    float a = 0.0f;
    float b = 0.0f;
    float c = 0.0f;
  };
  std::optional<InversePlane> outlinePlane_;
};

// 80050BD0..80050C58: the near sky's spin advanced, as the drawer does once a call.
SkySpin advanceSkySpin(Core &core);
// 80050C5C..80050E8C: the near sky's rotations, the camera's own turned by the spin.
sky::Rotations
nearSkyRotations(Core &core, const spyro::guest_camera::Angles &camera, SkySpin spin);

inline constexpr std::uint32_t kEntry = 0x80050BD0u;

// The draw override: every portal, then the level sky.
void registerOverrides(Core &core);

} // namespace spyro1::portals
