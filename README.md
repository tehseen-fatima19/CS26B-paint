# CS26B Paint Project

**Name:** Tehseen Fatima

**Roll Number:** BSCS26078

**Deadline:** 16 December 2026

---

## About

Build your own paint application in C++. The helper files open a window, show your
`Picture`, and read the mouse and keyboard. Everything else is up to you.
Read `manual/manual.pdf` for the full project description.

## Files

| File | What it is |
|------|------------|
| `picture.h` | The `Picture` struct and the list of functions you must implement. You may change and extend it. |
| `helper.h`, `helper.cpp` | Helper functions for the window, mouse, keyboard and time. **Do not change these.** |
| `paint.cpp` | A small example `main()` that shows how the helpers work. Start your project here. |

## 1. Install raylib (once)

**Windows**
1. Download the raylib installer from https://www.raylib.com (click *Download*; if a donation box appears you can skip it).
2. Run it and keep the default folder `C:\raylib`. It also installs a `g++` compiler (w64devkit).

**macOS**
1. Install Homebrew from https://brew.sh if you do not have it.
2. Run: `brew install raylib`

**Linux**
- Fedora: `sudo dnf install raylib-devel`
- Arch: `sudo pacman -S raylib`
- Ubuntu / Debian / WSL (build from source):
  ```
  sudo apt install build-essential git libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
  git clone --depth 1 https://github.com/raysan5/raylib.git
  cd raylib/src
  make PLATFORM=PLATFORM_DESKTOP
  sudo make install
  ```

## 2. Compile and run

**Windows**: open `C:\raylib\w64devkit\w64devkit.exe`, `cd` into your project folder, then:
```
g++ paint.cpp helper.cpp -o paint_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./paint_app.exe
```

**macOS**: open Terminal, `cd` into your project folder, then:
```
g++ -std=c++17 paint.cpp helper.cpp -o paint_app -I$(brew --prefix)/include -L$(brew --prefix)/lib -lraylib
./paint_app
```

**Linux**: open a terminal, `cd` into your project folder, then:
```
g++ -std=c++17 paint.cpp helper.cpp -o paint_app -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./paint_app
```

If you add your own `.cpp` files, add them to the command, e.g. `g++ paint.cpp helper.cpp shapes.cpp ...`

## Helper functions at a glance

```cpp
bool display(Picture& img, int fps);   // show img; returns false when the window is closed
void close_display();                  // close the window yourself

Position get_mouse_pos();              // mouse .x and .y
bool is_mouse_left_down();             // held   (every frame)
bool is_mouse_left_pressed();          // clicked (once)
bool is_mouse_right_down();
bool is_mouse_right_pressed();

bool is_key_down(int key);             // held   (every frame), e.g. is_key_down('A')
bool is_key_pressed(int key);          // pressed (once),      e.g. is_key_pressed(257) for Enter

double get_time();                     // seconds since the window opened
```
The key code table is at the bottom of `helper.h` and at the end of the manual.

## Tips

- `img.pic[y][x][c]`: **row first, then column**. `(0,0)` is the **top-left** corner. `c` is 0 = red, 1 = green, 2 = blue (0–255).
- Keep your `Picture` variables **global** and pass them to functions **by reference** (`Picture& img`). A picture is about 3 MB.
- Always check that `x` and `y` are inside `0..W-1` and `0..H-1` before writing a pixel. The mouse can be outside the picture.
- Use `is_key_pressed` / `is_mouse_left_pressed` when something should happen **once** per press, and `..._down` when it should keep happening while held.
- Do not use `std::cin` inside the `display` loop. The window freezes while it waits.
- Esc does **not** close the window, so you can use it in your program.
- Test images must be **24-bit `.bmp`** files. To convert an image, use MS Paint *Save as > BMP picture > 24-bit Bitmap*, or GIMP *Export As > .bmp > 24 bits*.

## Common problems

| Problem | Fix |
|---------|-----|
| `raylib.h: No such file or directory` | raylib is not installed, or the `-I`/`-L` paths in the command are wrong. |
| `undefined reference to display(...)` | You forgot `helper.cpp` (or one of your files) in the `g++` command. |
| Program crashes at start | A `Picture` declared inside a function, or passed without `&`. Make it global. |
| Program crashes when clicking near the edge | You are writing outside the picture. Check bounds. |
| One key press does the action many times | Use `is_key_pressed` instead of `is_key_down`. |
| Image is upside-down / slanted / wrong colours | BMP rows are stored bottom-up, rows are padded to a multiple of 4 bytes, and pixels are stored as B, G, R. |

## Submission

Put your roll number in a comment at the very top of **every** file you write (e.g. `// Roll number: 26XXXXX`).
Leave the helper files unchanged; they do not need it. Keep all your source files (`.cpp`/`.h`, including the helper files) and any `.bmp` images you use
in a Git repository and push it to GitHub. **Submit the link to your repository** before the deadline.
Make sure the repository is accessible to the course staff. Do not commit `.exe` or other compiled files.

**Commit frequently.** Your commit history is used to see how your project progressed, and
**regular, meaningful commits carry marks**. A project pushed in one or two commits at the end
will lose these marks.

---

## My Project

**How to use my program (controls):**

Run `./paint_app.exe` for a blank 800x600 canvas, or `./paint_app.exe sample1.bmp` to open a 24-bit BMP at start. Everything works with the toolbar at the top (click) or with the keyboard. Press **H** to show or hide the toolbar and help text.

- Tools: P pencil, E eraser, L line, R rectangle, C circle, T triangle, A arc, G polygon, F fill, I colour picker, X text, B spray, M gradient
- Mouse: hold the left button to draw or drag out a shape (live preview). Right click cancels a drag.
- Colours: click a palette box, or keys 1-0. K types a custom RGB colour. Right-click a palette box (or press U) to set the second colour used by the gradient.
- Size and style: - and = change brush size (also text size), D toggles filled/outline, comma and period change polygon sides or arc sweep
- Undo / redo: Z / Y (10 steps). Save: S. Open: O. New canvas: N. Quit: Q.
- Edit menu: press Tab or click "Edit", then click an item or press its key:
  1 stretch, 2 scale, 3 crop (drag a rectangle), 4 border, 5 frame, 6 mirror left/right, 7 mirror top/bottom, 8 tint, 9 grey, 0 red, I invert, W sepia, B brighter, K darker, L blur, P pixelate, R rotate 90 degrees

**Features that work:**

All the required functions are implemented and usable from the running program:

| Function | File | What it does |
|----------|------|--------------|
| `stretch` | edit.cpp | resize to any width and height (bilinear) |
| `scale` | edit.cpp | resize keeping the shape, capped at 1000 px |
| `crop` | edit.cpp | keep only a dragged rectangle |
| `border` | edit.cpp | coloured edge drawn on the picture, size unchanged |
| `frame` | edit.cpp | adds a frame around the picture, making it bigger |
| `mirror` | edit.cpp | flip left/right or top/bottom |
| `tint` | edit.cpp | blend the picture towards the main colour |
| `grey` | edit.cpp | black and white |
| `red` | edit.cpp | red filter (keeps only the red channel) |
| `text` | draw.cpp | built-in 5x7 bitmap font, any size |
| `shape` | draw.cpp | one entry point for line, rectangle, circle, triangle, arc and polygon |
| `rectangle`, `circle`, `triangle`, `arc`, `line` | draw.cpp | the individual shapes, with thickness and fill |
| `read_number` | draw.cpp | number typed in a box drawn inside the picture (never freezes the window) |

BMP reading and writing (24-bit, bottom-up rows, 4-byte row padding, BGR order) is in `bmp.cpp`.

**Extra features (bonus):**

- Clickable toolbar and colour palette with hover and active-tool highlighting
- Second colour, gradient tool and spray tool
- Extra effects: invert, sepia, brighter, darker, blur, pixelate, rotate 90 degrees (extras.cpp)
- Undo / redo, flood fill, colour picker, regular polygons, custom RGB colours
- Save and open BMP files from inside the program
- Live shape preview, brush outline, status bar with cursor position, on-screen help

**Known problems / things that do not work:**

- The toolbar covers the top 38 pixels of the picture; press H to hide it when drawing there.
- Only 24-bit uncompressed BMP files up to 1000x1000 can be opened.
- Effects in the edit menu apply to the whole picture, not to a selected area.
- Undo keeps only the last 10 steps.
