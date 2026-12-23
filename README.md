# Spyro Revamped Collection

Play *Spyro the Dragon*, *Spyro 2: Ripto's Rage!* and *Spyro: Year of the Dragon* on your PC, from your own
PlayStation discs. One program holds all three and asks which one to play.

![Spyro the Dragon: original 4:3 beside 16:9 widescreen](docs/media/spyro1-widescreen.png)
*Spyro the Dragon at the original 4:3 and at 16:9.*

![Spyro the Dragon: the original 30 fps beside 60 fps, half speed](docs/media/spyro1-interpolation.webp)
*At half speed: the original 30 fps on the left, 60 fps on the right.*

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched. Counters sit at the edges.
- **60 fps.** The originals run at 30; the frames in between are drawn from the game's own movement.
- **Right-stick camera.**
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Continue.** The title menu starts with Continue, which loads your newest save.
- **Skip the waiting.** Start or Cross skips logos, long fades and flights, and loading is much shorter.
- **Options:** infinite lives, more grass on the ground, and real shadows.

## What you need

A disc image of each game you want to play; one is enough to start. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Spyro the Dragon | USA | `SCUS_942.28` | `D5E11056` |
| Spyro 2: Ripto's Rage! | USA | `SCUS_944.25` | `BC8734F8` |
| Spyro: Year of the Dragon | USA | `SCUS_944.67` | `B515DD0D` |

Other regions and revisions are refused. Both `.chd` and
`.bin`/`.cue` images work. The CRC32 is that of the disc's raw data track, the `.bin` file; a `.chd` file has a
different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-spyro/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with a controller or the keyboard. Esc opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| PlayStation button | Key |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross, Circle, Square, Triangle | K, L, J, I |
| L1, R1, L2, R2 | Q, E, 1, 3 |
| Start, Select | Enter, Right Shift or Tab |

## Screenshots

### Spyro the Dragon

![Spyro the Dragon: Artisans at 16:9](docs/media/spyro1-artisans.png)
![Spyro the Dragon: Gems under a stone arch at 16:9](docs/media/spyro1-gems.png)

### Spyro 2: Ripto's Rage!

![Spyro 2: Ripto's Rage!: A canyon with a bone arch at 16:9](docs/media/spyro2-bone-canyon.png)
![Spyro 2: Ripto's Rage!: Idol Springs at 16:9](docs/media/spyro2-idol-springs.png)
![Spyro 2: Ripto's Rage!: Original 4:3 beside 16:9](docs/media/spyro2-widescreen.png)

### Spyro: Year of the Dragon

![Spyro: Year of the Dragon: A desert level at 16:9](docs/media/spyro3-desert.png)
![Spyro: Year of the Dragon: Frozen Altars at 16:9](docs/media/spyro3-frozen-altars.png)
![Spyro: Year of the Dragon: Original 4:3 beside 16:9](docs/media/spyro3-widescreen.png)

## Known problems

In v0.3.1, the current release:

- Nobody has confirmed a full playthrough of these versions yet, so something later in the game may still break.
  Levels, bosses and credits of all three have been seen running.
- In Spyro the Dragon, the frame rate can drop, Stone Hill most of all. The flicker at Stone Hill's portal is fixed;
  other portals may still flicker.
- On a Steam Deck, one player reported a black screen when choosing a game and no music in Spyro 2. Neither is
  confirmed.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-spyro/issues).

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the games, who hold all rights to them.

Built with AI assistance (Claude and other LLMs).
