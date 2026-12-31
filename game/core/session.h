#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include "core/archive_transfer.h"
#include "core/continue_row.h"
#include "core/debug/warp.h"
#include "core/field_owner.h"
#include "core/stick_camera.h"
#include "emit_memory.h"
#include "game_runtime.h"
#include "image_identity.h"
#include "render/packet_layers.h"
#include "render/terrain/terrain_casters.h"
#include "render/terrain/terrain_vegetation.h"
#include "ui/game_options.h"

class Core;

namespace spyro {

// Per-Core state that one title's natives own.
class TitleState {
public:
  virtual ~TitleState() = default;
};

// The per-Core state of every Spyro title, created with each Game by Runtime::createSession.
class Session final : public psx::game::TitleSessionState {
public:
  ArchiveTransfer archiveTransfer{};
  // The selected title's field owner, published by its frame driver. Non-owning: the driver
  // holds it and is installed before the first host turn can arrive.
  FieldOwner *fieldOwner = nullptr;
  // The title's `warp` request, applied by its frame driver.
  std::unique_ptr<Warp> warp;
  std::unique_ptr<TitleState> titleState;
  // The title's own options (Runtime::guestOptions).
  std::span<const GuestOption> guestOptions;
  // The right-stick camera's hold after the stick lets go.
  StickHold stickHold;
  // The frame's crop widescreen UI and 2D font glyphs, named by the title's linkers.
  PacketLayers layers;
  // Added grass (G006): placed per level, built by the terrain drawer, linked at the flatten.
  guest_terrain::Vegetation vegetation;
  // The level's terrain in the shadow scene, placed at the flatten.
  guest_terrain::TerrainCasters terrainCasters;
  // Continue (G008): the save-select menu's added row and the debug save request.
  ContinueState continueMenu;
};

// The session of the Game `core` belongs to; a native override reaches it from its Core alone.
Session &session(Core &core);
const Session &session(const Core &core);

} // namespace spyro
