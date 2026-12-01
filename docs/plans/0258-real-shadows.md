# 0258 — Real shadows

User, 2026-12-02 (Fedora): "Also want real shadows for Spyro and less wobbling for Spyro", after asking for sun, clouds
and real shadows in Tomba! 2 (psx-tomba plan 0069). Spyro 1, 2 and 3.

## Design

Under a setting (default off), each level's 3D geometry casts shadows from the level's light onto itself: Spyro, the
mobys, the terrain's hills and buildings shade the ground and walls, moving with them. It is the same psxport shadow
pass as psx-tomba plan 0069 (casters and receivers from the record's vertex places and view depth, a depth map from
the light, receivers shaded against it, replayed in-betweens included), switched on by the title with its light
direction.

- **The light.** Each level's direction comes from the guest: the light the level's moby shading uses where it has
  one, RE'd per title into the decomp's symbol map; a level without one is recorded and gets a direction from its sky.
- **Which draws.** Draw sites say what casts and receives; the skybox, HUD, sprites, particles and the guest's own
  blob shadow under Spyro and the mobys (hidden where a real shadow replaces it) do not cast.
- **Off screen.** Only what the guest draws this frame casts; where a missing caster shows, the plan records it.

## Proof

One level per title, on and off: shadows fall away from the light, follow Spyro and moving mobys across consecutive
presents, nothing else changes; off is unchanged. Cost against the off run (`perf-units`).
