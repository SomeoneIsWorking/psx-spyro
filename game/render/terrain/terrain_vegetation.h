// terrain_vegetation.h — added grass on the terrain faces a level's table marks (G006, plan
// more-vegetation): placed once per level from the near sectors as ground cover the GPU keeps
// (psx::present::GroundCover), and each terrain draw names the draw's camera and the cover's runs,
// one after the terrain of each depth bin it reaches (psx::gpu::HostPackets). Writes no guest
// memory.
#pragma once

#include "gp0_primitive_decode.h"
#include "ground_cover.h"
#include "host_packets.h"
#include "render/terrain/vegetation_ground.h"
#include "title_settings.h"

#include <array>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

class Core;

namespace spyro::guest_terrain {

struct TerrainFrame;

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
  // A blade's middle height in vertex units: about a third of Spyro standing, as the title draws
  // him.
  std::uint32_t bladeHeight = 0;
  VegetationGroundFacts ground;
  // The player's position, three world words (x, y, z), 0 where the title has none: the lawn parts under it.
  std::uint32_t player = 0;
  // The level's objects: the word holding its first 0x58-byte record (flag byte +0x48 negative
  // skipped, -1 after the last; Spyro 1's actor mode byte reads the same), and each one's bounding
  // radius in view units as its walk culls by, 0 for none. Nothing grows inside it at the level's
  // start.
  std::uint32_t objects = 0;
  std::uint32_t (*objectRadius)(Core &core, std::uint32_t record) = nullptr;
  std::span<const VegetationLevel> levels;
};

// The settings row: Off / On, off by default.
const psx::game::TitleIntSetting &moreVegetationSetting();

class Vegetation {
public:
  // The terrain drawer drew `frame`: tufts near its camera built for the bins they sort into.
  void draw(TerrainFrame &frame, const VegetationFacts &facts);
  // The flatten returned `root`, the chain the walk draws: each built tuft goes after its bin's
  // last terrain packet.
  void link(Core &core, std::uint32_t root);

private:
  // Why a tuft grows or not; the `vegetationmap` debug channel draws every tuft tinted by it.
  enum class Status : std::uint8_t {
    Grown,
    Bare, // no collision under it: not ground, such as a tree canopy sharing the lawn texture
    Path,
    BesidePath,
    Translucent,
    Water,
    Special,
    Steep,
    Object,
    Count
  };
  // The map's tint by status, a blade's modulation colour (0x80 the texel as is): grown green,
  // no collision white, path yellow, beside a path orange, translucent cyan, water blue,
  // special magenta, steep red, at an object dark grey.
  static constexpr std::array<std::uint32_t, static_cast<std::size_t>(Status::Count)> kMapTints{
      0x10FF10u,
      0xFFFFFFu,
      0x00E0FFu,
      0x0080FFu,
      0xFFFF00u,
      0xFF4020u,
      0xFF00FFu,
      0x1010FFu,
      0x303030u};
  static constexpr std::size_t kBladesPerTuft = 6;
  // A blade's shape, fixed by its tuft's seed: its heading, lean and height share, and the texel
  // column it is cut from.
  struct Blade {
    float cos = 0.0f;
    float sin = 0.0f;
    float lean = 0.0f;
    float height = 0.0f;
    std::uint32_t column = 0;
  };
  struct Tuft {
    std::int32_t x = 0; // vertex units, the sector packing's
    std::int32_t y = 0;
    std::int32_t z = 0;
    std::array<Blade, kBladesPerTuft> blades{};
    std::uint32_t colour = 0; // the face's first near colour
    std::uint32_t uv = 0;     // the face's full-bright pair: uv0 | clut << 16
    std::uint32_t page = 0;   // uv1 | tpage << 16
    Status status = Status::Grown;
  };
  // A tuft's blades from its seed.
  static std::array<Blade, kBladesPerTuft> bladesOf(std::uint32_t seed);
  // Tufts are kept in cells of kCellSize vertex units: a draw reads only those within reach, and
  // the cover draws a cell's blades in each depth bin the cell spans.
  static constexpr std::int32_t kCellSize = 128;
  [[nodiscard]] std::size_t cellOf(std::int32_t x, std::int32_t z) const;
  // A cell's blades in the cover, the box they stand in and the box of their first base corners,
  // which sort them into bins (vertex units).
  struct Cell {
    psx::present::CoverCell triangles;
    std::array<float, 3> low{};
    std::array<float, 3> high{};
    std::array<float, 3> baseLow{};
    std::array<float, 3> baseHigh{};
  };
  // A texture group's page and CLUT, and the texels its blades span.
  struct Group {
    std::uint32_t clut = 0;
    std::uint32_t page = 0;
    std::uint32_t uLow = 0xFF;
    std::uint32_t uHigh = 0;
    std::uint32_t vLow = 0xFF;
    std::uint32_t vHigh = 0;
  };
  // A cover run and the bin anchor it is drawn after.
  struct Run {
    std::uint32_t anchor = 0;
    psx::present::CoverRun run;
  };

  void place(Core &core, const VegetationFacts &facts, const VegetationLevel &level);
  // The cover of the placed tufts (the `vegetationmap` tints when `map`), grouped by cell.
  void build(const VegetationFacts &facts, bool map);

  std::uint32_t placedLevel_ = 0xFFFFFFFFu;
  std::uint32_t placedTable_ = 0;
  bool placedMap_ = false;
  std::vector<Tuft> tufts_; // in cell order
  // Cell c holds tufts_[cellStart_[c] .. cellStart_[c + 1]); cells run over x then z from the
  // origin.
  std::vector<std::uint32_t> cellStart_;
  std::int32_t originX_ = 0;
  std::int32_t originZ_ = 0;
  std::int32_t cellsX_ = 0;
  std::int32_t cellsZ_ = 0;
  std::shared_ptr<const psx::present::GroundCover> cover_;
  std::vector<Cell> cells_; // by cellOf
  std::vector<Group> groups_;
  // The last draw's view, its runs in walk order (farthest bin first), and its cells by depth.
  std::uint32_t view_ = 0;
  std::vector<Run> runs_;
  struct Seen {
    std::uint32_t cell = 0;
    float near = 0.0f;
    float far = 0.0f;
    std::array<float, 4> bound{};
  };
  std::vector<Seen> seen_;
  std::vector<psx::present::CoverCell> viewCells_;
  // Where the player has stood lately, newest last, each with the display field it was sampled in.
  struct Foot {
    std::array<float, 3> at{};
    std::uint64_t field = 0;
  };
  std::vector<Foot> trail_;
  // The motion the draw hands the cover: the sway's phase and amplitude, the bend's numbers, the trail as feet.
  void move(Core &core, const VegetationFacts &facts, psx::present::CoverView &view);
  // The tile mean colours of the texture records seen, by record.
  std::unordered_map<std::uint32_t, std::array<float, 3>> tileColours_;
};

} // namespace spyro::guest_terrain
