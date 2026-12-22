// single_card.h — the port keeps one card file, which every card port reaches. While a title's
// front end or save menu runs, its probe of the second port finds no card, as on a console with a
// card in the first slot only, so no screen asks which one to use. Reads and writes are left alone:
// a session that already names the second port keeps working.
#pragma once

#include <cstdint>

class Core;

namespace spyro {

// The title's libmcrd: MemCardSync(mode, *command, *result) and the word that holds the port of the
// last probe.
struct CardLibrary {
  std::uint32_t sync = 0;
  std::uint32_t probedPort = 0;
};

// The override of `library.sync`.
void syncSingleCard(Core &core, const CardLibrary &library);

// The span of a title update that sees one card.
class SingleCardScope {
public:
  explicit SingleCardScope(Core &core);
  ~SingleCardScope();
  SingleCardScope(const SingleCardScope &) = delete;
  SingleCardScope &operator=(const SingleCardScope &) = delete;

private:
  Core &core_;
};

} // namespace spyro
