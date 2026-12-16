// newest_slot.h — which save slot of a Spyro card file was written last (G008 Continue). Each title
// keeps its slots in one card file, so the file's own write time cannot name the slot; the port
// writes the slot into the header frame's reserved bytes 0x44/0x45 (zero in retail, ignored by its
// load), so the stamp travels with the file and its CardAutosave copies.
#pragma once

#include <cstdint>
#include <optional>

class Core;

namespace spyro {

// The header frame's reserved bytes: a magic, then slot + 1.
inline constexpr std::uint32_t kNewestSlotStamp = 0x44u;
inline constexpr std::uint8_t kNewestSlotMagic = 0xC5u;

// After the title's save routine was handed slot `slot` of card file `fileName` (a guest string):
// the file's header names it newest.
void stampNewestSlot(Core &core, std::uint32_t fileName, std::uint32_t slot);

// Before the title writes a whole header frame from guest `header`: the stamp the card file holds
// now is carried into it, so the write keeps it.
void carryNewestSlot(Core &core, std::uint32_t fileName, std::uint32_t header);

// The slot the header image at guest `header` names, when its stamp is one of `slots`.
std::optional<std::uint32_t> newestSlot(Core &core, std::uint32_t header, std::uint32_t slots);

} // namespace spyro
