// Sizes and settings that every file shares.
#pragma once

#include <libdragon.h>       // The RDK: talks to the N64's screen, controllers, etc.
#include <t3d/t3d.h>         // Tiny3D: draws 3D triangles.

// We draw into 3 pictures in turn: one is on screen while the others are
// being drawn, so you never see a half-finished frame.
#define FRAME_COUNT  3

// Distances are in "units". 1 meter in Blender becomes 64 units.
#define SQUARE_SIZE  64.0f   // How wide one character in a level file is.
#define BLOCK_HEIGHT 32.0f   // How tall one step up is: 1 -> 2 in a level file.

// Directions: +x is right, +y is up, and +z is toward the bottom of the level
// file. An angle of 0 faces +z, and angles are in radians (a full turn is 6.28).
