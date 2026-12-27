# The controls of Spyro 1, 2 and 3

What the player does, and why each action sits where it does on keyboard and mouse, controller and touch screen. The keys are
`game/ui/controls.cpp`; every one can be changed in the port's menu (Options, Controls). Sources: the published button lists
(psxdatacenter: [Spyro 1](https://psxdatacenter.com/games/U/S/SCUS-94228.html), [Spyro 2](https://psxdatacenter.com/games/U/S/SCUS-94425.html),
[Spyro 3](https://psxdatacenter.com/games/U/S/SCUS-94467.html)), what the characters of Spyro 2 and 3 tell the player (WAD.WAD), and the decomps
(open-spyro `UpdateSpyroStateBehavior`, `SelectCameraMode`; spyro-2 `0x8001F020`, `0x800159C8`; spyro-3 `0x80013918`, `0x80050F18`).

## From moment to moment

Spyro runs through open levels, seen from behind. He jumps and glides between ledges, flames what is soft and charges what is armoured, and collects
gems. There is no aiming: he flames and charges where he faces.

- **All the time:** run, jump, turn the camera.
- **In every fight, and to go fast:** charge, held for as long as he runs, and steered meanwhile. He jumps out of a charge too, so Charge and Jump
  are down together.
- **Often:** flame, tapped; glide, a second press of Jump in the air; in Spyro 2 and 3 the headbash (Jump, then Triangle) and the hover at the end of a glide
  (Jump, Jump, then Triangle).
- **Now and then:** look around from where he stands, roll (Spyro 1), pause, the inventory or Atlas.

| button | Spyro 1 | Spyro 2 | Spyro 3 | held or tapped |
|---|---|---|---|---|
| Cross | jump, glide | the same, and paddle under water | the same; faster in the vehicles; uses a power-up | tapped, held for height |
| Square | charge | charge, dive | charge, dive; kick, club spin, bombs, turbo | held to charge |
| Circle | flame | flame, spit | flame, spit; kick, club, rockets, laser | tapped |
| Triangle | look around, drop out of a glide | headbash, hover, look, aim, talk | headbash, hover, look, stomp, sniper view, tricks | tapped in the air, held to look |
| L1, R1 | roll left, right | camera | camera behind Spyro; dodge and slide as Agent 9, Sgt. Byrd and Sparx | tapped, held to slide |
| L2, R2 | camera | camera | camera | held |
| all four shoulders | - | - | Sparx points at the nearest gem, once he has learnt it | held |
| Select | inventory | gem and orb totals, for a moment | Atlas | tapped |
| Start | pause | pause | pause | tapped |

Menus use the directions, Cross (or Start) to pick and Triangle to go back.

## Keyboard and mouse

| action | keys | why there |
|---|---|---|
| Move | W A S D, arrows | |
| Camera | mouse | |
| Jump, Glide | Space | the thumb, free while the fingers steer |
| Flame | left button, J | a tap of the hand that turns the camera |
| Charge | Left Shift, right button | held with the little finger while W A S D steer and the thumb jumps |
| Headbash, Hover, Look, Talk; in Spyro 1 Look Around, Drop | F, middle button, I | the first finger, straight after Space in the air |
| Roll (Spyro 1), Dodge (Spyro 3), Swing Camera (Spyro 2) left, right | Q, E | beside W |
| Swing Camera left, right (Spyro 1 and 3) | Z, C; 1, 3 | seldom needed beside the mouse |
| Sparx: Find Gems (Spyro 3) | X | one key for four shoulders |
| Confirm | Enter | Space confirms too: it is the same button |
| Back | Backspace | F goes back too |
| Inventory, Show Totals, Atlas | Tab | |
| Pause | Esc, P | Esc also closes the pause menu, and goes back one step on its pages |
| Skip a scene or a movie | Esc, Enter, Space | A, B or Start on a controller too; the corner names Enter while one begins |
| Quick Save, Quick Load | F5, F9 | the usual two keys, away from the hand that plays |
| Speed Up | the key left of 1 | held, or on and off if the options say so; Tab is taken |

J, K, L, I and 1, 3 are where versions before had them. "Swing Camera Left" moves the camera to Spyro's left, as L2 does, so the view turns
right.

The three games share one settings file: a key set for Flame in one is Flame's in the others.

## Controller

The faces stay as they were: A jumps, X charges, B flames, Y looks, headbashes and hovers. **The right trigger charges and the left trigger flames as well**, so a
player jumps out of a charge without one thumb on two buttons. The right stick is the camera, so L2 and R2's turning has no button of its own; a player who
turns the stick camera off can put it back in the menu. The bumpers roll, dodge or swing the camera, as each game has it. In Spyro 3 pressing the
right stick asks Sparx for the nearest gem, since the triggers no longer are L2 and R2.

## Touch screen

A stick stands where the left thumb lands. Dragging anywhere else turns the camera. Around the right thumb: Jump, large, Flame above it, Charge beside it, and
the headbash (Spyro 1: look around, drop) between them. Pause and the inventory or Atlas are small, in the top right corner. The pause menu's Options is
the port's menu.

- Spyro 1's two rolls and Spyro 3's two dodges are off, since neither is needed; the player adds them under Move Touch Buttons.
- While the touch controls show, the counters at the top left stay at the edge and the others keep their 4:3 place, clear of the stick and the buttons.
- **Charge** stays on after a tap and goes off with the next, because the thumb that would hold it has to jump. A longer press lets go with the
  finger.
- L2, R2 and Sparx's pointer (Spyro 3) are not on the screen: the drag is the camera.
- Every button can be moved, taken off and resized (Options, Controls).

## Characters and vehicles of Spyro 3

Sheila, Sgt. Byrd, Bentley, Agent 9, Sparx, the skateboard, the boats and planes use the same buttons for moves of their own, so the rows name the
commonest ("Flame, Shoot, Kick"). The layout does not change with who is being played.
