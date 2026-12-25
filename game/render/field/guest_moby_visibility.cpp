#include "render/field/guest_moby_visibility.h"

#include "core.h"
#include "game.h"
#include "render/field/guest_moby_frustum.h"
#include "render/field/guest_moby_gte.h"
#include "render/field/guest_moby_rotation.h"
#include "render/field/guest_render_globals.h"
#include "render/field/guest_view_slope.h"
#include "render/field/guest_word.h"
#include "render/field/guest_working_memory.h"
#include "render/field/moby_record.h"

#include <array>
#include <cmath>

namespace spyro::guest_moby {
namespace {

namespace gte = guest_moby_gte;
using guest_moby_frustum::HorizontalSlope;
using guest_moby_frustum::ViewPoint;
using psx::gte::RotationWords;

// The scratch block's regions, as offsets below [globals_.scratchBaseWord]
// (SCUS_944.25 800438B4..800438E0; SCUS_944.67 800304D4..80030500).
constexpr std::uint32_t kCloseListBelow = 0x1C00;                                         // LO
constexpr std::uint32_t kDeferredBelow = 0x1400;                                          // CR8
constexpr std::uint32_t kDeferredEndBelow = 0x1010;                                       // CR9
constexpr std::uint32_t kRenderListBelow = kDrawerScratchBelow - kRenderListAboveScratch; // fp
constexpr std::uint32_t kRenderListEndBelow = 0x10;                                       // HI

// Mesh header fields.
constexpr std::uint32_t kMeshDetail = 0x02; // u16: centre shift (low), detail level (high)
constexpr std::uint32_t kMeshOverlayDetail = 0x03;
constexpr std::uint32_t kMeshRadius = 0x07; // u8, x16
constexpr std::uint32_t kMeshRadiusShift = 4;
constexpr std::uint32_t kMeshSubSphere = 0x08; // packed i8 x, y, z and u8 radius, x8
constexpr std::uint32_t kMeshTextures = 0x24;
constexpr std::uint32_t kMeshSlotsAnimation = 0x34;
constexpr std::uint32_t kMeshCloseByte = 0x2B;
constexpr std::uint32_t kSlotMesh = 0x3C;

constexpr std::int32_t kCloseDepth = 0x1200;
constexpr std::int32_t kFarDepth = 63000;
constexpr std::uint32_t kDeferredUnbounded = 0xFFFF;
constexpr std::uint32_t kNegativeTextureBits = 0xFC000000u;

using spyro::guest_word::asSigned;
using spyro::guest_word::asWord;

// A mesh's slot array and a record's packed selector word (slot A, slot B, frame A, frame B).
struct MeshSlots {
  std::uint32_t slots = 0;
  std::uint32_t packed = 0;
  // The array is resident: its word is a pointer, not a load request.
  [[nodiscard]] bool resident() const {
    return asSigned(slots) <= 0;
  }
  [[nodiscard]] std::uint32_t slot() const {
    return (packed & 0xFFu) * 4 + slots;
  }
  [[nodiscard]] std::uint32_t slotB() const {
    return ((packed >> 6) & 0x3FCu) + slots;
  }
};

MeshSlots meshSlots(Core &core, const Facts &facts, std::uint32_t meshIndex, std::uint32_t packed) {
  return MeshSlots{.slots = core.mem_r32(facts.meshSlotTable + meshIndex * 4), .packed = packed};
}

std::uint32_t slotMesh(Core &core, std::uint32_t slot) {
  return core.mem_r32(slot + kSlotMesh);
}

// The slot's mesh for a reader that runs outside the walk; none while a level's data is being
// replaced, when the pointers name anything.
std::optional<std::uint32_t> loadedSlotMesh(Core &core, std::uint32_t slot) {
  if (!core.isGuestStorage(slot + kSlotMesh, 4u)) {
    return std::nullopt;
  }
  const std::uint32_t mesh = slotMesh(core, slot);
  return core.isGuestStorage(mesh, kMeshSlotsAnimation) ? std::optional(mesh) : std::nullopt;
}

class MobyWalk {
public:
  MobyWalk(Core &core,
           const Facts &facts,
           const guest_render_globals::Globals &globals,
           const Selection &selection)
      : core_(core), facts_(facts), globals_(globals), selection_(selection),
        presented_(presentedSlope(core)),
        slope_(selection.margin != nullptr ? presented_ : guest_moby_frustum::kRetailSlope) {}

  void run();

private:
  enum class Step : std::uint8_t {
    Next,
    End,
  };

  // One deferred-buffer slot: the record and the words retail stores after it.
  struct Deferred {
    std::uint32_t rec = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    std::uint32_t tail = 0;
    std::uint32_t slot = 0;
  };

  // The moby's centre relative to the camera, in the walk's quarter units.
  struct CameraOffset {
    std::int32_t dx = 0;
    std::int32_t dy = 0;
    std::int32_t dz = 0;
  };

  // A record whose mesh is resident, with that mesh.
  struct Candidate {
    std::uint32_t rec = 0;
    std::uint32_t mesh = 0;
    MeshSlots slots;
  };

  // How a margin call reached the record: through a group the guest shows, or a margin-only
  // sector, which retail draws nowhere.
  enum class Reach : std::uint8_t { Shown, MarginOnly };

  Step visit(std::uint32_t rec);
  MeshSlots slotsOf(std::uint32_t rec);
  void defer(const Deferred &deferred);
  Step drawCandidate(std::uint32_t rec,
                     const CameraOffset &offset,
                     std::int32_t drawDistance,
                     const MeshSlots &slots,
                     Reach reach);
  void listClose(const Candidate &candidate, std::int32_t depth);
  RotationWords orient(std::uint32_t rec);
  [[nodiscard]] bool subSphereRejects(std::uint32_t mesh);
  [[nodiscard]] bool edgeTestsCullMargin(const guest_moby_frustum::ViewPoint &view,
                                         std::uint32_t radius,
                                         const guest_moby_frustum::SphereMargins &margins) const;
  Step finishEntry(const Candidate &candidate);
  [[nodiscard]] bool margin() const {
    return selection_.margin != nullptr;
  }

  Core &core_;
  const Facts &facts_;
  const guest_render_globals::Globals &globals_;
  const Selection &selection_;
  HorizontalSlope presented_;
  // The slope the frustum tests list on: retail's, or the presented view's for the margin.
  HorizontalSlope slope_;
  RotationWords camera_{};
  std::int32_t cameraX_ = 0;
  std::int32_t cameraY_ = 0;
  std::int32_t cameraZ_ = 0;
  std::uint32_t entry_ = 0;
  std::uint32_t listEnd_ = 0;
  std::uint32_t closeCursor_ = 0;
  // Retail's v1 at return is the last scratch value it held. The O32 contract treats v1 as a
  // result register, so the walk carries the same value to the same exit.
  std::uint32_t v1_ = 0;
};

void MobyWalk::run() {
  guest_render_globals::spillBorrowedRegisters(core_, globals_);
  const std::uint32_t base = core_.mem_r32(globals_.scratchBaseWord);
  const std::uint32_t firstRecord = core_.mem_r32(facts_.firstRecordWord);
  core_.gte().writeData(gte::kVxy1, base - kDrawerScratchBelow);
  core_.gte().writeData(gte::kVz1, core_.mem_r32(facts_.drawerParameter));
  entry_ = base - kRenderListBelow;
  listEnd_ = base - kRenderListEndBelow;
  closeCursor_ = base - kCloseListBelow;
  core_.gte().writeControl(gte::kDeferredCursor, base - kDeferredBelow);
  core_.gte().writeControl(gte::kDeferredEnd, base - kDeferredEndBelow);
  cameraX_ = asSigned(core_.mem_r32(globals_.cameraPosition));
  cameraY_ = asSigned(core_.mem_r32(globals_.cameraPosition + 4));
  cameraZ_ = asSigned(core_.mem_r32(globals_.cameraPosition + 8));
  camera_ = guest_memory::rotationAt(psx::present::EmitMemory(core_), globals_.cameraRotation);

  std::uint32_t rec = firstRecord;
  while (visit(rec) == Step::Next) {
    rec += moby_record::kBytes;
  }

  core_.mem_w32(facts_.closeCursorHome, closeCursor_);
  const std::uint32_t deferred = core_.gte().readControl(gte::kDeferredCursor);
  core_.mem_w32(entry_, 0);
  core_.mem_w32(deferred, 0);
  core_.r[2] = facts_.exitV0;
  core_.r[3] = v1_;
}

MobyWalk::Step MobyWalk::visit(std::uint32_t rec) {
  const std::int32_t flag = core_.mem_r8s(rec + record::kFlag);
  if (flag < 0) {
    return flag == record::kEnd ? Step::End : Step::Next;
  }
  const std::uint32_t reachWord = core_.mem_r16(rec + record::kReach);
  core_.mem_w8(rec + record::kClass, 0);
  // The reach byte is signed and in 256-unit steps. The previous frame's class (the high byte of
  // the same halfword, read before it was cleared) extends it by 256 or 512.
  const std::int32_t reach = static_cast<std::int8_t>(reachWord & 0xFFu) * 256;
  const std::int32_t drawDistance = reach + static_cast<std::int32_t>(reachWord & 0x300u);
  if (reach <= 0) {
    if (reach == 0 || margin()) {
      return Step::Next;
    }
    const std::uint32_t z = core_.mem_r32(rec + moby_record::kZ);
    v1_ = z;
    const MeshSlots mesh = slotsOf(rec);
    defer({.rec = rec,
           .x = core_.mem_r32(rec + moby_record::kX),
           .y = core_.mem_r32(rec + moby_record::kY),
           .tail = kDeferredUnbounded,
           .slot = mesh.slot()});
    return Step::Next;
  }

  const std::int32_t dx = asSigned(core_.mem_r32(rec + moby_record::kX) - asWord(cameraX_)) >> 2;
  if (dx + drawDistance <= 0 || dx - drawDistance >= 0) {
    return Step::Next;
  }
  const std::uint32_t rawZ = core_.mem_r32(rec + moby_record::kZ);
  v1_ = rawZ;
  const std::int32_t dy = asSigned(asWord(cameraY_) - core_.mem_r32(rec + moby_record::kY)) >> 2;
  if (dy + drawDistance <= 0) {
    return Step::Next;
  }
  v1_ = asWord(cameraZ_) - rawZ;
  if (dy - drawDistance >= 0) {
    return Step::Next;
  }
  const std::int32_t dz = asSigned(v1_) >> 2;
  v1_ = asWord(dz);
  if (dz + drawDistance <= 0 || dz - drawDistance >= 0) {
    return Step::Next;
  }
  const std::uint32_t group = core_.mem_r8(rec + record::kGroup);
  const bool shown = group >= 0xFE || core_.mem_r8(globals_.visibilityGroups + group) != 0;
  if (!shown && !(margin() && selection_.margin->lists(selection_.level, group))) {
    return Step::Next;
  }
  const MeshSlots mesh = slotsOf(rec);
  if (!mesh.resident()) {
    // The mesh is not resident: its slot word is not a pointer. Hand the moby on with its
    // camera-relative centre and reach instead of drawing it.
    defer({.rec = rec,
           .x = asWord(dx),
           .y = asWord(dy),
           .tail = asWord(drawDistance),
           .slot = mesh.slot()});
    return Step::Next;
  }
  return drawCandidate(rec,
                       {.dx = dx, .dy = dy, .dz = dz},
                       drawDistance,
                       mesh,
                       shown ? Reach::Shown : Reach::MarginOnly);
}

MeshSlots MobyWalk::slotsOf(std::uint32_t rec) {
  return meshSlots(core_,
                   facts_,
                   core_.mem_r16(rec + moby_record::kMesh),
                   core_.mem_r32(rec + record::kKeyframes));
}

// SCUS_944.25 8004415C..80044194. The record pointer is stored even when the buffer is full; the
// rest of the slot is written and the cursor advanced only when it is not.
void MobyWalk::defer(const Deferred &deferred) {
  const std::uint32_t cursor = core_.gte().readControl(gte::kDeferredCursor);
  const std::uint32_t end = core_.gte().readControl(gte::kDeferredEnd);
  core_.mem_w32(cursor, deferred.rec);
  if (cursor == end) {
    return;
  }
  core_.mem_w32(cursor + 4, (deferred.x << 16) + (deferred.y & 0xFFFFu));
  v1_ = (v1_ << 16) + deferred.tail;
  core_.mem_w32(cursor + 8, v1_);
  core_.mem_w32(cursor + 12, deferred.slot);
  core_.gte().writeControl(gte::kDeferredCursor, cursor + 16);
}

// SCUS_944.25 800439F4..80043B04: rotate the centre into view space and cull its bounding sphere.
MobyWalk::Step MobyWalk::drawCandidate(std::uint32_t rec,
                                       const CameraOffset &offset,
                                       std::int32_t drawDistance,
                                       const MeshSlots &slots,
                                       Reach reach) {
  const Candidate candidate{.rec = rec, .mesh = slotMesh(core_, slots.slot()), .slots = slots};
  const std::uint32_t mesh = candidate.mesh;
  core_.gte().loadRotation(camera_);
  const std::uint32_t radius = static_cast<std::uint32_t>(core_.mem_r8(mesh + kMeshRadius))
                               << kMeshRadiusShift;
  core_.gte().writeData(gte::kIr3, asWord(offset.dx));
  core_.gte().writeData(gte::kIr1, asWord(offset.dy));
  core_.gte().writeData(gte::kIr2, asWord(offset.dz));
  core_.gte().execute(gte::kMvmvaRtIr);
  const ViewPoint view{asSigned(core_.gte().readData(gte::kMac1)),
                       asSigned(core_.gte().readData(gte::kMac2)),
                       asSigned(core_.gte().readData(gte::kMac3))};
  v1_ = asWord(view.z);
  if (view.z - drawDistance >= 0 || guest_moby_frustum::behindEye(view, radius)) {
    return Step::Next;
  }
  const guest_moby_frustum::SphereMargins margins = guest_moby_frustum::sphereMargins(radius);
  if (guest_moby_frustum::outsideHorizontal(view, margins, slope_)) {
    return Step::Next;
  }
  // Of the mobys retail shows, the margin lists only spheres wholly past its window; retail drew
  // the rest. A margin-only sector's moby is listed whole wherever it reaches.
  if (margin()) {
    if (reach == Reach::Shown &&
        !guest_moby_frustum::outsideHorizontal(view, margins, guest_moby_frustum::kRetailSlope)) {
      return Step::Next;
    }
  }
  listClose(candidate, view.z);
  if (guest_moby_frustum::outsideVertical(view, margins)) {
    return Step::Next;
  }
  core_.gte().writeControl(gte::kTranslationX, asWord(view.x));
  core_.gte().writeControl(gte::kTranslationY, asWord(view.y));
  core_.gte().writeControl(gte::kTranslationZ, asWord(view.z));
  const std::uint32_t mobyClass =
      guest_moby_frustum::insideFrustum(view, margins, slope_) ? 2u : 1u;
  core_.mem_w8(rec + record::kClass, static_cast<std::uint8_t>(mobyClass));

  const RotationWords rotation = orient(rec);
  core_.mem_w32(entry_ + entry::kClass, mobyClass);
  for (std::uint32_t i = 0; i < gte::kRotationWords; ++i) {
    core_.mem_w32(entry_ + entry::kRotation + 4 * i, rotation[i]);
  }
  core_.mem_w32(entry_ + entry::kRecord, rec);
  if (mobyClass == 1 && subSphereRejects(mesh)) {
    return Step::Next;
  }
  if (edgeTestsCullMargin(view, radius, margins)) {
    core_.mem_w32(entry_ + entry::kClass, 2);
  }
  return finishEntry(candidate);
}

// SCUS_944.25 80043A94..80043AD8: a moby flagged close and nearer than kCloseDepth is also listed
// with one byte of its mesh, whatever the vertical test then decides.
void MobyWalk::listClose(const Candidate &candidate, std::int32_t depth) {
  if (asSigned(core_.mem_r32(candidate.rec + record::kCloseFlag)) >= 0 ||
      depth - kCloseDepth >= 0) {
    return;
  }
  const std::uint32_t byte =
      core_.mem_r8(((candidate.slots.packed >> 13) & 0x7F8u) + candidate.mesh + kMeshCloseByte);
  core_.mem_w32(closeCursor_, candidate.rec);
  core_.mem_w32(closeCursor_ + 4, byte);
  closeCursor_ += 8;
}

// SCUS_944.25 80043B68..80043D7C and 8004419C..80044500: compose the moby's orientation onto the
// camera.
RotationWords MobyWalk::orient(std::uint32_t rec) {
  const std::uint32_t flags = core_.mem_r32(rec + record::kFlags);
  const std::uint32_t angles = core_.mem_r32(rec + moby_record::kAngles);
  RotationWords rotation = camera_;
  v1_ = globals_.cameraSineTable;
  core_.mem_w32(entry_ + entry::kFlags, flags);
  if ((flags & record::kInterpolatedAngles) == 0) {
    guest_moby_rotation::composeTabled(
        core_, globals_.cameraSineTable, {.angles = angles}, rotation);
    return rotation;
  }
  if ((flags & record::kMirrored) == 0) {
    core_.mem_w32(entry_ + entry::kFlags, 0);
  }
  // Retail's multiplies need HI/LO, so it parks the close-list cursor and the list end in two
  // light-matrix registers for the duration and leaves them there.
  core_.gte().writeControl(gte::kParkedCursor, closeCursor_);
  core_.gte().writeControl(gte::kParkedListEnd, listEnd_);
  guest_moby_rotation::composeInterpolated(
      core_, globals_.cameraSineTable, {.angles = angles, .flags = flags}, rotation);
  if ((flags & record::kMirrored) == 0) {
    v1_ = rotation[0] & 0xFFFFu;
    return rotation;
  }
  v1_ = rotation[3] & 0xFFFFu;
  guest_moby_rotation::mirror(rotation);
  return rotation;
}

// The drawers' class-1 edge tests (SCUS_944.25 80044BB0, SCUS_944.67 in 80031124) keep retail's 4:3
// window, so in a widened view they drop a moby's polygons in the margins. A sphere clear of the
// eye that reaches past that window is drawn untested; the GPU clips what lies off the canvas.
bool MobyWalk::edgeTestsCullMargin(const ViewPoint &view,
                                   std::uint32_t radius,
                                   const guest_moby_frustum::SphereMargins &margins) const {
  return presented_ != guest_moby_frustum::kRetailSlope &&
         guest_moby_frustum::clearOfEye(view, radius) &&
         !guest_moby_frustum::insideHorizontal(view, margins, guest_moby_frustum::kRetailSlope);
}

// SCUS_944.25 80043DA8..80043EE8: a class-1 moby whose mesh names a second sphere is culled on it
// too, and promoted to class 2 when that sphere is fully inside.
bool MobyWalk::subSphereRejects(std::uint32_t mesh) {
  const std::uint32_t sphere = core_.mem_r32(mesh + kMeshSubSphere);
  if (sphere == 0) {
    return false;
  }
  const auto signedByte = [sphere](std::uint32_t shift) {
    return static_cast<std::int32_t>(static_cast<std::int8_t>((sphere >> shift) & 0xFFu)) * 8;
  };
  core_.gte().writeData(gte::kIr3, asWord(signedByte(24)));
  core_.gte().writeData(gte::kIr1, asWord(-signedByte(16)));
  core_.gte().writeData(gte::kIr2, asWord(-signedByte(8)));
  const std::uint32_t radius = (sphere & 0xFFu) << 3;
  core_.gte().execute(gte::kMvmvaRtIrTr);
  const ViewPoint view{asSigned(core_.gte().readData(gte::kMac1)),
                       asSigned(core_.gte().readData(gte::kMac2)),
                       asSigned(core_.gte().readData(gte::kMac3))};
  if (guest_moby_frustum::behindEye(view, radius)) {
    return true;
  }
  const guest_moby_frustum::SphereMargins margins = guest_moby_frustum::sphereMargins(radius);
  if (guest_moby_frustum::outsideHorizontal(view, margins, slope_) ||
      guest_moby_frustum::outsideVertical(view, margins)) {
    return true;
  }
  if (guest_moby_frustum::insideFrustum(view, margins, slope_)) {
    core_.mem_w32(entry_ + entry::kClass, 2);
  }
  return false;
}

// SCUS_944.25 80043EEC..800440C8: mesh, overlay, shading, detail and the projected centre.
MobyWalk::Step MobyWalk::finishEntry(const Candidate &candidate) {
  const auto [rec, mesh, slots] = candidate;
  const std::int32_t cx = asSigned(core_.gte().readControl(gte::kTranslationX));
  const std::int32_t cy = asSigned(core_.gte().readControl(gte::kTranslationY));
  const std::int32_t cz = asSigned(core_.gte().readControl(gte::kTranslationZ));
  const std::uint32_t biasWord = core_.mem_r16(rec + record::kDepthBias);
  const std::uint32_t overlay =
      core_.mem_r8(facts_.keyframeBlend + core_.mem_r8(rec + record::kKeyProgress));
  const std::int32_t depthBias = static_cast<std::int32_t>((biasWord & 0xFFu) << 8) - cz;
  const std::uint32_t scale = biasWord >> 8;
  std::uint32_t texture = core_.mem_r32(((slots.packed >> 13) & 0x7F8u) + mesh + kMeshTextures);
  const std::uint32_t detailWord = core_.mem_r16(mesh + kMeshDetail);
  const std::uint32_t shift = detailWord & 0xFFu;
  std::uint32_t detail = detailWord >> 8;
  if (overlay != 0) {
    const std::uint32_t overlayMesh = slotMesh(core_, slots.slotB());
    const std::uint32_t overlayDetail = core_.mem_r8(overlayMesh + kMeshOverlayDetail);
    const std::uint32_t overlayTexture =
        core_.mem_r32(((slots.packed >> 21) & 0x7F8u) + overlayMesh + kMeshTextures);
    if (asSigned(overlayDetail - detail) > 0) {
      detail = overlayDetail;
    }
    core_.mem_w8(entry_ + entry::kOverlay, static_cast<std::uint8_t>(overlay));
    core_.mem_w32(entry_ + entry::kOverlayMesh, overlayMesh);
    core_.mem_w32(entry_ + entry::kOverlayTexture, overlayTexture);
  }
  core_.mem_w8(entry_ + entry::kDetail, static_cast<std::uint8_t>(detail));
  core_.mem_w8(entry_ + entry::kDetailLimit, static_cast<std::uint8_t>(shift + detail));

  const std::int32_t angles = asSigned(core_.mem_r32(rec + moby_record::kAngles));
  const std::int32_t x4 = asSigned(asWord(cx) << 2);
  const std::int32_t y4 = asSigned(asWord(cy) << 2);
  const std::int32_t z4 = asSigned(asWord(cz) << 2);
  const std::int32_t viewBin = z4 >> 7;
  std::int32_t bin = viewBin - (angles >> 24);
  core_.mem_w16(entry_ + entry::kDepthBias, static_cast<std::uint16_t>(depthBias));
  if (bin < 0) {
    bin = 0;
  }
  // The bins the drawer sorts the moby nearer than its centre lies.
  const std::int32_t sortedNearer = viewBin - bin;
  if (bin - 0x110 >= 0) {
    bin += 0x20;
    if (bin - 0x1C0 >= 0) {
      const std::uint32_t mark = core_.mem_r32(globals_.orderingTable) + asWord(bin << 3) + 0x200;
      if (asSigned(core_.mem_r32(globals_.orderingTableMark) - mark) < 0) {
        core_.mem_w32(globals_.orderingTableMark, mark);
      }
    }
  }
  core_.mem_w32(entry_ + entry::kMesh, mesh);
  if (depthBias < 0) {
    texture |= kNegativeTextureBits;
  }
  core_.mem_w32(entry_ + entry::kTexture, texture);
  core_.mem_w16(entry_ + entry::kDepthBin, static_cast<std::uint16_t>(bin));

  const std::uint32_t amount = shift & 31u;
  std::int32_t x = x4 >> amount;
  std::int32_t y = y4 >> amount;
  std::int32_t z = z4 >> amount;
  if (scale != 0) {
    core_.gte().writeData(gte::kIr0, scale);
    core_.gte().writeData(gte::kIr1, asWord(x));
    core_.gte().writeData(gte::kIr2, asWord(y));
    core_.gte().writeData(gte::kIr3, asWord(z));
    core_.gte().execute(gte::kGpf);
    z = asSigned(core_.gte().readData(gte::kMac3)) >> 5;
    y = asSigned(core_.gte().readData(gte::kMac2)) >> 5;
    x = asSigned(core_.gte().readData(gte::kMac1)) >> 5;
  }
  v1_ = asWord(z);
  if (z - kFarDepth > 0) {
    return Step::Next;
  }
  const std::int32_t detailDepth = asSigned(0x200u << (detail & 31u));
  if (asSigned(texture) >= 0) {
    const std::uint32_t animations = core_.mem_r32(slots.slots + kMeshSlotsAnimation);
    core_.mem_w32(entry_ + entry::kAnimation,
                  animations + core_.mem_r32(((texture >> 24) & 0x7Cu) + animations));
  }
  core_.mem_w16(entry_ + entry::kDetailDepth,
                static_cast<std::uint16_t>(asSigned(asWord(z) - asWord(detailDepth)) >> 1));
  core_.mem_w32(entry_ + entry::kCentre, asWord(x));
  core_.mem_w32(entry_ + entry::kCentre + 4, asWord(y));
  core_.mem_w32(entry_ + entry::kCentre + 8, asWord(z));
  // The drawer loads this word into TRZ (SCUS_944.25 800445A8, SCUS_944.67 800311C8), so its
  // projections take this entry's view unit and model, and its faces' bucket: SZ summed with four
  // weights (a quad's four, a triangle's 1, 2, 1) >> (detail + 4) (80044D9C..80044DBC), one
  // bucket a quarter of that per vertex.
  const float viewScale = guest_render_globals::meshDepthScale(amount, scale);
  core_.vertexPlaces.note(
      entry_ + entry::kCentre + 8,
      asWord(z),
      {.translation = {.scale = viewScale,
                       .nearer = static_cast<float>(sortedNearer) *
                                 guest_render_globals::kDepthBinViewUnits,
                       .slot = std::ldexp(viewScale, static_cast<int>((detail + 4u) & 31u) - 2),
                       .model = entry_,
                       .carried = 1}});
  entry_ += kEntryStride;
  return entry_ == listEnd_ ? Step::End : Step::Next;
}

} // namespace

bool slotsShareLayout(Core &core,
                      const Facts &facts,
                      std::uint32_t meshIndex,
                      std::uint32_t keyframes) {
  const MeshSlots slots = meshSlots(core, facts, meshIndex, keyframes);
  if (!slots.resident()) {
    return false;
  }
  const std::optional<std::uint32_t> a = loadedSlotMesh(core, slots.slot());
  const std::optional<std::uint32_t> b = loadedSlotMesh(core, slots.slotB());
  return a && b && core.mem_r16(*a + kMeshVertexCounts) == core.mem_r16(*b + kMeshVertexCounts);
}

std::optional<keyframe_blend::Loop>
animationLoop(Core &core, const Facts &facts, std::uint32_t meshIndex, std::uint32_t animation) {
  const MeshSlots slots = meshSlots(core, facts, meshIndex, animation);
  if (!slots.resident()) {
    return std::nullopt;
  }
  const std::optional<std::uint32_t> mesh = loadedSlotMesh(core, slots.slot());
  const std::uint32_t frames = mesh ? core.mem_r8(*mesh + kMeshFrameCount) : 0u;
  if (frames == 0) {
    return std::nullopt;
  }
  return keyframe_blend::Loop{.start = 0, .end = frames};
}

std::uint32_t boundingRadius(Core &core, const Facts &facts, std::uint32_t rec) {
  const MeshSlots slots = meshSlots(
      core, facts, core.mem_r16(rec + moby_record::kMesh), core.mem_r32(rec + record::kKeyframes));
  if (!slots.resident()) {
    return 0;
  }
  const std::optional<std::uint32_t> mesh = loadedSlotMesh(core, slots.slot());
  return mesh ? static_cast<std::uint32_t>(core.mem_r8(*mesh + kMeshRadius)) << kMeshRadiusShift
              : 0u;
}

void walk(Core &core,
          const Facts &facts,
          const guest_render_globals::Globals &globals,
          const Selection &selection) {
  MobyWalk(core, facts, globals, selection).run();
}

} // namespace spyro::guest_moby
