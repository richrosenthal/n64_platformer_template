# N64 Platformer Template

A starting point for a 3D platformer on the Nintendo 64, written in C. Drop
models, pictures, levels and sounds into folders, and `make` turns them into a
ROM.

So far you can run and jump around a small level as Charlotte the cat, talk to
Shere Khan, and collect the 5 Chuchu treats he asks for. An enemy and sound come
next.

## Setup (Mac)

You need [Homebrew](https://brew.sh), git and
[nvm](https://github.com/nvm-sh/nvm).

```sh
brew install --cask docker-desktop   # runs the N64 compiler
brew install --cask ares-emulator    # plays the ROM
brew install --cask blender          # makes models

nvm install 24                       # the rdk tool needs Node 24
npm install -g realitydevkit         # the rdk tool
```

Open Docker once and accept its agreement. It has to be open whenever you build.

Then get the project ready. This downloads the compiler and builds the N64
library, so it takes a few minutes. You only do it once for each copy:

```sh
git submodule update --init --recursive
DOCKER_DEFAULT_PLATFORM=linux/amd64 rdk init
```

For models, add [Fast64](https://github.com/Fast-64/fast64) to Blender: download
the 2.8.0 source zip, then in Blender choose **Edit > Preferences > Add-ons**,
open the menu at the top right and pick **Install from Disk**. It supports
Blender 3.2 to 5.3.

## Build and run

```sh
make        # builds build/game.z64
make run    # builds, then opens it in Ares
make clean  # deletes everything that was built
```

## Controls

| Button | What it does |
|--------|--------------|
| Stick | Run. Push it gently to go slower. |
| A | Jump. Hold it to jump higher. |
| B | Talk to Shere Khan when you're near him. Press it again to close. |
| C-left, C-right | Turn the camera around Charlotte. |
| C-up, C-down | Tilt the camera up and down. |

If you fall off, you go back to the start.

Ares doesn't have any keys set up at first. Choose **Settings > Input...**, then
pick **Virtual Gamepads** in the list. Select a row, click **Assign**, and press
the key or controller button you want:

| Ares calls it | On the N64 |
|---------------|------------|
| L-Up, L-Down, L-Left, L-Right | Stick |
| A (South) | A |
| X (West) | B |
| R-Up, R-Down, R-Left, R-Right | C buttons |

## Layout

| Path | What it is |
|------|------------|
| `src/` | The game, in C. `main.c` is startup and the game loop. |
| `assets/models/` | Models (`.glb`), and the Blender files they came from (`.blend`). |
| `assets/textures/` | Pictures for models (PNG). |
| `assets/levels/` | Levels as text grids (see `tools/level2bin.py`). |
| `assets/audio/` | Sounds (WAV). |
| `tools/` | Python scripts that convert assets. |
| `docs/` | Lessons and notes. |
| `build/` | What `make` creates. Safe to delete. |
| `realitydevkit/` | RDK, the N64 library (it used to be called libdragon). |
| `tiny3d/` | Tiny3D, which draws the 3D. |
| `.realitydevkit/` | Settings for the `rdk` tool. Keep it. |

## Adding your own files

Put a file in its folder and run `make`. The game opens the converted copy:

| You add | The game opens |
|---------|----------------|
| `assets/models/crate.glb` | `rom:/models/crate.t3dm` |
| `assets/textures/crate.png` | `rom:/textures/crate.sprite` |
| `assets/levels/level1.txt` | `rom:/levels/level1.lvl` |
| `assets/audio/jump.wav` | `rom:/audio/jump.wav64` |

- Use lowercase names with no spaces.
- Pictures: each side 8, 16, 32 or 64 pixels. A 64 x 64 picture needs 16 colors
  or fewer and `.ci4` in its name, like `charlotte_face.ci4.png`. So does a
  128 x 32 one, like `chuchu.ci4.png`.
- If you delete or rename a file, run `make clean` so the old copy goes too.

Want to change how the game plays? [docs/how-it-works.md](docs/how-it-works.md)
is a tour of the code.

New to Blender? Start with
[docs/blender-crate-lesson.md](docs/blender-crate-lesson.md).
