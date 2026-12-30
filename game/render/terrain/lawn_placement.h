// lawn_placement.h — where a level's added grass stands (G006, plan more-vegetation): its near
// faces, their textures and colours, the collision and the objects read at the level's load, then
// the tufts stood on them, once and off the game's thread. Writes no guest memory.
#pragma once

#include "ground_cover.h"
#include "render/terrain/near_sector.h"
#include "render/terrain/vegetation_ground.h"
#include "shadow_scene.h"

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <vector>

class Core;

namespace spyro::guest_terrain {

// One level's reviewed table: the texture records whose faces grow, and the path records nothing
// grows beside. Each title's table names the crop (tools/vegetation_listing.py) judged per record.
struct VegetationLevel {
  std::uint32_t level = 0;
  std::span<const std::uint8_t> grows;
  std::span<const std::uint8_t> paths;
};

// Where one image keeps what placement reads: the level word, the near sector table and the
// texture records, and how its sector vertices and polygons are packed.
struct VegetationFacts {
  std::uint32_t levelId = 0;
  std::uint32_t sectorTable = 0; // word holding the sector table; the count word follows it
  std::uint32_t textureTable = 0;
  std::uint32_t recordSize = 0;
  std::uint32_t fullBright = 0;  // the undarkened (uv, page) pair's offset in a record
  std::uint32_t heightShift = 0; // a vertex's height: (word << shift) & mask
  std::uint32_t heightMask = 0;
  bool textureByte = false; // the texture is the links byte (Spyro 1), not the draw word's low bits
  // A tall blade's height in vertex units: about a third of Spyro standing, as the title draws him.
  std::uint32_t bladeHeight = 0;
  // The view depth from which the ground is wholly its far colour and its low-detail mesh takes
  // over: a word holding four times it, or `fadeEnd` itself; and the view units that mesh is sorted
  // behind where it lies.
  std::uint32_t fadeEndWord = 0;
  std::uint32_t fadeEnd = 0;
  float farBack = 0.0f;
  FarPacking farMesh;
  VegetationGroundFacts ground;
  // The player's position, three world words (x, y, z), 0 where the title has none: the lawn parts
  // under it.
  std::uint32_t player = 0;
  // The level's objects nothing grows at: the word holding the first 0x58-byte record (flag byte
  // +0x48 negative skipped, -1 after the last), and each one's radius in view units, 0 for one that
  // grass may stand about. None where the title names none.
  std::uint32_t objects = 0;
  std::uint32_t (*objectRadius)(Core &core, std::uint32_t record) = nullptr;
  std::span<const VegetationLevel> levels;
};

// Why a tuft grows or not; the `vegetationmap` debug channel stands every tuft tinted by it.
enum class LawnStatus : std::uint8_t {
  Grown,
  Bare, // the collision lies far under it: a tree canopy sharing the lawn texture
  Path,
  Translucent,
  Water,
  Special,
  Object,
  Count
};

// The tufts of one square of the level, a range of the table, and the sphere their blades stand in
// (vertex units).
struct LawnPatch {
  std::uint32_t first = 0;
  std::uint32_t count = 0;
  std::array<float, 3> centre{};
  float radius = 0.0f;
};

// Tufts [first, first + count), whole patches, as they cast shadows once near the camera.
struct LawnCaster {
  std::uint32_t first = 0;
  std::uint32_t count = 0;
  std::array<float, 3> centre{};
  std::shared_ptr<const psx::present::ShadowMesh> mesh;
};

// A level's lawn as it stands; no cover where nothing grows.
struct Lawn {
  float unit = 1.0f; // its scale (psx::present::CoverView::unit)
  std::shared_ptr<const psx::present::GroundCover> cover;
  std::vector<LawnPatch> patches;
  std::vector<LawnCaster> casters;
  std::array<std::uint32_t, static_cast<std::size_t>(LawnStatus::Count)> census{};
};

// The blades of `caster` as they cast: a few a tuft, wide enough to shade for the rest.
[[nodiscard]] std::shared_ptr<const psx::present::ShadowMesh> castingMesh(const Lawn &lawn,
                                                                          const LawnCaster &caster);

class LawnPlacement {
public:
  // Reads all placement needs of the level (`map`: for the debug tints).
  LawnPlacement(Core &core, const VegetationFacts &facts, const VegetationLevel &level, bool map);
  // The lawn stood on it: touches nothing of the game, so any thread may run it. Called once.
  [[nodiscard]] Lawn stand();

private:
  using Colour = std::array<float, 3>;
  using Square = std::array<float, 2>;
  // A texture record's full-bright 32x32 tile in blocks of 8x8 texels: each block's mean colour, 5
  // bits a channel over its opaque texels, none where most of it is see-through.
  static constexpr std::uint32_t kBlocks = 4;
  using Tile = std::array<std::optional<Colour>, std::size_t{kBlocks} * kBlocks>;
  // An object nothing grows at: its place and radius, world units.
  struct Object {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
    double radius = 0.0;
  };
  // A near face lawn may grow on, its corners in order around it, on sector `sector`.
  struct Face {
    std::size_t corners = 0; // 3 or 4
    std::array<SectorVertex, 4> corner{};
    std::array<Square, 4> square{}; // where they lie on the texture's square
    std::array<Colour, 4> near{};
    std::array<Colour, 4> far{};
    const Tile *tile = nullptr;
    std::size_t sector = 0;
    bool path = false;
    bool translucent = false;
  };
  // A point of a face: its corners' shares there, and how the ground climbs along x and z.
  struct FacePoint {
    std::array<float, 4> shares{};
    std::array<float, 2> slope{};
  };
  // The low-detail mesh over a point: how much higher it lies, and its colour there.
  struct FarGround {
    float lift = 0.0f;
    Colour colour{};
  };
  // A tuft on the lattice: one tuft stands near each point of a square lattice over the ground, so
  // the lawn is as dense whatever its faces' sizes.
  struct Stood {
    std::int32_t cellX = 0;
    std::int32_t cellZ = 0;
    std::int32_t next = -1; // another on the same lattice point: lawn over lawn
    psx::present::CoverTuft tuft;
  };

  void readObjects(Core &core, const VegetationFacts &facts);
  void spanLattice(const std::vector<NearSector> &sectors);
  [[nodiscard]] static Tile
  tileOf(std::span<const std::uint16_t> vram, std::uint32_t uv, std::uint32_t page);
  [[nodiscard]] static std::optional<FacePoint> pointAt(const Face &face, float x, float z);
  [[nodiscard]] static std::optional<FarGround> farGround(
      const std::vector<const FarTriangle *> &mesh, const std::array<float, 3> &at, float near);
  void standOn(const Face &face);
  // Tufts by the lawn's rim stand lower and closer, so no blade hangs over a path or a drop.
  void trimRim();
  [[nodiscard]] Lawn filed();
  [[nodiscard]] LawnStatus statusAt(const Face &face,
                                    const std::array<float, 3> &at,
                                    const std::vector<const Object *> &near) const;
  [[nodiscard]] bool lawnBeside(const Stood &from, std::int32_t dx, std::int32_t dz) const;
  [[nodiscard]] std::int32_t cellOf(std::int32_t v) const;
  // Lattice point (x, z)'s place in `lattice_`, which keeps two points clear around the level.
  [[nodiscard]] std::size_t keyOf(std::int32_t x, std::int32_t z) const {
    return static_cast<std::size_t>(z - firstZ_) * static_cast<std::size_t>(cellsX_) +
           static_cast<std::size_t>(x - firstX_);
  }

  VegetationGround ground_;
  float scale_;
  float spacing_;
  bool map_;
  std::vector<Object> objects_;
  std::map<std::uint32_t, Tile> tiles_;             // by texture record
  std::vector<std::vector<FarTriangle>> farMeshes_; // by sector
  std::vector<Face> faces_;
  std::vector<Stood> stood_;
  std::vector<std::int32_t> lattice_; // a point's last tuft, -1 none
  std::int32_t firstX_ = 0;
  std::int32_t firstZ_ = 0;
  std::int32_t cellsX_ = 0;
  std::array<std::uint32_t, static_cast<std::size_t>(LawnStatus::Count)> census_{};
};

} // namespace spyro::guest_terrain
