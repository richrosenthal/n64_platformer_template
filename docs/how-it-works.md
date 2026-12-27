# How it works

A tour of the code in `src/`. Start with `main.c`: it's short, and everything
else is called from there.

## One frame

The game does the same few things 60 times a second:

1. `input_read()` asks the controller what's pressed.
2. `player_update()` moves Charlotte.
3. `camera_update()` follows her.
4. `level_draw()` and `player_draw()` draw everything.

## The files

Each one has a `.h` file, which lists what other files may use, and a `.c` file,
which does the work.

| File | Its job |
|------|---------|
| `main.c` | Startup, the game loop, the light, and starting again after a fall. |
| `game.h` | Sizes that every file shares. |
| `input` | Turns the controller into simple wishes, like "jump". |
| `player` | Charlotte: running, jumping, landing, and which clip to play. |
| `camera` | Follows behind her. The C buttons move it. |
| `level` | Loads the level, builds its shape, and knows how high the ground is. |
| `collision` | Stops things from going through walls and floors. |
| `model` | Loads and draws a model that doesn't bend, like the crate. |
| `animated` | The same for a model with a skeleton. |
| `shadow` | The dark spot that shows where a jump will land. |

## Where things are

A position is three numbers. `x` goes right, `y` goes up, and `z` goes toward
the bottom of the level file. A level square is 64 units wide, a block is 32
units high, and 1 meter in Blender is 64 units.

Angles are in radians: a full turn is about 6.28. At angle 0 you face +z.

## Running and jumping

The numbers to play with are at the top of `player.c`. Change one, run
`make run`, and feel the difference.

- **Speed changes a little each frame.** The stick picks the speed you want, and
  `ACCELERATION` is how fast you get there. `FRICTION` slows you down when you
  let go.
- **"Up" on the stick means away from the camera**, not always the same way in
  the level. That's why `run()` needs the camera's angle.
- **Gravity is weaker while you rise with A held.** So a tap is a small hop
  (1 block) and holding A is a big jump (3 blocks).

## Walls and floors

The level is a grid, so the code never looks at triangles to find a wall. It
looks up how high the ground is under the 4 corners of a box around Charlotte.
If a corner is over ground higher than her feet, that's a wall, and she stops at
its edge. This is simple and fast, but it means no slopes, and nothing to walk
underneath.

Crates count as ground 2 blocks higher, so walls and landing just work for them.

## Her skeleton

`charlotte_animated.blend` is a copy of the standing model with 7 bones: body,
head, tail and 4 legs. It has three actions, `Idle`, `Run` and `Jump`.
`player.c` finds them by those names, so keep the names the same.

To change a movement, open the file in Blender and pick the skeleton. Switch to
Pose Mode, then choose an action in the Action Editor. Move the bones, press `I`
to save a pose at that moment, and export like in the
[crate lesson](blender-crate-lesson.md), over `charlotte_animated.glb`. Select
the skeleton as well as all of her parts before you export.

Tiny3D has two rules for skeletons:

- Each point of a model follows only **one** bone. Soft bends need several, so
  Charlotte is made of stiff parts that turn at the joints.
- Don't move, turn or resize the skeleton object itself, only its bones.

The still model, `charlotte_standing`, is there too if you ever want it back.

## Things to know

- The camera doesn't avoid walls yet, so a tall one can get between you and
  Charlotte. Turn it with the C buttons.
- Speeds are per frame, and expect 60 frames a second. On a European (PAL)
  console, which shows 50, the game would run slower.
