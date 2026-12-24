#include "ui/controls.h"

#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>

namespace spyro::controls {
namespace {

using namespace psx::input;

// The three games share one settings file, and a key set in one is the action's in the others too:
// an id means the same action with the same usual keys in every game that has it.
constexpr KeyBinding kForward{
    "up", "Forward", kButtonUp, {SDL_SCANCODE_W, SDL_SCANCODE_UP}, {kPadUp}};
constexpr KeyBinding kBackward{
    "down", "Backward", kButtonDown, {SDL_SCANCODE_S, SDL_SCANCODE_DOWN}, {kPadDown}};
constexpr KeyBinding kLeft{
    "left", "Left", kButtonLeft, {SDL_SCANCODE_A, SDL_SCANCODE_LEFT}, {kPadLeft}};
constexpr KeyBinding kRight{
    "right", "Right", kButtonRight, {SDL_SCANCODE_D, SDL_SCANCODE_RIGHT}, {kPadRight}};

// A prompt shows the first action of its button that has a key, and the games' prompts teach the
// moves: Confirm and Back come after them.
constexpr KeyBinding kJump{
    "jump", "Jump, Glide", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_K}, {kPadSouth}};
constexpr KeyBinding kConfirm{
    "confirm", "Confirm", kButtonCross, {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}};
constexpr KeyBinding kBack{"back", "Back", kButtonTriangle, {SDL_SCANCODE_BACKSPACE}, {}};
constexpr KeyBinding kPause{"pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}};

// The faces stay where the originals have them. The triggers do the same two moves, so Spyro jumps
// out of a charge without one thumb on two buttons.
constexpr KeyBinding flame(const char *name) {
  return {"flame", name, kButtonCircle, {kMouseLeft, SDL_SCANCODE_L}, {kPadEast, kPadLeftTrigger}};
}
constexpr KeyBinding charge(const char *name) {
  return {"charge",
          name,
          kButtonSquare,
          {SDL_SCANCODE_LSHIFT, kMouseRight, SDL_SCANCODE_J},
          {kPadWest, kPadRightTrigger}};
}
constexpr KeyBinding look(const char *name) {
  return {
      "look", name, kButtonTriangle, {SDL_SCANCODE_F, kMouseMiddle, SDL_SCANCODE_I}, {kPadNorth}};
}
constexpr KeyBinding info(const char *name) {
  return {"info", name, kButtonSelect, {SDL_SCANCODE_TAB, SDL_SCANCODE_RSHIFT}, {kPadBack}};
}

// L2 and R2 have no controller button: the right stick is the camera. L's turn swings the camera to
// the left, so the view turns right.
constexpr KeyBinding kCameraLeft{
    "camera_left", "Swing Camera Left", kButtonL2, {SDL_SCANCODE_Z, SDL_SCANCODE_1}, {}};
constexpr KeyBinding kCameraRight{
    "camera_right", "Swing Camera Right", kButtonR2, {SDL_SCANCODE_C, SDL_SCANCODE_3}, {}};

constexpr std::array kSpyro1Keys{
    kForward,
    kBackward,
    kLeft,
    kRight,
    kJump,
    flame("Flame"),
    charge("Charge"),
    look("Look Around, Drop"),
    KeyBinding{"roll_left", "Roll Left", kButtonL1, {SDL_SCANCODE_Q}, {kPadLeftShoulder}},
    KeyBinding{"roll_right", "Roll Right", kButtonR1, {SDL_SCANCODE_E}, {kPadRightShoulder}},
    kCameraLeft,
    kCameraRight,
    kConfirm,
    kBack,
    info("Inventory"),
    kPause,
};

// Its L1 and L2 are one button to the game, and so are R1 and R2: the second pair has no row.
constexpr std::array kSpyro2Keys{
    kForward,
    kBackward,
    kLeft,
    kRight,
    kJump,
    flame("Flame, Spit"),
    charge("Charge, Dive"),
    look("Headbash, Hover, Look, Talk"),
    KeyBinding{"turn_left", "Swing Camera Left", kButtonL1, {SDL_SCANCODE_Q}, {kPadLeftShoulder}},
    KeyBinding{
        "turn_right", "Swing Camera Right", kButtonR1, {SDL_SCANCODE_E}, {kPadRightShoulder}},
    kConfirm,
    kBack,
    info("Show Totals"),
    kPause,
};

constexpr std::array kSpyro3Keys{
    kForward,
    kBackward,
    kLeft,
    kRight,
    kJump,
    flame("Flame, Shoot, Kick"),
    charge("Charge, Dive, Throw"),
    look("Headbash, Hover, Look"),
    KeyBinding{
        "dodge_left", "Dodge Left, Center Camera", kButtonL1, {SDL_SCANCODE_Q}, {kPadLeftShoulder}},
    KeyBinding{"dodge_right",
               "Dodge Right, Center Camera",
               kButtonR1,
               {SDL_SCANCODE_E},
               {kPadRightShoulder}},
    kCameraLeft,
    kCameraRight,
    // Sparx points at the nearest gem while all four shoulders are held, once he has learnt it.
    KeyBinding{"find_gems",
               "Sparx: Find Gems",
               kButtonL1 | kButtonR1 | kButtonL2 | kButtonR2,
               {SDL_SCANCODE_X},
               {kPadRightStick}},
    kConfirm,
    kBack,
    info("Atlas"),
    kPause,
};

// Jump lies under the right thumb, Flame above it and Charge beside it. A tap leaves Charge on, so
// the thumb is free to jump out of it; after a longer press it ends with the finger.
constexpr TouchButton kTouchJump{
    "jump", "jump", kButtonCross, TouchCorner::BottomRight, 1.1F, 1.5F, 1.5F};
constexpr TouchButton kTouchFlame{
    "flame", "flame", kButtonCircle, TouchCorner::BottomRight, 0.8F, 3.05F, 1.15F};
constexpr TouchButton kTouchCharge{
    "charge", "charge", kButtonSquare, TouchCorner::BottomRight, 2.7F, 1.2F, 1.15F, true, true};
constexpr TouchButton kTouchPause{
    "pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F};

constexpr TouchButton touchLook(const char *icon) {
  return {"look", icon, kButtonTriangle, TouchCorner::BottomRight, 2.15F, 2.55F, 1.1F};
}
constexpr TouchButton touchInfo(const char *icon) {
  return {"info", icon, kButtonSelect, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F};
}

// A move to the side, by a shoulder. Nobody needs it to play, so it waits under Move Touch Buttons.
constexpr TouchButton touchSide(const char *id, std::uint16_t button, float x) {
  return {.id = id,
          .icon = "roll",
          .button = button,
          .corner = TouchCorner::BottomRight,
          .x = x,
          .y = 0.55F,
          .size = 0.9F,
          .spare = true};
}

constexpr std::array kSpyro1Touch{kTouchJump,
                                  kTouchFlame,
                                  kTouchCharge,
                                  touchLook("view"),
                                  kTouchPause,
                                  touchInfo("bag"),
                                  touchSide("roll_left", kButtonL1, 4.95F),
                                  touchSide("roll_right", kButtonR1, 3.95F)};
constexpr std::array kSpyro2Touch{
    kTouchJump, kTouchFlame, kTouchCharge, touchLook("smash"), kTouchPause, touchInfo("bag")};
constexpr std::array kSpyro3Touch{kTouchJump,
                                  kTouchFlame,
                                  kTouchCharge,
                                  touchLook("smash"),
                                  kTouchPause,
                                  touchInfo("map"),
                                  touchSide("dodge_left", kButtonL1, 4.95F),
                                  touchSide("dodge_right", kButtonR1, 3.95F)};

} // namespace

Controls spyro1() {
  return {.keys = kSpyro1Keys, .touch = {.buttons = kSpyro1Touch, .look = true}};
}

Controls spyro2() {
  return {.keys = kSpyro2Keys, .touch = {.buttons = kSpyro2Touch, .look = true}};
}

Controls spyro3() {
  return {.keys = kSpyro3Keys, .touch = {.buttons = kSpyro3Touch, .look = true}};
}

} // namespace spyro::controls
