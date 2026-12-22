// terrain_vegetation.h — added grass on the level's lawn faces (G006, plan more-vegetation): the
// level's load files each tuft by cell, a draw builds the cells newly within its reach as one piece
// of ground cover the GPU keeps (psx::present::GroundCover) and drops those far out of it, and each
// terrain draw names the draw's camera and the cover's runs, one after the terrain of each depth
// bin it reaches (psx::gpu::HostPackets). Writes no guest memory.
#pragma once

#include "gp0_primitive_decode.h"
#include "ground_cover.h"
#include "host_packets.h"
#include "render/terrain/vegetation_ground.h"
#include "shadow_scene.h"
#include "title_settings.h"

#include <lucent/operation_meter.h>

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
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
  // The player's position, three world words (x, y, z), 0 where the title has none: the lawn parts
  // under it.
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
  // How the player was sorted in the draw under way: the nearest bin holding one of his packets,
  // and the view units his depth was brought nearer by.
  struct Player {
    std::uint32_t bin = 0;
    float nearer = 0.0f;
  };
  // The player's drawer drew him; the draw that follows draws the tufts about him again after his
  // packets, tested against his depth, so he stands among them.
  void playerDrawn(const Player &player) {
    player_ = player;
  }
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
  // A face half lawn may grow on, as the level's load reads it: its first corner and two edges
  // (vertex units, the sector packing's), the seed key of its tufts and what each of them carries.
  struct Source {
    std::array<std::int32_t, 3> a{};
    std::array<std::int32_t, 3> u{};
    std::array<std::int32_t, 3> v{};
    std::uint32_t key = 0;
    std::uint32_t colour = 0; // the face's first near colour
    std::uint32_t uv = 0;     // the face's full-bright pair: uv0 | clut << 16
    std::uint32_t page = 0;   // uv1 | tpage << 16
    Status status =
        Status::Grown; // what the face alone says: grown, a path, beside one or translucent
  };
  // Tuft `k` of source `source`.
  struct Entry {
    std::uint32_t source = 0;
    std::uint32_t k = 0;
  };
  struct Tuft {
    std::array<std::int32_t, 3> at{};
    std::uint32_t seed = 0;
  };
  // Where tuft `k` stands on its source as shares of the source's two edges, the same every run.
  static std::array<float, 2> sharesOf(const Source &source, std::uint32_t k);
  // Axis `axis` of the point at `shares` on `source` (vertex units).
  static std::int32_t
  along(const Source &source, const std::array<float, 2> &shares, std::size_t axis);
  // A tuft's place on its source and its blades' seed.
  static Tuft tuftOf(const Source &source, std::uint32_t k);
  // A tuft's blades from its seed.
  static std::array<Blade, kBladesPerTuft> bladesOf(std::uint32_t seed);
  // Whether a tuft of `source` at `at` grows, by the collision and objects read at the level's
  // load.
  [[nodiscard]] Status grounded(const Source &source, const std::array<std::int32_t, 3> &at) const;
  // Tufts are kept in cells of kCellSize vertex units: a draw reads only those within reach, and
  // the cover draws a cell's blades in each depth bin the cell spans.
  static constexpr std::int32_t kCellSize = 128;
  [[nodiscard]] std::size_t cellOf(std::int32_t x, std::int32_t z) const;
  static constexpr std::uint32_t kNoPiece = 0xFFFFFFFFu;
  // A cell's blades in the cover (a range of piece `piece`, kNoPiece until built), the box they
  // stand in and the box of their first base corners, which sort them into bins (vertex units).
  struct Cell {
    std::uint32_t piece = kNoPiece;
    psx::present::CoverCell triangles;
    std::array<float, 3> low{};
    std::array<float, 3> high{};
    std::array<float, 3> baseLow{};
    std::array<float, 3> baseHigh{};
  };
  // A piece of the cover and how many built cells still draw from it.
  struct Piece {
    std::shared_ptr<const psx::present::GroundCover> cover;
    std::uint32_t cells = 0;
    // Its blades standing whole and still, as they cast; built with the first scene they cast in.
    std::shared_ptr<const psx::present::ShadowMesh> caster;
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
  // Cell `index`'s blades appended to `cover` (the `vegetationmap` tints when `map`).
  void buildCell(std::uint32_t index,
                 psx::present::GroundCover &cover,
                 const VegetationFacts &facts,
                 bool map);
  // Cell `index` no longer drawn: its piece is dropped with its last cell.
  void dropCell(std::uint32_t index);
  // The built pieces' blades added to the current shadow scene, once a scene.
  void castShadows(Core &core);
  // Every built cell dropped and the texture groups forgotten, for a new level or map.
  void dropCells();
  // How far cell (cx, cz)'s blades can lie from `eye` across the ground, at the least (vertex
  // units).
  [[nodiscard]] float
  cellGap(std::int32_t cx, std::int32_t cz, const std::array<float, 3> &eye, float spill) const;

  // The perf meter's operations: a level's placement and a draw's new cells.
  std::optional<lucent::perf::OperationMeter::Operation> placeWork_;
  lucent::perf::OperationMeter::Operation buildWork_ = 0;
  std::uint32_t placedLevel_ = 0xFFFFFFFFu;
  std::uint32_t placedTable_ = 0;
  bool placedMap_ = false;
  std::vector<Source> sources_;
  std::vector<Entry> entries_; // in cell order
  // Cell c holds entries_[cellStart_[c] .. cellStart_[c + 1]); cells run over x then z from the
  // origin.
  std::vector<std::uint32_t> cellStart_;
  std::int32_t originX_ = 0;
  std::int32_t originZ_ = 0;
  std::int32_t cellsX_ = 0;
  std::int32_t cellsZ_ = 0;
  // What placement drops a tuft on, read at the level's load: the collision, and the level's
  // objects with their radii (world units) and the blades' reach past them.
  struct Object {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
    double radius = 0.0;
  };
  std::optional<VegetationGround> ground_;
  std::vector<Object> objects_;
  double objectReach_ = 0.0;
  std::vector<Cell> cells_; // by cellOf
  std::vector<std::uint32_t> builtCells_;
  std::vector<Piece> pieces_;
  std::vector<std::uint32_t> freePieces_;
  std::optional<std::uint32_t> castScene_;
  std::vector<Group> groups_;
  // Each piece's index in the last draw's view, kNoPiece where it names none.
  std::vector<std::uint32_t> viewPiece_;
  std::vector<std::shared_ptr<const psx::present::GroundCover>> viewCovers_;
  // The last draw's view, its runs in walk order (farthest bin first), and its cells by depth.
  std::uint32_t view_ = 0;
  std::vector<Run> runs_;
  struct Seen {
    std::uint32_t cell = 0;
    float near = 0.0f;
    float far = 0.0f;
    std::array<float, 4> bound{};
    bool aboutPlayer = false;
  };
  std::vector<Seen> seen_;
  std::optional<Player> player_;
  std::vector<psx::present::CoverCell> viewCells_;
  // Where the player has stood lately, newest last, each with the display field it was sampled in.
  struct Foot {
    std::array<float, 3> at{};
    std::uint64_t field = 0;
  };
  std::vector<Foot> trail_;
  static std::array<float, 3> playerAt(Core &core, const VegetationFacts &facts);
  // The motion the draw hands the cover: the sway's phase and amplitude, the bend's numbers, the
  // trail as feet.
  void move(Core &core, const VegetationFacts &facts, psx::present::CoverView &view);
  // The tile mean colours of the texture records seen, by record.
  std::unordered_map<std::uint32_t, std::array<float, 3>> tileColours_;
};

} // namespace spyro::guest_terrain
