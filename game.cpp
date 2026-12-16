// Roll number: BSCS26078
#include "game.h"
#include <cstdlib>
#include <ctime>

// Shapes in their start rotation, inside an n x n box.
static const int SIZE[PIECES] = {4, 2, 3, 3, 3, 3, 3};
static const char* SHAPE[PIECES][4] = {
    {"....", "####", "....", "...."},   // I
    {"##", "##", "", ""},               // O
    {".#.", "###", "...", ""},          // T
    {".##", "##.", "...", ""},          // S
    {"##.", ".##", "...", ""},          // Z
    {"#..", "###", "...", ""},          // J
    {"..#", "###", "...", ""}           // L
};

void piece_cells(int piece, int rot, int cells[4][2]) {
    int n = SIZE[piece];
    bool a[4][4];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            a[r][c] = (r < n && c < n && SHAPE[piece][r][c] == '#');
    // rotate clockwise 'rot' times: new[r][c] = old[n-1-c][r]
    for (int k = 0; k < rot; k++) {
        bool b[4][4] = {};
        for (int r = 0; r < n; r++)
            for (int c = 0; c < n; c++)
                b[r][c] = a[n - 1 - c][r];
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 4; c++)
                a[r][c] = b[r][c];
    }
    int count = 0;
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            if (a[r][c] && count < 4) {
                cells[count][0] = c;
                cells[count][1] = r;
                count++;
            }
        }
    }
}

bool game_fits(const Game& g, int piece, int rot, int x, int y) {
    int cells[4][2];
    piece_cells(piece, rot, cells);
    for (int i = 0; i < 4; i++) {
        int cx = x + cells[i][0];
        int cy = y + cells[i][1];
        if (cx < 0 || cx >= COLS || cy >= ROWS) return false;
        if (cy >= 0 && g.grid[cy][cx] != 0) return false;
    }
    return true;
}

static void refill_bag(Game& g) {
    for (int i = 0; i < PIECES; i++) g.bag[i] = i;
    for (int i = PIECES - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int t = g.bag[i];
        g.bag[i] = g.bag[j];
        g.bag[j] = t;
    }
    g.bag_pos = 0;
}

static int take_from_bag(Game& g) {
    if (g.bag_pos >= PIECES) refill_bag(g);
    return g.bag[g.bag_pos++];
}

static void spawn(Game& g) {
    g.cur = g.next;
    g.next = take_from_bag(g);
    g.rot = 0;
    int cells[4][2];
    piece_cells(g.cur, 0, cells);
    int min_row = 3, min_col = 3, max_col = 0;
    for (int i = 0; i < 4; i++) {
        if (cells[i][1] < min_row) min_row = cells[i][1];
        if (cells[i][0] < min_col) min_col = cells[i][0];
        if (cells[i][0] > max_col) max_col = cells[i][0];
    }
    g.px = (COLS - (max_col - min_col + 1)) / 2 - min_col;
    g.py = -min_row;
    g.hold_used = false;
    if (!game_fits(g, g.cur, g.rot, g.px, g.py)) g.over = true;
}

void game_reset(Game& g) {
    for (int r = 0; r < ROWS; r++) {
        g.full[r] = false;
        for (int c = 0; c < COLS; c++) g.grid[r][c] = 0;
    }
    srand((unsigned)time(0));
    g.score = 0;
    g.lines = 0;
    g.level = 1;
    g.over = false;
    g.clearing = false;
    g.clear_start = 0;
    g.hold = -1;
    g.hold_used = false;
    refill_bag(g);
    g.next = take_from_bag(g);
    spawn(g);
}

bool game_move(Game& g, int dx) {
    if (g.over || g.clearing) return false;
    if (!game_fits(g, g.cur, g.rot, g.px + dx, g.py)) return false;
    g.px += dx;
    return true;
}

bool game_rotate(Game& g, int dir) {
    if (g.over || g.clearing) return false;
    int nr = (g.rot + dir + 4) % 4;
    // wall kicks: try the spot itself, then shift sideways, then up
    static const int kicks[8][2] = {{0, 0}, {-1, 0}, {1, 0}, {-2, 0}, {2, 0}, {0, -1}, {-1, -1}, {1, -1}};
    for (int i = 0; i < 8; i++) {
        if (game_fits(g, g.cur, nr, g.px + kicks[i][0], g.py + kicks[i][1])) {
            g.rot = nr;
            g.px += kicks[i][0];
            g.py += kicks[i][1];
            return true;
        }
    }
    return false;
}

static void lock_piece(Game& g, double now) {
    int cells[4][2];
    piece_cells(g.cur, g.rot, cells);
    for (int i = 0; i < 4; i++) {
        int cx = g.px + cells[i][0];
        int cy = g.py + cells[i][1];
        if (cy < 0) { g.over = true; return; }
        g.grid[cy][cx] = g.cur + 1;
    }
    bool any = false;
    for (int r = 0; r < ROWS; r++) {
        bool f = true;
        for (int c = 0; c < COLS; c++)
            if (g.grid[r][c] == 0) f = false;
        g.full[r] = f;
        if (f) any = true;
    }
    if (any) {
        g.clearing = true;
        g.clear_start = now;
    } else {
        spawn(g);
    }
}

bool game_step_down(Game& g, double now) {
    if (g.over || g.clearing) return false;
    if (game_fits(g, g.cur, g.rot, g.px, g.py + 1)) {
        g.py++;
        return true;
    }
    lock_piece(g, now);
    return false;
}

int game_ghost_y(const Game& g) {
    int y = g.py;
    while (game_fits(g, g.cur, g.rot, g.px, y + 1)) y++;
    return y;
}

int game_hard_drop(Game& g, double now) {
    if (g.over || g.clearing) return 0;
    int dropped = 0;
    while (game_fits(g, g.cur, g.rot, g.px, g.py + 1)) {
        g.py++;
        dropped++;
    }
    lock_piece(g, now);
    return dropped;
}

void game_hold(Game& g) {
    if (g.over || g.clearing || g.hold_used) return;
    if (g.hold < 0) {
        g.hold = g.cur;
        spawn(g);
    } else {
        int t = g.hold;
        g.hold = g.cur;
        g.cur = t;
        g.rot = 0;
        int cells[4][2];
        piece_cells(g.cur, 0, cells);
        int min_row = 3, min_col = 3, max_col = 0;
        for (int i = 0; i < 4; i++) {
            if (cells[i][1] < min_row) min_row = cells[i][1];
            if (cells[i][0] < min_col) min_col = cells[i][0];
            if (cells[i][0] > max_col) max_col = cells[i][0];
        }
        g.px = (COLS - (max_col - min_col + 1)) / 2 - min_col;
        g.py = -min_row;
    }
    g.hold_used = true;
}

void game_finish_clear(Game& g) {
    int removed = 0;
    int write = ROWS - 1;
    for (int r = ROWS - 1; r >= 0; r--) {
        if (g.full[r]) {
            removed++;
        } else {
            if (write != r)
                for (int c = 0; c < COLS; c++) g.grid[write][c] = g.grid[r][c];
            write--;
        }
    }
    while (write >= 0) {
        for (int c = 0; c < COLS; c++) g.grid[write][c] = 0;
        write--;
    }
    for (int r = 0; r < ROWS; r++) g.full[r] = false;
    static const int points[5] = {0, 100, 300, 500, 800};
    g.score += points[removed] * g.level;
    g.lines += removed;
    g.level = g.lines / 10 + 1;
    g.clearing = false;
    spawn(g);
}

double game_fall_interval(const Game& g) {
    double t = 0.8 - (g.level - 1) * 0.07;
    if (t < 0.08) t = 0.08;
    return t;
}
