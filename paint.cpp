// Roll number: BSCS26078
#include "picture.h"
#include "helper.h"
#include "draw.h"
#include "edit.h"
#include "extras.h"
#include "bmp.h"
#include <iostream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <algorithm>

// ---------------------------------------------------------------------------
// Global state (pictures are 3 MB each, so they must be global, never local)
// ---------------------------------------------------------------------------

Picture canvas;   // the real picture the user is editing
Picture view;     // what is shown on screen: canvas + preview + toolbar + status bar
Picture loaded;   // scratch picture used when opening files

const int MAX_UNDO = 10;
Picture undo_buf[MAX_UNDO];
Picture redo_buf[MAX_UNDO];
int undo_n = 0;
int redo_n = 0;

enum Tool {
    T_PENCIL, T_ERASER, T_LINE, T_RECT, T_CIRCLE, T_TRIANGLE,
    T_ARC, T_POLYGON, T_FILL, T_PICKER, T_TEXT, T_SPRAY, T_GRADIENT,
    T_CROP                      // T_CROP has no button: it is started from the edit menu
};
const int BUTTON_TOOLS = 13;    // tools 0..12 get a toolbar button

const char* TOOL_NAMES[] = {
    "Pencil", "Eraser", "Line", "Rectangle", "Circle", "Triangle",
    "Arc", "Polygon", "Fill", "Colour picker", "Text", "Spray", "Gradient", "Crop"
};
const char* TOOL_SHORT[] = {
    "Pencil", "Eraser", "Line", "Rect", "Circle", "Tri",
    "Arc", "Poly", "Fill", "Pick", "Text", "Spray", "Grad"
};

RGB palette[10] = {
    {0, 0, 0},       {255, 255, 255}, {230, 30, 30},  {0, 170, 0},    {0, 0, 255},
    {255, 220, 0},   {255, 128, 0},   {150, 0, 200},  {0, 200, 220},  {128, 128, 128}
};
const RGB WHITE = {255, 255, 255};
const RGB BLACK = {0, 0, 0};

RGB color = {0, 0, 0};          // main colour
RGB color2 = {255, 255, 255};   // second colour (used by the gradient tool)
Tool tool = T_PENCIL;
Tool previous_tool = T_PENCIL;
int thickness = 3;
bool filled = false;
int poly_sides = 5;
int arc_sweep = 180;

bool edit_mode = false;     // Tab toggles the edit menu
int help_state = 1;         // 0 = clean picture, 1 = toolbar + status bar, 2 = also the help text
bool dragging = false;
Position start_pos = {0, 0};
Position last_pos = {0, 0};

std::string status_text;
double status_until = 0;

const char* HELP_LINES[] = {
    "CONTROLS   (H = change what is shown)",
    "Click the toolbar buttons, or use the keys:",
    "Tools:   P pencil  E eraser  L line  R rectangle  C circle  T triangle",
    "         A arc  G polygon  F fill  I pick colour  X text  B spray  M gradient",
    "Colour:  1-0 palette   K custom RGB   U = set 2nd colour (for gradient)",
    "         right click a palette box = set the 2nd colour",
    "-  =     brush size (also text size)       D  filled / outline",
    ",  .     polygon sides / arc sweep",
    "Z undo   Y redo   S save   O open   N new   Q quit",
    "Tab      EDIT MENU (click an item or press its key)",
    "Esc or right click cancels"
};
const int HELP_COUNT = 11;

const char* EDIT_LINES[] = {
    "EDIT MENU   (click an item or press its key, Tab / Esc = back)",
    "1  Stretch (new width and height)",
    "2  Scale (percent, keeps shape)",
    "3  Crop (then drag a rectangle)",
    "4  Border (drawn on the picture edge)",
    "5  Frame (adds a frame around the picture)",
    "6  Mirror left / right",
    "7  Mirror top / bottom",
    "8  Tint (with the main colour)",
    "9  Grey (black and white)",
    "0  Red (red filter)",
    "I  Invert (negative)",
    "W  Sepia (old photo)",
    "B  Brighter",
    "K  Darker",
    "L  Blur (soften)",
    "P  Pixelate",
    "R  Rotate 90 degrees"
};
const int EDIT_KEYS[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
                          'I', 'W', 'B', 'K', 'L', 'P', 'R' };
const int EDIT_COUNT = 18;      // title line + 17 items

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

void set_status(const std::string& msg) {
    status_text = msg;
    status_until = get_time() + 3.0;
}

bool inside(Position p) {
    return p.x >= 0 && p.x < canvas.W && p.y >= 0 && p.y < canvas.H;
}

bool same_color(RGB a, RGB b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

int brush_size() {
    if (tool == T_ERASER) return thickness * 3;
    return thickness;
}

int text_scale() {
    int s = (thickness + 1) / 2;
    if (s < 1) s = 1;
    return s;
}

void new_canvas(int w, int h) {
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (w > 1000) w = 1000;
    if (h > 1000) h = 1000;
    canvas.W = w;
    canvas.H = h;
    fill_rect(canvas, 0, 0, w - 1, h - 1, WHITE);
}

// ---------------------------------------------------------------------------
// Undo / redo (whole-picture snapshots)
// ---------------------------------------------------------------------------

void push_undo() {
    if (undo_n == MAX_UNDO) {            // full: forget the oldest snapshot
        int i = 0;
        while (i < MAX_UNDO - 1) {
            copy_picture(undo_buf[i], undo_buf[i + 1]);
            i++;
        }
        undo_n--;
    }
    copy_picture(undo_buf[undo_n], canvas);
    undo_n++;
    redo_n = 0;
}

void discard_undo() {          // used when an action turned out to do nothing
    if (undo_n > 0) undo_n--;
}

void undo() {
    if (undo_n == 0) {
        set_status("Nothing to undo");
        return;
    }
    if (redo_n < MAX_UNDO) {
        copy_picture(redo_buf[redo_n], canvas);
        redo_n++;
    }
    undo_n--;
    copy_picture(canvas, undo_buf[undo_n]);
    set_status("Undo");
}

void redo() {
    if (redo_n == 0) {
        set_status("Nothing to redo");
        return;
    }
    if (undo_n < MAX_UNDO) {
        copy_picture(undo_buf[undo_n], canvas);
        undo_n++;
    }
    redo_n--;
    copy_picture(canvas, redo_buf[redo_n]);
    set_status("Redo");
}

// ---------------------------------------------------------------------------
// Drawing with the current tool
// ---------------------------------------------------------------------------

bool is_shape_tool(Tool t) {
    return t == T_LINE || t == T_RECT || t == T_CIRCLE || t == T_TRIANGLE ||
           t == T_ARC || t == T_POLYGON;
}

int shape_kind(Tool t) {
    if (t == T_LINE) return SHAPE_LINE;
    if (t == T_RECT) return SHAPE_RECT;
    if (t == T_CIRCLE) return SHAPE_CIRCLE;
    if (t == T_TRIANGLE) return SHAPE_TRIANGLE;
    if (t == T_ARC) return SHAPE_ARC;
    return SHAPE_POLYGON;
}

double shape_extra() {
    if (tool == T_ARC) return arc_sweep;
    return poly_sides;
}

void stroke(Position a, Position b) {
    RGB c = color;
    if (tool == T_ERASER) c = WHITE;
    line(canvas, a.x, a.y, b.x, b.y, brush_size(), c);
}

void select_tool(Tool t) {
    tool = t;
    dragging = false;
    set_status(std::string("Tool: ") + TOOL_NAMES[t]);
}

// ---------------------------------------------------------------------------
// File commands
// ---------------------------------------------------------------------------

bool ends_with_bmp(const std::string& s) {
    if (s.size() < 4) return false;
    std::string tail = s.substr(s.size() - 4);
    int i = 0;
    while (i < 4) {
        if (tail[i] >= 'A' && tail[i] <= 'Z') tail[i] = (char)(tail[i] + 32);
        i++;
    }
    return tail == ".bmp";
}

void do_save() {
    std::string name;
    if (!read_text(view, "Save as (Enter = output.bmp):", name)) return;
    if (name.empty()) name = "output.bmp";
    if (!ends_with_bmp(name)) name += ".bmp";
    if (save_bmp(canvas, name.c_str())) set_status("Saved " + name);
    else set_status("Could not save " + name);
}

void do_open() {
    std::string name;
    if (!read_text(view, "Open BMP file:", name)) return;
    if (name.empty()) return;
    if (load_bmp(loaded, name.c_str())) {
        push_undo();
        copy_picture(canvas, loaded);
        set_status("Opened " + name);
    }
    else {
        set_status("Could not open " + name + " (24-bit BMP, max 1000x1000)");
    }
}

void do_new() {
    double w = 800;
    double h = 600;
    if (!read_number(view, "New canvas width (Enter = 800):", w)) return;
    if (!read_number(view, "New canvas height (Enter = 600):", h)) return;
    push_undo();
    new_canvas((int)w, (int)h);
    set_status("New blank canvas");
}

// ---------------------------------------------------------------------------
// Edit menu (Tab)
// ---------------------------------------------------------------------------

void do_edit(int op) {
    edit_mode = false;
    char prompt[100];

    if (op == '1') {                                  // stretch
        double w = canvas.W;
        double h = canvas.H;
        snprintf(prompt, sizeof(prompt), "Stretch: new width (Enter = %d):", canvas.W);
        if (!read_number(view, prompt, w)) return;
        snprintf(prompt, sizeof(prompt), "Stretch: new height (Enter = %d):", canvas.H);
        if (!read_number(view, prompt, h)) return;
        if (w < 1 || h < 1) {
            set_status("Invalid size");
            return;
        }
        push_undo();
        stretch(canvas, (int)w, (int)h);
        set_status("Stretched to " + std::to_string(canvas.W) + "x" + std::to_string(canvas.H));
    }
    else if (op == '2') {                             // scale
        double percent = 100;
        if (!read_number(view, "Scale in percent (50 = half, 200 = double):", percent)) return;
        if (percent <= 0) {
            set_status("Invalid scale");
            return;
        }
        push_undo();
        scale(canvas, percent / 100.0);
        set_status("Scaled to " + std::to_string(canvas.W) + "x" + std::to_string(canvas.H));
    }
    else if (op == '3') {                             // crop (mouse driven)
        if (tool != T_CROP) previous_tool = tool;
        tool = T_CROP;
        dragging = false;
        set_status("Drag a rectangle to crop (Esc cancels)");
    }
    else if (op == '4') {                             // border
        double t = 5;
        if (!read_number(view, "Border thickness in pixels (Enter = 5):", t)) return;
        push_undo();
        border(canvas, (int)t, color);
        set_status("Border added");
    }
    else if (op == '5') {                             // frame
        double t = 20;
        if (!read_number(view, "Frame thickness in pixels (Enter = 20):", t)) return;
        push_undo();
        if (frame(canvas, (int)t, color)) {
            set_status("Frame added");
        }
        else {
            discard_undo();
            set_status("Picture is too big to add a frame");
        }
    }
    else if (op == '6') {                             // mirror left/right
        push_undo();
        mirror(canvas, true);
        set_status("Mirrored left/right");
    }
    else if (op == '7') {                             // mirror top/bottom
        push_undo();
        mirror(canvas, false);
        set_status("Mirrored top/bottom");
    }
    else if (op == '8') {                             // tint
        double strength = 40;
        if (!read_number(view, "Tint strength in percent (Enter = 40):", strength)) return;
        push_undo();
        tint(canvas, color, strength / 100.0);
        set_status("Tinted with the main colour");
    }
    else if (op == '9') {                             // grey
        push_undo();
        grey(canvas);
        set_status("Grey");
    }
    else if (op == '0') {                             // red
        push_undo();
        red(canvas);
        set_status("Red filter");
    }
    else if (op == 'I') {                             // invert
        push_undo();
        invert(canvas);
        set_status("Inverted");
    }
    else if (op == 'W') {                             // sepia
        push_undo();
        sepia(canvas);
        set_status("Sepia");
    }
    else if (op == 'B') {                             // brighter
        push_undo();
        brightness(canvas, 30);
        set_status("Brighter");
    }
    else if (op == 'K') {                             // darker
        push_undo();
        brightness(canvas, -30);
        set_status("Darker");
    }
    else if (op == 'L') {                             // blur
        push_undo();
        blur(canvas, 2);
        set_status("Blurred");
    }
    else if (op == 'P') {                             // pixelate
        double block = 8;
        if (!read_number(view, "Pixel block size (Enter = 8):", block)) return;
        push_undo();
        pixelate(canvas, (int)block);
        set_status("Pixelated");
    }
    else if (op == 'R') {                             // rotate
        push_undo();
        rotate90(canvas);
        set_status("Rotated 90 degrees: " + std::to_string(canvas.W) + "x" + std::to_string(canvas.H));
    }
}

// ---------------------------------------------------------------------------
// Toolbar (drawn on top of the picture, clickable with the mouse)
// ---------------------------------------------------------------------------

enum Action {
    A_UNDO = 100, A_REDO, A_SAVE, A_OPEN, A_NEW, A_EDIT, A_FILL, A_SMALLER, A_BIGGER
};

struct Button {
    int x, y, w, h;
    int id;                 // 0..12 = a tool, 100.. = an Action
    const char* label;
};

struct Swatch {
    int x, y, w, h;
};

const int MAX_BUTTONS = 40;
Button buttons[MAX_BUTTONS];
int button_n = 0;
Swatch swatches[10];
int toolbar_h = 0;

bool toolbar_visible() {
    return help_state >= 1;
}

void add_button(int& x, int& y, int id, const char* label) {
    int w = text_width(label, 1) + 8;
    if (x + w > view.W - 3 && x > 4) {      // no room left on this row: start a new row
        x = 4;
        y += 16;
    }
    Button b = { x, y, w, 14, id, label };
    buttons[button_n] = b;
    button_n++;
    x += w + 2;
}

void layout_toolbar() {
    button_n = 0;
    int x = 4;
    int y = 3;
    int i = 0;
    while (i < BUTTON_TOOLS) {
        add_button(x, y, i, TOOL_SHORT[i]);
        i++;
    }
    x += 8;                                 // small gap between tools and actions
    add_button(x, y, A_UNDO, "Undo");
    add_button(x, y, A_REDO, "Redo");
    add_button(x, y, A_SAVE, "Save");
    add_button(x, y, A_OPEN, "Open");
    add_button(x, y, A_NEW, "New");
    add_button(x, y, A_EDIT, "Edit");
    add_button(x, y, A_FILL, filled ? "Filled" : "Outline");
    add_button(x, y, A_SMALLER, "-");
    add_button(x, y, A_BIGGER, "+");

    y += 17;                                // palette row
    x = 4;
    i = 0;
    while (i < 10) {
        Swatch s = { x, y, 14, 14 };
        swatches[i] = s;
        x += 17;
        i++;
    }
    toolbar_h = y + 18;
}

bool over_toolbar(Position m) {
    return toolbar_visible() && m.y >= 0 && m.y < toolbar_h && m.x >= 0 && m.x < view.W;
}

bool button_active(const Button& b) {
    if (b.id < 100) return (int)tool == b.id;
    if (b.id == A_EDIT) return edit_mode;
    if (b.id == A_FILL) return filled;
    return false;
}

void toolbar_click(Position m, bool right) {
    int i = 0;
    while (i < 10) {
        const Swatch& s = swatches[i];
        if (m.x >= s.x && m.x < s.x + s.w && m.y >= s.y && m.y < s.y + s.h) {
            if (right) {
                color2 = palette[i];
                set_status("Second colour set");
            }
            else {
                color = palette[i];
                if (tool == T_ERASER) tool = T_PENCIL;
            }
            return;
        }
        i++;
    }
    if (right) return;

    i = 0;
    while (i < button_n) {
        const Button& b = buttons[i];
        if (m.x >= b.x && m.x < b.x + b.w && m.y >= b.y && m.y < b.y + b.h) {
            if (b.id < 100) {
                if (tool == T_CROP) tool = previous_tool;
                select_tool((Tool)b.id);
            }
            else if (b.id == A_UNDO) undo();
            else if (b.id == A_REDO) redo();
            else if (b.id == A_SAVE) do_save();
            else if (b.id == A_OPEN) do_open();
            else if (b.id == A_NEW) do_new();
            else if (b.id == A_EDIT) { edit_mode = !edit_mode; dragging = false; }
            else if (b.id == A_FILL) {
                filled = !filled;
                set_status(filled ? "Shapes are filled" : "Shapes are outlines");
            }
            else if (b.id == A_SMALLER) {
                if (thickness > 1) thickness--;
                set_status("Size " + std::to_string(thickness));
            }
            else if (b.id == A_BIGGER) {
                if (thickness < 50) thickness++;
                set_status("Size " + std::to_string(thickness));
            }
            return;
        }
        i++;
    }
}

void draw_toolbar() {
    RGB bar = {38, 40, 52};
    RGB line_color = {90, 95, 120};
    fill_rect(view, 0, 0, view.W - 1, toolbar_h - 1, bar);
    fill_rect(view, 0, toolbar_h - 1, view.W - 1, toolbar_h - 1, line_color);

    Position m = get_mouse_pos();
    int i = 0;
    while (i < button_n) {
        const Button& b = buttons[i];
        bool hover = (m.x >= b.x && m.x < b.x + b.w && m.y >= b.y && m.y < b.y + b.h);
        RGB bg = {68, 72, 94};
        if (hover) bg = RGB{104, 110, 146};
        if (button_active(b)) bg = RGB{40, 120, 210};
        fill_rect(view, b.x, b.y, b.x + b.w - 1, b.y + b.h - 1, bg);
        text(view, b.label, b.x + 4, b.y + 4, 1, WHITE);
        i++;
    }

    i = 0;
    while (i < 10) {
        const Swatch& s = swatches[i];
        RGB edge = {20, 20, 28};
        if (same_color(palette[i], color)) edge = WHITE;
        fill_rect(view, s.x - 1, s.y - 1, s.x + s.w, s.y + s.h, edge);
        fill_rect(view, s.x, s.y, s.x + s.w - 1, s.y + s.h - 1, palette[i]);
        i++;
    }

    // current main colour and second colour
    int x = swatches[9].x + 26;
    int y = swatches[0].y;
    fill_rect(view, x - 1, y - 1, x + 16, y + 15, WHITE);
    fill_rect(view, x, y, x + 15, y + 14, color);
    text(view, "main", x + 22, y + 4, 1, WHITE);
    x += 62;
    fill_rect(view, x - 1, y - 1, x + 16, y + 15, WHITE);
    fill_rect(view, x, y, x + 15, y + 14, color2);
    text(view, "2nd (right-click a box)", x + 22, y + 4, 1, RGB{170, 175, 200});
}

// ---------------------------------------------------------------------------
// Keyboard
// ---------------------------------------------------------------------------

struct ToolKey {
    int key;
    Tool tool;
};

const ToolKey TOOL_KEYS[] = {
    {'P', T_PENCIL}, {'E', T_ERASER}, {'L', T_LINE}, {'R', T_RECT}, {'C', T_CIRCLE},
    {'T', T_TRIANGLE}, {'A', T_ARC}, {'G', T_POLYGON}, {'F', T_FILL}, {'I', T_PICKER},
    {'X', T_TEXT}, {'B', T_SPRAY}, {'M', T_GRADIENT}
};
const int TOOL_KEY_COUNT = 13;

void handle_draw_keys() {
    // tools
    int i = 0;
    while (i < TOOL_KEY_COUNT) {
        if (is_key_pressed(TOOL_KEYS[i].key)) {
            select_tool(TOOL_KEYS[i].tool);
            return;
        }
        i++;
    }

    // palette: 1..9 then 0
    i = 0;
    while (i < 10) {
        int key;
        if (i < 9) key = '1' + i;
        else key = '0';
        if (is_key_pressed(key)) {
            color = palette[i];
            if (tool == T_ERASER) tool = T_PENCIL;
            return;
        }
        i++;
    }

    // second colour = copy of the main colour
    if (is_key_pressed('U')) {
        color2 = color;
        set_status("Second colour set to the main colour");
        return;
    }

    // custom colour
    if (is_key_pressed('K')) {
        double r = color.r;
        double g = color.g;
        double b = color.b;
        if (!read_number(view, "Red 0-255 (Enter keeps):", r)) return;
        if (!read_number(view, "Green 0-255 (Enter keeps):", g)) return;
        if (!read_number(view, "Blue 0-255 (Enter keeps):", b)) return;
        if (r < 0) r = 0;
        if (r > 255) r = 255;
        if (g < 0) g = 0;
        if (g > 255) g = 255;
        if (b < 0) b = 0;
        if (b > 255) b = 255;
        color.r = (unsigned char)r;
        color.g = (unsigned char)g;
        color.b = (unsigned char)b;
        if (tool == T_ERASER) tool = T_PENCIL;
        set_status("Custom colour set");
        return;
    }

    // brush size
    if (is_key_pressed(45) || is_key_pressed(333)) {          // -
        if (thickness > 1) thickness--;
        set_status("Size " + std::to_string(thickness));
    }
    if (is_key_pressed(61) || is_key_pressed(334)) {          // =  (+)
        if (thickness < 50) thickness++;
        set_status("Size " + std::to_string(thickness));
    }

    // filled / outline
    if (is_key_pressed('D')) {
        filled = !filled;
        set_status(filled ? "Shapes are filled" : "Shapes are outlines");
    }

    // polygon sides or arc sweep
    int change = 0;
    if (is_key_pressed(44)) change = -1;    // ,
    if (is_key_pressed(46)) change = 1;     // .
    if (change != 0) {
        if (tool == T_ARC) {
            arc_sweep += change * 15;
            if (arc_sweep < 15) arc_sweep = 15;
            if (arc_sweep > 360) arc_sweep = 360;
            set_status("Arc sweep " + std::to_string(arc_sweep) + " degrees");
        }
        else {
            poly_sides += change;
            if (poly_sides < 3) poly_sides = 3;
            if (poly_sides > 30) poly_sides = 30;
            set_status("Polygon sides " + std::to_string(poly_sides));
        }
    }
}

// returns true when a key of the edit menu was pressed
bool handle_edit_keys() {
    int i = 0;
    while (i < EDIT_COUNT - 1) {
        if (is_key_pressed(EDIT_KEYS[i])) {
            do_edit(EDIT_KEYS[i]);
            return true;
        }
        i++;
    }
    return false;
}

void handle_keys() {
    if (is_key_pressed(256)) {                       // Esc
        if (tool == T_CROP) tool = previous_tool;
        edit_mode = false;
        dragging = false;
        return;
    }
    if (is_key_pressed(258)) {                       // Tab
        edit_mode = !edit_mode;
        dragging = false;
        return;
    }
    if (edit_mode && handle_edit_keys()) return;     // menu keys come first

    if (is_key_pressed('Q')) { close_display(); return; }
    if (is_key_pressed('Z')) { undo(); return; }
    if (is_key_pressed('Y')) { redo(); return; }
    if (is_key_pressed('S')) { do_save(); return; }
    if (is_key_pressed('O')) { do_open(); return; }
    if (is_key_pressed('N')) { do_new(); return; }
    if (is_key_pressed('H')) {
        help_state = (help_state + 1) % 3;
        return;
    }

    if (!edit_mode) handle_draw_keys();
}

// ---------------------------------------------------------------------------
// Mouse
// ---------------------------------------------------------------------------

int overlay_width(const char* lines[], int count) {
    int widest = 0;
    int i = 0;
    while (i < count) {
        int w = text_width(lines[i], 1);
        if (w > widest) widest = w;
        i++;
    }
    return widest + 10;
}

void edit_menu_click(Position m) {
    int w = overlay_width(EDIT_LINES, EDIT_COUNT);
    if (m.x < 0 || m.x > w) return;
    int item = (m.y - 3) / 10;                       // line 0 is the title
    if (m.y >= 3 && item >= 1 && item < EDIT_COUNT) {
        do_edit(EDIT_KEYS[item - 1]);
    }
}

void handle_mouse() {
    Position m = get_mouse_pos();

    if (is_mouse_right_pressed()) {
        if (!edit_mode && over_toolbar(m)) {
            toolbar_click(m, true);                  // right click on a palette box = second colour
        }
        else {
            dragging = false;                        // cancel whatever is being dragged
        }
        return;
    }

    if (edit_mode && tool != T_CROP) {
        if (is_mouse_left_pressed()) edit_menu_click(m);
        return;
    }

    if (is_mouse_left_pressed()) {
        if (over_toolbar(m)) {
            toolbar_click(m, false);
            return;
        }
        if (inside(m)) {
            if (tool == T_PENCIL || tool == T_ERASER) {
                push_undo();
                dragging = true;
                last_pos = m;
                stroke(m, m);
            }
            else if (tool == T_SPRAY) {
                push_undo();
                dragging = true;
                spray(canvas, m.x, m.y, thickness * 3 + 2, color);
            }
            else if (is_shape_tool(tool) || tool == T_CROP || tool == T_GRADIENT) {
                dragging = true;
                start_pos = m;
            }
            else if (tool == T_FILL) {
                push_undo();
                flood_fill(canvas, m.x, m.y, color, 30);
            }
            else if (tool == T_PICKER) {
                color = get_pixel(canvas, m.x, m.y);
                set_status("Colour picked");
            }
            else if (tool == T_TEXT) {
                std::string s;
                if (read_text(view, "Text:", s) && !s.empty()) {
                    push_undo();
                    text(canvas, s.c_str(), m.x, m.y, text_scale(), color);
                }
            }
            return;
        }
    }

    if (!dragging) return;

    if (tool == T_PENCIL || tool == T_ERASER) {
        if (is_mouse_left_down()) {
            stroke(last_pos, m);
            last_pos = m;
        }
        else {
            dragging = false;
        }
    }
    else if (tool == T_SPRAY) {
        if (is_mouse_left_down()) spray(canvas, m.x, m.y, thickness * 3 + 2, color);
        else dragging = false;
    }
    else if (!is_mouse_left_down()) {                // button released: commit the shape
        dragging = false;
        if (tool == T_CROP) {
            push_undo();
            if (crop(canvas, start_pos.x, start_pos.y, m.x, m.y)) {
                set_status("Cropped to " + std::to_string(canvas.W) + "x" + std::to_string(canvas.H));
            }
            else {
                discard_undo();
                set_status("Crop area too small");
            }
            tool = previous_tool;
        }
        else if (tool == T_GRADIENT) {
            push_undo();
            gradient(canvas, start_pos.x, start_pos.y, m.x, m.y, color, color2);
        }
        else {
            push_undo();
            shape(canvas, shape_kind(tool), start_pos.x, start_pos.y, m.x, m.y,
                  thickness, color, filled, shape_extra());
        }
    }
}

// ---------------------------------------------------------------------------
// Drawing the window contents: canvas + preview + toolbar + status bar + help
// ---------------------------------------------------------------------------

void draw_overlay(const char* lines[], int count) {
    int w = overlay_width(lines, count);
    int top = 0;
    if (toolbar_visible() && lines != EDIT_LINES) top = toolbar_h;   // help text sits under the toolbar
    shade_rect(view, 0, top, w, top + count * 10 + 6, 0.8);
    int i = 0;
    while (i < count) {
        text(view, lines[i], 5, top + 4 + i * 10, 1, WHITE);
        i++;
    }
}

void render() {
    copy_picture(view, canvas);
    layout_toolbar();
    Position m = get_mouse_pos();

    // live preview of the shape being dragged
    if (dragging && is_shape_tool(tool)) {
        shape(view, shape_kind(tool), start_pos.x, start_pos.y, m.x, m.y,
              thickness, color, filled, shape_extra());
    }
    if (dragging && tool == T_GRADIENT) {
        gradient(view, start_pos.x, start_pos.y, m.x, m.y, color, color2);
    }
    if (dragging && tool == T_CROP) {
        rectangle(view, start_pos.x, start_pos.y, m.x, m.y, 1, BLACK, false);
        int x1 = std::min(start_pos.x, m.x) + 1;
        int x2 = std::max(start_pos.x, m.x) - 1;
        int y1 = std::min(start_pos.y, m.y) + 1;
        int y2 = std::max(start_pos.y, m.y) - 1;
        rectangle(view, x1, y1, x2, y2, 1, WHITE, false);
    }
    // brush outline under the mouse
    if ((tool == T_PENCIL || tool == T_ERASER || tool == T_SPRAY) && inside(m) &&
        !edit_mode && !over_toolbar(m)) {
        RGB ring_color = {128, 128, 128};
        int r = brush_size() / 2 + 1;
        if (tool == T_SPRAY) r = thickness * 3 + 2;
        circle(view, m.x, m.y, r, 1, ring_color, false);
    }

    if (toolbar_visible()) draw_toolbar();

    if (help_state >= 1) {
        int H = view.H;
        int W = view.W;
        RGB bar_color = {25, 25, 25};
        fill_rect(view, 0, H - 13, W - 1, H - 1, bar_color);
        fill_rect(view, 2, H - 11, 11, H - 2, WHITE);
        fill_rect(view, 3, H - 10, 10, H - 3, color);

        char info[160];
        snprintf(info, sizeof(info), "%s | size %d | %s | %dx%d | %d,%d | H = help",
                 TOOL_NAMES[tool], thickness, filled ? "filled" : "outline",
                 canvas.W, canvas.H, m.x, m.y);
        text(view, info, 16, H - 10, 1, WHITE);

        if (get_time() < status_until) {
            RGB yellow = {255, 230, 0};
            shade_rect(view, 0, H - 26, W - 1, H - 14, 0.7);
            text(view, status_text.c_str(), 4, H - 23, 1, yellow);
        }
    }

    if (edit_mode) draw_overlay(EDIT_LINES, EDIT_COUNT);
    else if (help_state == 2) draw_overlay(HELP_LINES, HELP_COUNT);
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main(int argc, char** argv) {
    std::srand((unsigned)std::time(NULL));

    bool started = false;
    if (argc > 1) {
        if (load_bmp(loaded, argv[1])) {
            copy_picture(canvas, loaded);
            started = true;
        }
        else {
            std::cout << "Could not load '" << argv[1] << "', starting with a blank canvas.\n";
        }
    }
    if (!started) new_canvas(800, 600);

    int i = 0;
    while (i < HELP_COUNT) {
        std::cout << HELP_LINES[i] << "\n";
        i++;
    }
    std::cout << "\nTip: run  paint_app picture.bmp  to open a picture at start.\n";

    set_status("Welcome! Click a tool, or press H for help");
    render();
    while (display(view, 60)) {
        handle_keys();
        handle_mouse();
        render();
    }
    return 0;
}
