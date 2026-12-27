# Your first Blender model: a crate

You'll turn Blender's starting cube into a wooden crate and see it in your N64
game. You don't need to have opened Blender before.

This was written for **Blender 5.3.1** with **Fast64 2.8.0**. Fast64 is an
add-on that gives Blender N64 materials. It's already installed and turned on.

The finished crate is in `assets/models/crate.blend`, if you want to compare.

## The idea

| Word | What it means |
|------|---------------|
| **Mesh** | The shape: corners joined up into flat faces. |
| **Texture** | A small picture stuck onto the faces. |
| **UV map** | Which part of the picture goes on which face. |
| **Material** | How a face is drawn: its texture, and how light affects it. |
| **Export** | Saving a `.glb` copy that the game can use. |

The `.blend` file is your original. The `.glb` is what `make` reads. **Saving in
Blender doesn't change the game. You have to export too.**

## Finding your way around

- The big area is the **3D view**. The panel at the lower right is **Properties**.
- Look around: two fingers on a trackpad, or hold the middle mouse button.
- Zoom: pinch, or use the scroll wheel.
- Undo: `Cmd Z`.
- **Keyboard shortcuts go to whatever is under the mouse.** Keep the pointer over
  the 3D view when you use one.

## 1. Start a new scene

1. Open Blender. Click outside the welcome picture to close it.
2. Click the gray cube, so it has an orange outline.
3. Choose **File > Save As...** and save it as `my_crate.blend` in this project's
   `assets/models` folder.

## 2. Make it the right size

The starting cube is 2 meters wide. We want 1 meter, standing on the ground.

1. With the mouse over the 3D view, type `S`, then `0.5`, then press `Return`.
   (`S` is for scale.)
2. Type `G`, then `Z`, then `0.5`, then press `Return`. (`G` is for grab, and `Z`
   means straight up.)
3. Choose **Object > Apply > All Transforms**. This makes the new size and
   position permanent, so the model is a true 1 meter, with its base at zero.

Check it: press `N` to open the sidebar and click the **Item** tab. Every
Dimension should say **1 m** and every Scale **1.000**.

## 3. Put the whole picture on every face

1. Press `Tab`. You're now in **Edit Mode**, where you change the shape itself.
2. Press `A` to select everything.
3. Choose **UV > Reset** from the menu above the 3D view.
4. Press `Tab` to go back to **Object Mode**.

You won't see a change yet, because there's no picture.

## 4. Give it an N64 material

1. In the sidebar (`N`), click the **Fast64** tab. Under **Fast64 Global
   Settings**, set **Game** to **Homebrew**.
2. In Properties, click the **Material** tab, the round icon near the bottom of
   the column of icons.
3. Click the **-** button beside the list to remove the ordinary material called
   "Material". The N64 can't use it.
4. Click **Create Fast3D Material**. If a box called **Update Color Management**
   appears, click **OK**. That makes the colors in Blender look more like the N64's.
5. Set **Preset** to **Shaded Texture**. It means "show the picture, and let light
   and shadow affect it".
6. Click **Texture 0 Properties** to open it. Click **Open** and choose
   `crate.png` in this project's `assets/textures` folder. Leave the rest alone.

To see it in Blender, move the mouse over the 3D view, press `Z` and choose
**Material Preview**.

## 5. Export it

1. Save with `Cmd S`.
2. Click the crate, so that it's the only thing selected.
3. Choose **File > Export > glTF 2.0 (.glb/.gltf)**.
4. On the right of the window that opens:
   - Set **Format** to **glTF Binary (.glb)**.
   - Open **Include**. Tick **Selected Objects** and **Custom Properties**.
5. Save it as `crate.glb` in `assets/models`, replacing the one that's there.

**Custom Properties matters most.** That's where Fast64 keeps the N64 material.
Without it, `make` stops with an error.

## 6. See it in the game

In Terminal, in the project folder:

```sh
make run
```

`make` notices the new `.glb`, converts it and puts it in the ROM. Your crate
turns next to Charlotte.

**Try next:** change the colors in `assets/textures/crate.png` with any picture
editor and run `make run` again. You don't need Blender for that.

## When something looks wrong

| What you see | What to do |
|--------------|------------|
| Nothing changed in the game | You saved but didn't export. Do step 5 again. |
| `Material has no fast64 data!` when you run `make` | Tick **Custom Properties** when you export. |
| The crate has no picture | Check that Preset is **Shaded Texture**, and that a picture is chosen in **Texture 0 Properties**. |
| Each face shows a small piece of the picture | Do step 3 again. Press `A` before **UV > Reset**. |
| `Error loading texture` | The picture has to be in `assets/textures`, with the same name as in Blender. |
| The crate is the wrong size or in the wrong place | Do **Object > Apply > All Transforms**, then export again. |
| `S`, `G` or `Tab` does nothing | Move the mouse over the 3D view and try again. |
| A face is invisible | It's inside out. In Edit Mode press `A`, then choose **Mesh > Normals > Recalculate Outside**. |

## Picture sizes on the N64

The N64 can only hold 4 KB of picture while it draws, which is tiny. Make each
side 8, 16, 32 or 64 pixels.

- **32 x 32** works with full color. That's what the crate uses.
- **64 x 64** only fits with 16 colors or fewer. Put `.ci4` in the name so the
  converter knows, like `charlotte_face.ci4.png`.
