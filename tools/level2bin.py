#!/usr/bin/env python3
"""level2bin.py - turn a text level into a small file the game can load.

Usage: python3 tools/level2bin.py assets/levels/level1.txt level1.lvl

A level is a grid of characters seen from above, up to 255 by 255 squares.
Lines starting with ; are comments. Short rows are padded with holes.

    .     a hole (nothing to stand on)
    1-9   floor, this many blocks high. A block is half as tall as a square
          is wide. Charlotte can jump up 3 blocks, or 1 with a quick tap.
    @     player start, on floor 1 block high (exactly one)
    c     a crate, on floor 1 block high. It's 2 blocks tall and you can
          stand on it.
    s     a crate with Shere Khan sitting on it (one at most)
    t     a Chuchu treat, floating over the floor. The floor under it is as
          high as the square to its left, so 5t5 is a flat floor 5 high.

What's in the .lvl file (every number is one byte unless noted):
    "LVL2"           4 letters, so the game can check it's really a level
    width, depth     size of the grid, in squares
    start x, start z the player's square
    cat x, cat z     Shere Khan's square, or 255, 255 if he isn't here
    crate count      his crate counts too
    treat count
    heights          width x depth numbers, row by row. 0 is a hole
    crates           x, z for each crate
    treats           x, z for each treat
"""
import os
import struct
import sys


def fail(msg):
    sys.exit(f"level2bin: {msg}")


def convert(src, dst):
    with open(src) as f:
        rows = [line.rstrip() for line in f if not line.lstrip().startswith(";")]
    while rows and not rows[-1]:
        rows.pop()
    while rows and not rows[0]:
        rows.pop(0)
    if not rows:
        fail(f"{src}: the level is empty")

    depth, width = len(rows), max(len(row) for row in rows)
    if width > 255 or depth > 255:
        fail(f"{src}: {width} x {depth} squares, the most is 255 x 255")

    heights, crates, treats, start, cat = bytearray(), [], [], None, None
    for z, row in enumerate(rows):
        for x, ch in enumerate(row.ljust(width, ".")):
            if ch == ".":
                heights.append(0)
            elif ch in "123456789":
                heights.append(int(ch))
            elif ch == "@":
                if start:
                    fail(f"{src}: more than one player start (@)")
                start = (x, z)
                heights.append(1)
            elif ch == "c":
                crates.append((x, z))
                heights.append(1)
            elif ch == "s":
                if cat:
                    fail(f"{src}: more than one Shere Khan (s)")
                cat = (x, z)
                crates.append((x, z))
                heights.append(1)
            elif ch == "t":
                left = heights[-1] if x > 0 else 0
                if left == 0:
                    fail(f"{src}: the treat (t) at map row {z + 1}, column {x + 1} "
                         "needs a floor to its left")
                treats.append((x, z))
                heights.append(left)
            else:
                fail(f"{src}: unknown character '{ch}' at map row {z + 1}, column {x + 1}")
    if not start:
        fail(f"{src}: no player start (@)")

    if len(crates) > 255 or len(treats) > 255:
        fail(f"{src}: the most crates or treats is 255")

    out = b"LVL2" + bytes([width, depth, *start, *(cat or (255, 255)), len(crates), len(treats)])
    out += bytes(heights) + b"".join(bytes(spot) for spot in crates + treats)
    os.makedirs(os.path.dirname(dst) or ".", exist_ok=True)
    with open(dst, "wb") as f:
        f.write(out)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    convert(sys.argv[1], sys.argv[2])
