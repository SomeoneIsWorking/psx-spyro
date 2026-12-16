#pragma once

#include "core/boot_prefix_frame_driver.h"
#include "core/follow_camera.h"
#include "core/runtime.h"
#include "crt0_boot.h"
#include "guest_code_module.h"

#include <memory>

namespace spyro {

// A title whose retail executable is its boot: crt0, then the shared boot-prefix driver.
class BootPrefixRuntime : public Runtime {
public:
  void startProgram(Core &core) final;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) final;
  // The loader streams its code modules through the stock read and then calls into them.
  void stockCdReadLanded(Core &core, const psx::cd::StockReadLanding &landing) final;
  bool sealedFrameIsCut(Core &core) const final;
  psx::state::NativeStatePort *nativeState(Core &core) const final;
  psx::present::ReplayFrame *replayFrame(Core &core) final;
  void reportRun(Core &core) const final;
  // The image's follow camera, which its shoulder poll and error step natives read.
  [[nodiscard]] virtual const FollowCameraFacts &followCamera() const = 0;

protected:
  BootPrefixRuntime(const psx::game::Crt0Image &crt0, const BootPrefixFacts &facts);
  // The image's per-field draw body as a replay section, and what moves under it.
  [[nodiscard]] virtual const DrawSection &drawSection() const = 0;
  [[nodiscard]] virtual const DrawMotionFacts &drawMotion() const = 0;
  // What the image's aim at the sun reads (render/engine_light_aim.h).
  [[nodiscard]] virtual const EngineLightFacts &light() const = 0;
  // A stock read published as code, for overrides keyed on its content.
  virtual void codeLanded(Core &core, const psx::code_module::Digest &content) {
    (void)core;
    (void)content;
  }

private:
  psx::game::Crt0Image crt0_;
  const BootPrefixFacts &facts_;
};

} // namespace spyro
