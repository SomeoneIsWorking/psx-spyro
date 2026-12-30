// render_facts.h — SCUS_944.67's addresses for the render routines it shares with SCUS_944.25
// (game/render/), each read at the instruction its comment names, and the overrides that bind them.
#pragma once

#include "core/draw_motion.h"
#include "render/engine_light_aim.h"
#include "render/engine_render_overrides.h"
#include "render/text_font.h"
#include "spyro3/render/hud_anchor.h"
#include "spyro3/render/intro_card_facts.h"
#include "spyro3/render/vegetation_table.h"

#include <array>
#include <cstdint>

namespace spyro3 {

// The guest globals both routines share.
//
//   80071540  the register save area. The walk's prologue at 80030478..800304AC is word-for-word
//             the Spyro 2 prologue at 80043858..8004388C -- `sw $s0..$s7, $gp, $sp, $fp, $ra` at
//             0x20..0x2C -- with the base `lui $at,0x8007 ; addiu $at,$at,0x1540`. The terrain
//             drawer's prologue spills the same twelve words to the same base.
//   8006C668  the frame's scratch block end: the walk reads it at 800304B8 and derives every list
//             base from it; the drawer derives its sector-list base from it at 800223B8.
//   8006C664  next free primitive packet, written by the drawer's exit.
//   8006C634  the ordering table, whose 8-byte depth bins both routines link into.
//   8006C7D4  the far-shade watermark, lowered only by the walk.
//   8006DFF8  the camera rotation, five RT words: the walk's own `lui $t9,0x8007 ; addiu
//             $t9,$t9,-0x2008` at 80030514..80030518.
//   8006E020  the camera position x, y, z.
//   80072330  one visibility byte per terrain sector, written by the classification pass and read
//             by the walk for each moby's group byte.
//   8006E03C  three signed 16-bit camera angles, which FUN_8004F6C4 (called first by the per-field
//             body 0x8001E638) turns into the rotations at 8006E00C and 8006DFF8.
inline constexpr spyro::guest_render_globals::Globals kRenderGlobals{
    .registerSaveArea = 0x80071540u,
    .scratchBaseWord = 0x8006C668u,
    .primitiveCursor = 0x8006C664u,
    .orderingTable = 0x8006C634u,
    .orderingTableMark = 0x8006C7D4u,
    .overlayPair = 0x8006C638u, // 8002AAE0, beside the table word as in SCUS_944.25
    .cameraRotation = 0x8006DFF8u,
    .cameraPosition = 0x8006E020u,
    .cameraAngles = 0x8006E03Cu,
    // 800658A0: the sine table 0x8004E9E4 indexes; 0x8004EA2C reads its cosine a quarter turn on.
    .cameraSineTable = 0x800658A0u,
    .visibilityGroups = 0x80072330u,
};

// The terrain drawer, 0x80022378.
//
//   800223C8  jal 0x8002D0D8      the drawer's only call out of its own body
//   800223D8  sw  $v0, ...        its v0 lands in the visible-sector count word 0x8006D078
//   800223B8  the scratch-list base: [0x8006C668] - 0x3000
//
// Its caller is FUN_8001EC24 (0x8001EC24), which is the structural twin of Spyro 2's FUN_8004C4FC:
// each clears the same 0x1C00 scratch block and then calls its drawer, and neither has any other
// call.
// The moby visibility walk, 0x80030478.
//
//   800304C0  the level's moby array, at 0x8006C550; the records are 0x58 bytes and the walk starts
//             at the LAST one (`addi $ra,$ra,-0x58` at 8003053C).
//   800304CC  the drawer parameter parked in VZ1, at 0x8006C5DC.
//   80030508  the per-mesh slot array table, at 0x8006EE2C.
//   80030B2C  frame B's share per keyframe progress byte, at 0x80066530.
//   80030CF0  v0 on return is 0x8006E388 (`lui $v0,0x8007 ; addiu $v0,$v0,-0x1c78`); 80030CF8
//             stores the close-list cursor at 0x8006E390, eight bytes past it.
//   800307BC  the sine table, at 0x800658A0; the cosine table is the same table a quarter turn on,
//             at 0x80065920, which is what this image states.
inline constexpr spyro::guest_moby::Facts kMobyFacts{
    .entry = 0x80030478u,
    .overrideName = "spyro3-moby-visibility",
    .firstRecordWord = 0x8006C550u,
    .drawerParameter = 0x8006C5DCu,
    .meshSlotTable = 0x8006EE2Cu,
    .keyframeBlend = 0x80066530u,
    .closeCursorHome = 0x8006E390u,
    .exitV0 = 0x8006E388u,
};

inline constexpr spyro::guest_terrain::Facts kTerrainFacts{
    .entry = 0x80022378u,
    .overrideName = "spyro3-terrain-drawer",
    .visibilityCallSite = 0x800223C8u,
    .sectorVisibility = 0x8002D0D8u,
    .visibleSectorCount = 0x8006D078u,
    .scratchListsBelowEnd = 0x3000u,
    .fogColour = 0x8006D07Cu,     // RFC, GFC, BFC words
    .foggedColours = 0x8006E588u, // the faded copy of a sector's colours
    // The geometry init states SetGeomOffset(0x100, 0x78) for the 512-dot display mode, the same
    // pair Spyro 2 states, so the guest's authored view is 512 columns wide.
    .nativeWidth = 512,
    // The outcode tests' `lui 0xD` and `lui 0xE4`: rows 13 and 228.
    .vertical = {.top = 0x000D0000u, .bottom = 0x00E40000u},
    // The passes' own tables. Each Spyro 2 address is the one its use in game/render/
    // guest_terrain_*.cpp names, and each Spyro 3 address was read out of THIS image at the
    // offset-aligned counterpart instruction -- which is exact rather than inferred, because the
    // two drawers are instruction-identical, so instruction N of one is instruction N of the other.
    // The static data region moves by a constant +0x3CC8 between the two images, which every one of
    // these sites confirms and which is why no address below was derived by arithmetic alone.
    .classify =
        {
            .sectorTable = 0x8006D048u,  // 80023140
            .sectorCount = 0x8006D04Cu,  // 80023144
            .viewRotation = 0x8006E00Cu, // 800223A8: five RT words, camera-relative
            .animation =
                {
                    .tables = {0x8006E364u, 0x8006E36Cu, 0x8006E374u, 0x8006E37Cu},
                    .vectorFlags = {0x2000u, 0x4000u},
                    .definitionOffsetsTarget = true,
                },
        },
    .detail =
        {
            .textureTable = 0x8006D068u, // 80022D64
            .fogLevel = 0x8006E038u,     // 80022978: IR0 for the fog fade, 0 = none
        },
    .far =
        {
            .farDepth = 0x8006D074u, // 800272E0
        },
    .coarse =
        {
            .quadCells = 0x80065C28u,          // 80024BFC
            .quadCracks = 0x80065C78u,         // 80024AB4
            .pageRemaps = 0x80065D08u,         // 80024D28
            .triangleCracks = 0x80065DA8u,     // 8002514C
            .triangleCells = 0x80065D58u,      // 80025294
            .triangleSubTexture = 0x80065F58u, // 800252A0
            .triangleUvs = 0x80066028u,        // 800252A8
        },
    .fine =
        {
            .quadPieces = 0x80065C38u,     // 80025F20
            .quadCracks = 0x80065CA8u,     // 80025DCC
            .innerPoints = 0x80065D48u,    // 80025CD8
            .pageRemaps = 0x80065D08u,     // 80025FE8, the same table the coarse pass uses
            .trianglePieces = 0x80065D68u, // 80026A0C
            .triangleCracks = 0x80065E38u, // 800268B8
            .pieceTexture = 0x80065F68u,   // 80026A18
            .pieceShift = 0x80065FA8u,     // 80026A88
            .triangleUvs = 0x80066128u,    // 80026A20
        },
    .resplit =
        {
            .queue = 0x2400u,              // the coarse split list, already walked
            .trianglePieces = 0x80066228u, // 80027138
            .quadPieces = 0x80066244u,     // 80026F6C
        },
    // Placement reads the sectors and records the detail pass reads; the level is the level
    // FUN_800584BC stores.
    .vegetation =
        {
            .levelId = 0x8006C5BCu,
            .sectorTable = 0x8006D048u,
            .textureTable = 0x8006D068u,
            .recordSize = 48,
            .fullBright = 8,
            .heightShift = 3,
            .heightMask = 0x1FFCu,
            .textureByte = false,
            .bladeHeight = 90,
            .fadeEnd = 0x1F00,  // the detail pass's, where the far meshes take over
            .farBack = 1536.0f, // the far pass's 0x30 bins
            .farMesh = {.heightDoubled = true, .indexTop = 31, .indexBits = 7},
            // The world block's +0x28 (the hit publish reads it there).
            .ground =
                {
                    .header = 0x8006D048u + 0x28u,
                    .triangles = 0x14,  // 0x8004F5F4
                    .waterBit = 0x4000, // 0x80018FF0
                },
            .player = 0x80070328u, // FUN_8003CDA0's
            .levels = kVegetationLevels,
        },
};

// What the draw body's replay moves (core/draw_motion.h).
//
//   8003CDE8  the Spyro drawer FUN_8003CDA0's base 0x80070328, laid out as SCUS_944.25's 0x80069FF0
//   8002D9BC  the shadow drawer reads its position at 0x8006FBAC and angles at 0x8006FBB8
//   8002D2C4  draws Spyro's flame breath at 0x8007179C while byte 0x80071834 is set (lit by
//             800451C4)
//   8001E460  the dispatcher draws the fades 0x8006C598, 0x8006C7C0 and the red flash 0x8006C6D4,
//             which it lowers by 0x20 per draw; 8004B324 sets the flash to 0xFF at once, and the
//             subtractive fade ramps 0x10 a tick both ways (80053374, 800144B4)
// The HUD widgets FUN_800285A4 steps (0x80028700..0x80028988): eight of 0x54 bytes from 0x80067248,
// direction flags +0x18, slide +0x3F stepped by the field delta 0x8006C648 (0x80028830,
// 0x800288F0).
inline constexpr spyro::HudSlots kHudSlots{
    .firstSlot = 0x80067248u,
    .slotBytes = 0x54u,
    .slotCount = 8u,
    .stateOffset = 0x18u,
    .slideOffset = 0x3Fu,
    .slideIsByte = true,
};

// 0x8001EDEC, the sky-object drawer: per object, index 0xF8($sp) (8001F588), it stores
// (sine 0x80065920[(tick 0x8006C644 * 4 + index * 0x40) & 0xFF] >> 4) + 0xE00 into both halves of
// 0x8006EDA0 (8001F54C..8001F5F0), then calls 0x8001C8C8 (8001FA34, its only caller), which loads
// that block into the GTE.
inline constexpr spyro::SkyWaveFacts kSkyWave{
    .consumer = 0x8001C8C8u,
    .objectSlot = 0xF8u,
    .tick = 0x8006C644u,
    .sine = 0x80065920u,
    .wave = 0x8006EDA0u,
    .step = 4u,
    .objectStep = 0x40u,
    .base = 0xE00,
};

// The credits overlay's letters: its update 0x80074BA0 moves them, its draw 0x80076118 copies them
// into the moby array; game state 10 is the credits'.
inline constexpr spyro::CreditLetterFacts kCreditLetters{
    .pool = 0x8006C5F0u, .gameState = 0x8006E344u, .credits = 10u};

inline constexpr spyro::DrawMotionFacts kDrawMotion{
    .cameraAngles = kRenderGlobals.cameraAngles,
    .cameraPosition = kRenderGlobals.cameraPosition,
    .spyro = 0x80070328u,
    .shadow = 0x8006FBACu,
    .flame = 0x8007179Cu,
    .moby = &kMobyFacts,
    .effects =
        {
            .sprites = 0x8006E1F4u,   // 8002ECCC
            .glows = 0x8006DEF8u,     // 8002F0CC
            .beams = 0x80072430u,     // 8002F5EC
            .trails = 0x80070610u,    // 8002FB6C
            .trailBytes = 0x6Cu,      // 8002FB78
            .trailHead = 0x64u,       // 8002FB84: 16 points
            .meshes = 0x80070260u,    // 8001E4D8
            .particles = 0x8006C554u, // 8003AAE8
            .allocator = 0x80056434u,
        },
    .fades = {{{"subtractive fade", 0x8006C598u},
               {"additive fade", 0x8006C7C0u},
               {"red flash", 0x8006C6D4u, {0x00u, psx::present::Motion::Countdown}}}},
    .fadeCount = 3,
    .hudSlide = &kHudSlots,
    .skyWave = &kSkyWave,
    .creditLetters = &kCreditLetters,
};

// The flatten, FUN_8004E664: FUN_8001B2A8's body over this image's table (8006C634) and mark
// (8006C7D4), plus the chain's tail stored at 8006C6B0. The draw 0x8001E638 calls it once per frame
// (8001EB74, or 8001E994 / 8001EAC0 in states 4 and 0xD); FUN_80020168 calls it at 80020290.
inline constexpr std::uint32_t kFlatten = 0x8004E664u;

// States 4 and 0xD then link a second pass into the emptied bins (state 4 the moby walk 0x80030478
// and 0x80031124, state 0xD 0x8003CDA0), flatten it again and chain it after the first through
// 8006C6B0. Its packets are drawn after the whole first chain, not in their bins' place, so these
// two calls give the first table nothing.
inline constexpr std::array<std::uint32_t, 2> kSecondPassFlattenReturns = {0x8001EA40u,
                                                                           0x8001EB4Cu};

// The game state's step word: the level load's and the loading screen's sub-state.
inline constexpr std::uint32_t kGameSubState = 0x8006FBC8u;

// The letterbox FUN_8001FF44, the dispatcher's last call (8001E5F0, its only site): steps
// 0x8006C64C toward 12 while 0x8006C74C is set and toward 0 after, bars down from row 0xC and up
// from 0xE4.
inline constexpr spyro::screen_overlays::LetterboxFacts kCinematicLetterbox{
    .entry = 0x8001FF44u,
    .overrideName = "spyro3-field-letterbox",
    .height = 0x8006C64Cu,
    .primitiveCursor = kRenderGlobals.primitiveCursor,
    .top = 0xC,
    .bottom = 0xE4,
    .rowPerDraw = true,
};

// The sky drawer, 0x8001C368: its `jal` to the visibility leaf at 0x8001C3A0, and the sky's sector
// count and table at 0x8006E334.
inline constexpr spyro::guest_sky::Facts kSkyFacts{
    .entry = 0x8001C368u,
    .overrideName = "spyro3-sky-drawer",
    .visibilityCallSite = 0x8001C3A0u,
    .sectors = 0x8006E334u,
};

// Spyro's drawer, 0x8003CDA0: SCUS_944.25's 0x80041DBC over the record 0x80070328, the bias byte
// +0x1E read at 8003D14C, the reflection called first by 0x8001EC5C while +0x2C is set. State 0xD
// draws him in the second pass instead (8001EB34), chained after every bin of the first.
inline constexpr std::array<std::uint32_t, 1> kUnbinnedSpyroReturns = {0x8001EB3Cu};
inline constexpr spyro::spyro_drawer_depth::Facts kSpyroDrawer{
    .entry = 0x8003CDA0u,
    .overrideName = "spyro3-spyro-depth",
    .spyro = 0x80070328u,
    .unbinnedReturns = kUnbinnedSpyroReturns,
};

// FUN_8004E758's calls that draw the whole screen, by return address; every other packet it links
// is UI.
//
//   80020068  the cinematic letterbox's bars (8001FF44)
//   800200EC  the fades' quad 0..0x200 x 0xC..0xE4 (800200A0): its draw mode
//   8002013C  and the quad
inline constexpr std::array<std::uint32_t, 3> kWholeScreenReturns = {
    0x80020068u, 0x800200ECu, 0x8002013Cu};

// The 2D font's page draws its glyph shadow in CLUT index 2 (spyro-3 `spyro3.text-font`).
inline constexpr std::array<int, 1> kTextShadowIndices{2};
inline constexpr psx::present::OutlineFont kTextFont = spyro::textFont(kTextShadowIndices);

inline constexpr spyro::EngineRenderFacts kRenderFacts{
    .globals = kRenderGlobals,
    .terrain = kTerrainFacts,
    .moby = kMobyFacts,
    // jal at 8001EC8C; its translation is the entry's centre, loaded at 800311C8.
    .mobyDrawer = {.entry = 0x80031124u,
                   .overrideName = "spyro3-moby-drawer",
                   .fieldPassReturn = 0x8001EC94u,
                   .chainedPass = true,
                   .introCard = kIntroCard},
    // The close list's drawer, the object pass's fourth call; its texture words sit at the
    // walk's v0 on return.
    .mobyShadows = {.entry = 0x8002DDA8u,
                    .overrideName = "spyro3-moby-shadows",
                    .texture = kMobyFacts.exitV0},
    // The walk's deferred buffer's drawer, the object pass's third call (8001EC94).
    .mobyDeferred = {.entry = 0x80033C5Cu,
                     .overrideName = "spyro3-moby-deferred",
                     .paletteTable = 0x80066998u,
                     .fogColour = 0x8006E33Cu},
    .spyroDrawer = kSpyroDrawer,
    // The object pass's Spyro shadow (0x8002D9BC's lui of 0x8006FBA8).
    .spyroShadow = {.entry = 0x8002D9BCu,
                    .overrideName = "spyro3-spyro-shadow",
                    .block = 0x8006FBA8u},
    .hud = hud_anchor::kHudPass,
    .hudName = "spyro3-hud",
    .drawHud = hud_anchor::drawPass,
    .sky = kSkyFacts,
    .flatten = kFlatten,
    .flattenName = "spyro3-depth-bins",
    .unbinnedFlattens = kSecondPassFlattenReturns,
    .letterbox = kCinematicLetterbox,
    .overlayLink = {.entry = 0x8004E758u,
                    .overrideName = "spyro3-overlay-link",
                    .pairWord = kRenderGlobals.overlayPair,
                    .wholeScreenReturns = kWholeScreenReturns,
                    .primitiveCursor = kRenderGlobals.primitiveCursor,
                    .textLayouts = {{{.entry = 0x8002E748u, .overrideName = "spyro3-text"},
                                     {.entry = 0x8002E970u, .overrideName = "spyro3-text-quads"}}}},
};

// The play handler's states 0 and 0xE, the level drawn around Spyro, cast from the sun.
inline constexpr std::array<std::uint32_t, 2> kPlayStates{0u, 0xEu};
inline constexpr spyro::EngineLightFacts kLight{
    .spyro = kDrawMotion.spyro,
    .farDepth = kRenderFacts.terrain.far.farDepth,
    .playStates = kPlayStates,
};

} // namespace spyro3
