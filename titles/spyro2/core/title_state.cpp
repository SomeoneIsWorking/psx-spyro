#include "spyro2/core/title_state.h"

namespace spyro2 {

TitleState &titleState(Core &core) {
  return static_cast<TitleState &>(*spyro::session(core).titleState);
}

} // namespace spyro2
