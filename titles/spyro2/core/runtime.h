#pragma once

#include "core/boot_prefix_runtime.h"
#include "spyro2/core/debug_menu.h"
#include "spyro2/core/draw_section.h"
#include "stock_libcd.h"
#include "stock_libgpu.h"
#include "stock_libgte.h"
#include "stock_vsync.h"

#include <memory>

namespace spyro2 {

// Runtime owner for SCUS_944.25. Its executable runs directly; the shared owners it uses are the
// field owner, the archive transfer and the stock libraries.
class Runtime final : public spyro::BootPrefixRuntime {
public:
  Runtime();

  void registerOverrides(Game &game) override;
  const spyro::FollowCameraFacts &followCamera() const override;
  const spyro::LookViewFacts &lookView() const override;
  std::optional<psx::gpu::PacketPoolExtent> packetPool(Core &core) const override;
  const spyro::WadWordmark &wordmark() const override;
  // The title screen with Spyro waiting under the logo; measured in a 1080-line present.
  std::optional<psx::game::PanelScene> panelScene() const override {
    return psx::game::PanelScene{.litHeight = 969.0 / 1080.0, .settleMs = 500};
  }
  // The 2D font (render/text_font.h), the HUD digits and the title strings.
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  // Each save the pause menu's save menu completes is kept as the newest copy
  // (core/continue_menu.h).
  bool autosaves() const override {
    return true;
  }
  std::span<const spyro::GuestOption> guestOptions() const override;
  spyro::controls::Controls controls() const override {
    return spyro::controls::spyro2();
  }
  const psx::ui::MenuSkin *menuSkin() const override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }

protected:
  const spyro::DrawSection &drawSection() const override {
    return section_;
  }
  const spyro::DrawMotionFacts &drawMotion() const override;
  const spyro::EngineLightFacts &light() const override;
  // The boot overlay's title strings (render/title_strings.h).
  void codeLanded(Core &core, const psx::code_module::Digest &content) override;
  std::unique_ptr<spyro::TitleState> createTitleState() const override;
  std::unique_ptr<spyro::Warp> createWarp() const override;

private:
  DrawSection section_;
  psx::hle::StockVSync vsync_;
  psx::hle::StockLibgpu libgpu_;
  psx::cd::GuestInterruptLibcd libcd_;
  psx::hle::StockLibgte libgte_;
  DebugMenu debugMenu_;
};

} // namespace spyro2
