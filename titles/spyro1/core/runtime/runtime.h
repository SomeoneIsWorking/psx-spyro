#pragma once

#include "core/runtime.h"
#include "spyro1/core/debug/debug_menu.h"
#include "spyro1/core/input/input_phase.h"
#include "stock_libcd.h"
#include "stock_libgpu.h"
#include "stock_libgte.h"
#include "stock_pad_buffers.h"
#include "stock_vsync.h"

namespace spyro1 {

// Runtime owner for SCUS_942.28.
class Runtime final : public spyro::Runtime {
public:
  // The game leaves the first and the last 8 of the television's 240 lines black.
  psx::present::VisibleLines visibleLines() const override {
    return {.top = 8, .count = 224};
  }
  Runtime();

  void startProgram(Core &core) override;
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  void deliverPad(Core &core, const psx::input::PadDelivery &delivery) override;
  // PadVSync takes ID 0x73 (and 0x53) as a stick pad and reads the sticks from the receive buffer.
  bool analogPad() const override {
    return true;
  }

  std::optional<psx::gpu::PacketPoolExtent> packetPool(Core &core) const override;
  // The boot logos are uploads at the native width; no widening applies to them.
  bool guestPictureIsNativeWidth(const Game &game) const override;
  bool sealedFrameIsCut(Core &core) const override;
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  const spyro::WadWordmark &wordmark() const override;
  // The title screen with Spyro waiting under the logo; measured in a 1080-line present.
  std::optional<psx::game::PanelScene> panelScene() const override {
    return psx::game::PanelScene{.litHeight = 1005.0 / 1080.0, .settleMs = 500};
  }

  // The title overlay's Continue (frame/continue_menu.h).
  void codeLanded(Core &core, const psx::code_module::Digest &content) override;
  // Each save the save menu completes is kept as the newest copy (frame/continue_menu.h).
  bool autosaves() const override {
    return true;
  }
  std::span<const spyro::GuestOption> guestOptions() const override;
  spyro::controls::Controls controls() const override {
    return spyro::controls::spyro1();
  }
  const psx::ui::MenuSkin *menuSkin() const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool skippable(Core &core) const override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }
  // The phase pad recordings are keyed on, so a press keeps its offset into its screen (issue
  // 0116).
  std::uint64_t inputPhase(Core &core) const override;
  psx::state::NativeStatePort *nativeState(Core &core) const override;
  // Not on the pause and inventory screens: the sides of their grey picture are in no state.
  bool quickSaveReady(Core &core) const override;
  bool quickLoadReady(Core &) const override {
    return true;
  }

protected:
  std::unique_ptr<spyro::Warp> createWarp() const override;
  std::unique_ptr<spyro::TitleState> createTitleState() const override;

private:
  psx::hle::StockVSync vsync_;
  psx::hle::StockLibgpu libgpu_;
  psx::hle::StockLibgte libgte_;
  psx::cd::StockLibcd libcd_;
  psx::input::StockPadBuffers pad_;
  InputPhase inputPhase_;
  DebugMenu debugMenu_;
};

} // namespace spyro1
