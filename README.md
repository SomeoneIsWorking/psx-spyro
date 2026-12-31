# Spyro Revamped Collection

Play *Spyro the Dragon*, *Spyro 2: Ripto's Rage!* and *Spyro: Year of the Dragon* on your PC, from your own
PlayStation discs. One program holds all three and asks which one to play.

[![Watch the trailer](docs/media/trailer.jpg)](https://youtu.be/ghgdL45asRQ)
*[Watch the trailer](https://youtu.be/ghgdL45asRQ) (42 seconds), or its [upright version](https://youtube.com/shorts/JevXuu9wmIE) for phones.*

![Spyro the Dragon: original 4:3 beside 16:9 widescreen](docs/media/spyro1-widescreen.jpg)
*Spyro the Dragon: the original 4:3 on the left, 16:9 on the right.*

![Spyro the Dragon: the original 30 fps beside 60 fps, half speed](docs/media/spyro1-interpolation.webp)
*At half speed: the original 30 fps on the left, 60 fps on the right.*

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched. Counters sit at the edges. A few still
  pictures in Spyro 2 and 3, such as the game over, exist only in 4:3 and keep black sides.
- **60 fps.** The originals run at 30; the frames in between are drawn from the game's own movement.
- **Free camera.** The right stick or the mouse turns and tilts it, and each can be inverted. Both also turn the look and aim
  views and Agent 9's sniper view.
- **Straight textures.** Ground and walls no longer bend and swim as they do on the PlayStation.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Continue.** The title menu starts with Continue, which loads your newest save. Your saves are a list, with no memory
  card screens.
- **Quick save and quick load** with F5 and F9, apart from the game's own saves.
- **HD textures.** Texture packs that fans made for DuckStation or Beetle PSX HW can be opened in the port's menu. None comes with it.
- **Infinite lives,** if you want them: a death takes no life. Off until you turn it on in the port's menu.
- **Skip the waiting.** Start or Cross skips logos, long fades and flights, and loading is much shorter.
- **Options:** the game's own Options opens one menu with the picture settings and the game's settings. One choice there sets
  the whole look: Vanilla, Modern, or Reimagined with a full lawn and real shadows.
- **Speed up.** The game runs two, three or four times as fast while a key is held.
- **Touch controls** with buttons made for these games, shown at the first touch.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.
- **Updates itself.** The menu says when a newer version is out, and installs it when you ask. On Windows and Linux.

## What you need

A disc image of each game you want to play; one is enough to start. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Spyro the Dragon | USA | `SCUS_942.28` | `D5E11056` |
| Spyro 2: Ripto's Rage! | USA | `SCUS_944.25` | `BC8734F8` |
| Spyro: Year of the Dragon | USA | `SCUS_944.67` | `B515DD0D` |
| Spyro: Year of the Dragon | USA, Rev 1 (1.1) | `SCUS_944.67` | `7AF84F63` |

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

Play with a controller, keyboard and mouse, or a touch screen. Esc pauses, and Options there opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| Action | Keyboard and mouse | Controller |
|---|---|---|
| Move | W A S D or arrow keys | Left stick or D-pad |
| Camera | Mouse | Right stick |
| Jump, glide | Space | A |
| Charge | Left Shift or right button, held | X or right trigger |
| Flame | Left button | B or left trigger |
| Look around, drop out of a glide; Spyro 2 and 3: headbash and hover too | F | Y |
| Roll (Spyro 1), swing the camera (Spyro 2), dodge (Spyro 3) | Q, E | Bumpers |
| Swing the camera (Spyro 1 and 3) | Z, C | |
| Ask Sparx for the nearest gem (Spyro 3) | X | Press the right stick |
| Confirm, back | Enter, Backspace | A, Y |
| Inventory, totals, Atlas | Tab | View |
| Pause | Esc, P | Menu |
| Quick save, quick load | F5, F9 | None until you set one |
| Speed the game up, held | Key left of 1 | None until you set one |

Every key and button can be changed in the menu, under Controls. A touch screen gets buttons of its own at the first touch, and they can be moved.

## Screenshots

### Spyro the Dragon

![Spyro the Dragon: Artisans at 16:9](docs/media/spyro1-artisans.jpg)
![Spyro the Dragon: Town Square at 16:9](docs/media/spyro1-town-square.jpg)

### Spyro 2: Ripto's Rage!

![Spyro 2: Ripto's Rage!: Summer Forest at 16:9](docs/media/spyro2-summer-forest.jpg)
![Spyro 2: Ripto's Rage!: The opening of Idol Springs at 16:9](docs/media/spyro2-idol-springs.jpg)
![Spyro 2: Ripto's Rage!: Glimmer, original 4:3 beside 16:9](docs/media/spyro2-widescreen.jpg)

### Spyro: Year of the Dragon

![Spyro: Year of the Dragon: Bamboo Terrace at 16:9](docs/media/spyro3-bamboo-terrace.jpg)
![Spyro: Year of the Dragon: Frozen Altars at 16:9](docs/media/spyro3-frozen-altars.jpg)
![Spyro: Year of the Dragon: Sunny Villa, original 4:3 beside 16:9](docs/media/spyro3-widescreen.jpg)

## Known problems

In v0.5.2, the current release:

- Nobody has confirmed a full playthrough of these versions yet, so something later in the game may still break.
  Levels, bosses and credits of all three have been seen running.
- In Spyro the Dragon, the frame rate can drop, Stone Hill most of all. The flicker at Stone Hill's portal is fixed;
  other portals may still flicker.
- On a Steam Deck, one player reported a black screen when choosing a game. It is not confirmed.
- The touch controls have been tried only on a PC, not on a real touch screen.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-spyro/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## Thanks

For their bug reports: [ToonKillerLeandro](https://github.com/ToonKillerLeandro) (the missing music in Spyro 2),
[J-McFc](https://github.com/J-McFc) (the setup screen's font error on Windows) and Atomic_Coffee on
Quiver (the program closing at once). Thanks to the players who report problems through RecompLauncher.

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the games, who hold all rights to them.

Built with AI assistance (Claude and other LLMs).
