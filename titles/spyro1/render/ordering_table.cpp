#include "spyro1/render/ordering_table.h"

#include "core.h"
#include "core/session.h"
#include "native_dispatch.h"
#include "render/real_shadows.h"
#include "render/terrain/guest_depth_bins.h"
#include "spyro1/core/guest_globals.h"
#include "spyro1/render/terrain_facts.h"

namespace spyro1 {
namespace {

void flattenOverride(Core *core) {
  OrderingTable::assignSlots(*core, core->r[4]);
  const std::uint32_t bins = core->r[4];
  if (psx::cpu::callOriginalOrPropagate(*core, OrderingTable::kFlatten)) {
    spyro::session(*core).vegetation.link(*core, core->r[2]);
    if (bins != 0) {
      spyro::session(*core).terrainCasters.place(*core, terrain::kSharedFacts.vegetation);
      spyro::real_shadows::linkScene(
          *core, core->r[2], spyro::real_shadows::sceneCamera(*core, terrain::kRenderGlobals));
    }
  }
}

} // namespace

void OrderingTable::assignSlots(Core &core, std::uint32_t bins) {
  namespace depth_bins = spyro::depth_bins;
  const depth_bins::Bins published{.table = depth_bins::kTable,
                                   .base = core.mem_r32(terrain::kRenderGlobals.orderingTable),
                                   .named = bins,
                                   .linked = bins};
  depth_bins::assignBins(core, published);
  depth_bins::assignOverlay(
      core, published, depth_bins::overlayBins(core, terrain::kRenderGlobals));
  spyro::session(core).layers.flattened(false);
}

void OrderingTable::registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kFlatten, "spyro1-ordering-table", flattenOverride);
}

} // namespace spyro1
