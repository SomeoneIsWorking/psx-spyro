// title_state.h — Spyro 2's per-Core state its natives own.
#pragma once

#include "core/session.h"
#include "spyro2/render/hud_anchor.h"

class Core;

namespace spyro2 {

class TitleState final : public spyro::TitleState {
public:
  hud_anchor::PassState hud;
};

TitleState &titleState(Core &core);

} // namespace spyro2
