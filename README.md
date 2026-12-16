<p align="center"><img src="docs/lineup.png" alt="The raccoon working on a laptop, camping, fishing, dancing, sleeping, floating under an umbrella and hiding in a box" width="100%"></p>

# Tomcoonery

A raccoon moves onto your desktop. He walks along the tops of your windows, naps on them, rides them when you drag them around, and falls off when you minimize the one he is standing on. He also takes things. He keeps them in his burrow.

[Español](README.es.md)

**[Download for Windows](https://github.com/dani-uiu/tomcoonery/releases/latest)** · one 230 KB file, no installer, Windows 10 and 11

**Mac** · macOS 10.13 and later, Apple silicon and Intel. [Build it](#building) with one command.

## What he gets up to

- Walks, climbs and floats up to other windows on a balloon. If you move the window he is on, he rides it. If you move it too fast, he gets thrown.
- Naps, stretches, sneezes, sweeps, works on a tiny laptop, camps out with marshmallows, fishes off the edge of a window.
- Knocks on the top of a window to see if anyone is home. Sometimes somebody knocks back.
- Chases his own tail, then needs a minute.
- Brings back things he found and shows them to you before stashing them. Sometimes it is a sock. Sometimes it is a hat, and it goes straight into his closet.
- Watches your cursor. Hold it still near him for a while and he suddenly finds something to sweep. Leave it near him and he may pounce on it. Boop him too many times and he will try to steal it.
- A few things only happen once in a long while. Not saying which.

He steps out of the way when a game, a video or a slideshow goes full screen.

## Playing with him

| | |
|---|---|
| **Click** | Boop. |
| **Drag** | Pick him up by the scruff. Let go mid-swing to throw him. |
| **Rub** | Move the cursor back and forth over him to pet him. |
| **Right-click** | His menu: visit the burrow, toss him a snack, send him home, sound. On a Mac, a two-finger click or Control-click. |
| **Tray icon** | Opens the burrow. Right-click it for his menu. On a Mac it lives in the menu bar. |

<img src="docs/menu.png" alt="The right-click menu: a paper card with the raccoon peeking over the top" align="right" width="200">

About snacks: strawberries and donuts go down fine. Raccoons wash their food before eating it. Cotton candy is mostly sugar and air. He learns, eventually.

<br clear="right">

## The burrow

<p align="center"><img src="docs/burrow.png" alt="A cutaway of the burrow: a closet of hats, a living room with the raccoon, a stash of found things, and settings" width="100%"></p>

His home, and where you change things. Click anything to try it on him.

- **Closet**: 15 hats and 6 things for his neck. You start with a few; the rest he finds while out rummaging.
- **Stash**: 24 things he can find on your desktop, and how many times he found each.
- **Fur and yarn**: 8 coats and 8 colours for the scarf, bandana and friends.
- **Settings**: size, sound, how much mischief he gets up to, whether he starts when you log in, and English or Spanish.
- Click the sign at the top left to rename him.

## Notes

- The download is not code-signed, so Windows SmartScreen may warn about it the first time. Choose **More info**, then **Run anyway**.
- His memory lives in `%APPDATA%\Tomcoonery\raccoon.ini`. To remove him: say **Goodbye** from his menu, delete the exe and that folder. If you turned on "With Windows", turn it off in the burrow first.
- He uses about 0.1% CPU and 25 MB of memory while out (measured on Windows).

On a Mac:

- The app is not notarized, so the first time macOS will say it cannot check it. Right-click **Tomcoonery.app** and choose **Open**, or on macOS 15 and later allow it under **System Settings > Privacy & Security**.
- He has no Dock icon. Find him in the menu bar: click the ears for the burrow, right-click for his menu.
- His memory lives in `~/Library/Application Support/Tomcoonery/raccoon.ini`. "At login" adds `~/Library/LaunchAgents/io.github.dani-uiu.tomcoonery.plist`. To remove him: turn "At login" off in the burrow, say **Goodbye**, and delete the app and that folder.
- He does not follow you into full-screen apps; he waits on the desktop.

## Building

Plain C, no libraries. The pixel art, the font and every sound are made by the program itself, so there are no asset files. Everything but one file per platform is shared.

**Windows**: you need [MinGW-w64](https://winlibs.com) gcc on your PATH.

```
build.bat
```

That gives you `Tomcoonery.exe`.

**Mac**: you need the Xcode command line tools (`xcode-select --install`).

```
./build-mac.sh
```

That gives you `Tomcoonery.app`, one binary for Apple silicon and Intel.

| | |
|---|---|
| `src/app.c` | Turns the desktop into ledges, shows him, mouse, his menu and the main loop. |
| `src/win32.c` | The Windows side: see-through windows, window tops, tray, sound, registry. |
| `src/mac.m` | The Mac side: see-through panels, window tops, menu bar icon, sound, login item. |
| `src/pet.c`, `src/acts.c` | The raccoon: physics, and every scene he can play. |
| `src/rig.c`, `src/art.c` | His puppet and the hand-drawn sprites. |
| `src/den.c`, `src/menu.c` | The burrow and the right-click menu. |
| `src/synth.c` | The sounds, synthesized when he needs them. |
| `src/words.c` | Every line of text, in English and Spanish. |

## License

[MIT](LICENSE)
