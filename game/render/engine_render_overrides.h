// engine_render_overrides.h — the render overrides Spyro 2 and 3 share: the terrain drawer, the
// moby visibility walk and its drawer, the sky drawer, the flatten's depth bins, the whole-screen
// overlays and the world draws that test native depth, bound to one image's facts.
#pragma once

#include "core.h"
#include "core/session.h"
#include "gte.h"
#include "native_dispatch.h"
#include "render/field/guest_moby_deferred.h"
#include "render/field/guest_moby_drawer.h"
#include "render/field/guest_moby_shadows.h"
#include "render/field/guest_moby_visibility.h"
#include "render/field/guest_render_globals.h"
#include "render/field/guest_sky_drawer.h"
#include "render/field/roomiest_pool.h"
#include "render/field/spyro_drawer_depth.h"
#include "render/overlay_pair.h"
#include "render/packet_layers.h"
#include "render/real_shadows.h"
#include "render/screen_overlays.h"
#include "render/terrain/engine_terrain_image.h"
#include "render/terrain/guest_depth_bins.h"
#include "render/terrain/guest_terrain_drawer.h"
#include "render/terrain/guest_terrain_facts.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <span>

namespace spyro {

// Spyro's drop shadow (SCUS_944.25 0x800495E8, SCUS_944.67 0x8002D9BC, the same instructions):
// it returns at once while the block's hidden byte +0x13 is set, $at holding the block's +4, $t8
// the block and $t9 the camera.
struct SpyroShadowFacts {
  std::uint32_t entry = 0;
  const char *overrideName = "";
  std::uint32_t block = 0;
};

// The block: the shadow's world position, and the bins it is sorted nearer by.
namespace spyro_shadow {
inline constexpr std::uint32_t kPosition = 0x04;
inline constexpr std::uint32_t kBias = 0x14;
// World units of depth to a bin (800498E8's sum of four depths >> 9), and how many bins the shadow
// spans past its centre at its widest.
inline constexpr std::uint32_t kBinShift = 7;
inline constexpr std::int32_t kReachBins = 3;

// The drawer sorts each of the sixteen triangles by its own depth, so the ground, one face to a
// bin, covers the far ones. Drawn nearer by the shadow's reach they all come after the ground
// below, and their depth test (Tested) keeps them behind what stands in front.
inline void draw(Core &core, const SpyroShadowFacts &facts, std::uint32_t cameraPosition) {
  std::int32_t distance = 0;
  for (std::uint32_t axis = 0; axis < 3; ++axis) {
    distance = std::max(
        distance,
        std::abs(static_cast<std::int32_t>(core.mem_r32(facts.block + kPosition + 4 * axis) -
                                           core.mem_r32(cameraPosition + 4 * axis))));
  }
  const auto bias = static_cast<std::int32_t>(core.mem_r32(facts.block + kBias));
  // A triangle biased past bin 0 is not drawn at all: a near camera keeps the authored bins.
  const std::int32_t spare = (distance >> (kBinShift + 1)) - bias - kReachBins;
  core.mem_w32(facts.block + kBias,
               static_cast<std::uint32_t>(bias + std::clamp(spare, 0, kReachBins)));
  {
    const psx::cpu::DepthUnit unit(core.gte(), guest_render_globals::kWorldDepthScale);
    (void)psx::cpu::callOriginalOrPropagate(core, facts.entry);
  }
  core.mem_w32(facts.block + kBias, static_cast<std::uint32_t>(bias));
}
} // namespace spyro_shadow

// What one image says about the routines it shares with the other.
struct EngineRenderFacts {
  guest_render_globals::Globals globals;
  guest_terrain::Facts terrain;
  guest_moby::Facts moby;
  // The drawer of the walk's render list (SCUS_944.25 0x80044504, SCUS_944.67 0x80031124): each
  // entry's faces under the translation the walk tagged with its view unit and bucket.
  guest_moby_drawer::Facts mobyDrawer;
  guest_moby_shadows::Facts mobyShadows;
  guest_moby_deferred::Facts mobyDeferred;
  spyro_drawer_depth::Facts spyroDrawer;
  SpyroShadowFacts spyroShadow;
  // The dispatcher's HUD pass (bit 0x20), whose gems and heads go through the GTE.
  std::uint32_t hud = 0;
  const char *hudName = "";
  // Runs the HUD pass with the title's widescreen places.
  void (*drawHud)(Core &core) = nullptr;
  guest_sky::Facts sky;
  std::uint32_t flatten = 0;
  const char *flattenName = "";
  // Flatten calls, by return address, whose pass is chained after the first and keeps no bins.
  std::span<const std::uint32_t> unbinnedFlattens;
  screen_overlays::LetterboxFacts letterbox;
  overlay_pair::Facts overlayLink;
  WholeFrameUi wholeFrameUi;
};

namespace engine_render {

// An override is a plain `void (*)(Core *)`, so each image's facts are a template argument.
template <const EngineRenderFacts &facts>
inline constexpr guest_terrain::EngineTerrainImage kTerrainImage{facts.terrain, facts.globals};

template <const EngineRenderFacts &facts> void drawTerrain(Core *core) {
  const RoomiestPool pool(*core, facts.globals);
  guest_terrain::draw(*core, kTerrainImage<facts>);
}

template <const EngineRenderFacts &facts> void drawSky(Core *core) {
  // The sky casts no shadow.
  if (core->shadowScenes.lighting()) {
    return;
  }
  const RoomiestPool pool(*core, facts.globals);
  guest_sky::draw(*core, facts.sky, facts.terrain, facts.globals);
}

template <const EngineRenderFacts &facts> void walkMobys(Core *core) {
  guest_moby::walk(*core, facts.moby, facts.globals, {});
}

template <const EngineRenderFacts &facts>
inline constexpr guest_moby_deferred::Image kDeferredImage{
    facts.mobyDeferred, facts.moby, facts.terrain, facts.globals};

template <const EngineRenderFacts &facts> void drawDeferredMobys(Core *core) {
  guest_moby_deferred::draw(*core, kDeferredImage<facts>, guest_moby_deferred::Selection::Retail);
}

template <const EngineRenderFacts &facts> void drawMarginDeferredMobys(Core *core) {
  guest_moby_deferred::draw(*core, kDeferredImage<facts>, guest_moby_deferred::Selection::Margin);
}

template <const EngineRenderFacts &facts> void drawMobys(Core *core) {
  guest_moby_drawer::draw(*core,
                          {.drawer = facts.mobyDrawer,
                           .walk = facts.moby,
                           .globals = facts.globals,
                           .sectorTable = facts.terrain.classify.sectorTable,
                           .shadowDrawer = facts.mobyShadows.entry,
                           .deferredDrawer = facts.mobyDeferred.entry,
                           .marginDeferred = drawMarginDeferredMobys<facts>});
}

template <const EngineRenderFacts &facts> void drawMobyShadows(Core *core) {
  guest_moby_shadows::draw(
      *core, {.shadows = facts.mobyShadows, .terrain = facts.terrain, .globals = facts.globals});
}

template <const EngineRenderFacts &facts> void drawSpyro(Core *core) {
  spyro_drawer_depth::draw(*core, facts.spyroDrawer);
}

// The HUD casts no shadow.
template <const EngineRenderFacts &facts> void drawHud(Core *core) {
  if (!core->shadowScenes.lighting()) {
    facts.drawHud(*core);
  }
}

// Real shadows replace the drop shadow: it takes its own hidden exit.
template <const EngineRenderFacts &facts> void drawSpyroShadow(Core *core) {
  if (!real_shadows::replacesBlobs(*core)) {
    spyro_shadow::draw(*core, facts.spyroShadow, facts.globals.cameraPosition);
    return;
  }
  core->r[1] = core->mem_r32(facts.spyroShadow.block + 4u);
  core->r[24] = facts.spyroShadow.block;
  core->r[25] = facts.globals.cameraRotation;
}

template <const EngineRenderFacts &facts> void flatten(Core *core) {
  PacketLayers &layers = session(*core).layers;
  const bool binned =
      std::ranges::find(facts.unbinnedFlattens, core->r[31]) == facts.unbinnedFlattens.end();
  if (binned) {
    const depth_bins::Bins published = depth_bins::publishedBins(*core, facts.globals);
    depth_bins::assignBins(*core, published);
    depth_bins::assignOverlay(*core, published, depth_bins::overlayBins(*core, facts.globals));
  } else {
    layers.secondPass();
  }
  layers.flattened(facts.wholeFrameUi.covers(*core));
  if (psx::cpu::callOriginalOrPropagate(*core, facts.flatten) && binned) {
    session(*core).vegetation.link(*core, core->r[2]);
    session(*core).terrainCasters.place(*core, facts.terrain.vegetation);
    real_shadows::linkScene(*core, core->r[2], real_shadows::sceneCamera(*core, facts.globals));
  }
}

} // namespace engine_render

template <const EngineRenderFacts &facts> void registerEngineRenderOverrides(Core &core) {
  psx::cpu::installNativeOverride(
      core, facts.terrain.entry, facts.terrain.overrideName, engine_render::drawTerrain<facts>);
  psx::cpu::installNativeOverride(
      core, facts.moby.entry, facts.moby.overrideName, engine_render::walkMobys<facts>);
  psx::cpu::installNativeOverride(
      core, facts.mobyDrawer.entry, facts.mobyDrawer.overrideName, engine_render::drawMobys<facts>);
  psx::cpu::installNativeOverride(core,
                                  facts.mobyShadows.entry,
                                  facts.mobyShadows.overrideName,
                                  engine_render::drawMobyShadows<facts>);
  psx::cpu::installNativeOverride(core,
                                  facts.mobyDeferred.entry,
                                  facts.mobyDeferred.overrideName,
                                  engine_render::drawDeferredMobys<facts>);
  psx::cpu::installNativeOverride(
      core, facts.sky.entry, facts.sky.overrideName, engine_render::drawSky<facts>);
  psx::cpu::installNativeOverride(
      core, facts.flatten, facts.flattenName, engine_render::flatten<facts>);
  screen_overlays::installLetterbox(
      core, facts.letterbox, screen_overlays::letterboxOverride<facts.letterbox>);
  overlay_pair::installAll<facts.overlayLink>(core);
  psx::cpu::installNativeOverride(core,
                                  facts.spyroDrawer.entry,
                                  facts.spyroDrawer.overrideName,
                                  engine_render::drawSpyro<facts>);
  psx::cpu::installNativeOverride(core,
                                  facts.spyroShadow.entry,
                                  facts.spyroShadow.overrideName,
                                  engine_render::drawSpyroShadow<facts>);
  psx::cpu::installNativeOverride(core, facts.hud, facts.hudName, engine_render::drawHud<facts>);
  // A moby's faces keep its drawer's order and test at their biased buckets
  // (guest_moby_visibility.cpp).
  core.depthTest.mark(facts.terrain.entry,
                      psx::present::DepthOrder::Polygon,
                      guest_render_globals::kDepthBinViewUnits);
  // Water over the added grass on its banks shows only where it lies nearer.
  core.depthTest.testsGlass(facts.terrain.entry);
  core.depthTest.mark(facts.mobyDrawer.entry, psx::present::DepthOrder::Model);
  core.vertexPlaces.sortFaces({.function = facts.mobyDrawer.entry,
                               .faceLoad = guest_moby::kDrawerFaceLoad,
                               .slots = guest_moby::drawerFaceSlots});
  spyro_drawer_depth::markDepth(core, facts.spyroDrawer);
  core.depthTest.mark(facts.spyroShadow.entry, psx::present::DepthOrder::Tested);
}

} // namespace spyro
