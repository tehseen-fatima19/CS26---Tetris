// Roll number: BSCS26078
#include "picture.h"
#include "helper.h"
#include "gfx.h"
#include "game.h"
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <cstdio>
using namespace std;

Picture img;
Game game;

const int CELL = 30;
const int BOARD_X = 20, BOARD_Y = 20;
const int PANEL_X = 345;
const int WIN_W = 540, WIN_H = 640;

enum Screen { MENU, PLAYING, PAUSED };

static const RGB COLORS[PIECES + 1] = {
    {0, 0, 0},
    {0, 205, 235},
    {250, 210, 40},
    {170, 80, 210},
    {80, 205, 95},
    {235, 65, 75},
    {65, 105, 235},
    {250, 150, 45}
};
static const RGB WHITE = {245, 245, 250};
static const RGB GREY = {150, 160, 185};
static const RGB GOLD = {255, 200, 60};
static const RGB PANEL = {28, 34, 62};

int high_score = 0;   // loaded from highscore.txt

void load_high_score() {
    ifstream f("highscore.txt");
    if (f) f >> high_score;
}

void save_high_score() {
    ofstream f("highscore.txt");
    if (f) f << high_score;
}

RGB lighter(RGB c, int d) {
    RGB r;
    r.r = (unsigned char)(c.r + d > 255 ? 255 : c.r + d);
    r.g = (unsigned char)(c.g + d > 255 ? 255 : c.g + d);
    r.b = (unsigned char)(c.b + d > 255 ? 255 : c.b + d);
    return r;
}

RGB darker(RGB c, int d) {
    RGB r;
    r.r = (unsigned char)(c.r - d < 0 ? 0 : c.r - d);
    r.g = (unsigned char)(c.g - d < 0 ? 0 : c.g - d);
    r.b = (unsigned char)(c.b - d < 0 ? 0 : c.b - d);
    return r;
}

void draw_block(int x, int y, int size, RGB c) {
    int e = size / 8;
    if (e < 2) e = 2;
    fill_rect(img, x, y, x + size - 1, y + size - 1, c);
    fill_rect(img, x, y, x + size - 1, y + e - 1, lighter(c, 70));
    fill_rect(img, x, y, x + e - 1, y + size - 1, lighter(c, 45));
    fill_rect(img, x, y + size - e, x + size - 1, y + size - 1, darker(c, 70));
    fill_rect(img, x + size - e, y, x + size - 1, y + size - 1, darker(c, 50));
}

void draw_piece_in_box(int piece, int bx, int by, int bw, int bh, int size) {
    if (piece < 0) return;
    int cells[4][2];
    piece_cells(piece, 0, cells);
    int min_x = 9, max_x = 0, min_y = 9, max_y = 0;
    for (int i = 0; i < 4; i++) {
        if (cells[i][0] < min_x) min_x = cells[i][0];
        if (cells[i][0] > max_x) max_x = cells[i][0];
        if (cells[i][1] < min_y) min_y = cells[i][1];
        if (cells[i][1] > max_y) max_y = cells[i][1];
    }
    int w = (max_x - min_x + 1) * size;
    int h = (max_y - min_y + 1) * size;
    int ox = bx + (bw - w) / 2;
    int oy = by + (bh - h) / 2;
    for (int i = 0; i < 4; i++)
        draw_block(ox + (cells[i][0] - min_x) * size, oy + (cells[i][1] - min_y) * size, size, COLORS[piece + 1]);
}

void draw_panel_box(int x, int y, int w, int h, const char* title) {
    fill_rect(img, x, y, x + w - 1, y + h - 1, PANEL);
    rect_outline(img, x, y, x + w - 1, y + h - 1, 2, RGB{60, 72, 120});
    text(img, title, x + 12, y + 10, 2, GREY);
}

void draw_number_box(int y, const char* title, int value, RGB color) {
    draw_panel_box(PANEL_X, y, 175, 62, title);
    char buf[32];
    sprintf(buf, "%d", value);
    text(img, buf, PANEL_X + 12, y + 33, 3, color);
}

void draw_board(double now) {
    int bx = BOARD_X, by = BOARD_Y;
    int bw = COLS * CELL, bh = ROWS * CELL;
    fill_rect(img, bx - 6, by - 6, bx + bw + 5, by + bh + 5, RGB{70, 82, 140});
    fill_rect(img, bx - 3, by - 3, bx + bw + 2, by + bh + 2, RGB{14, 17, 34});
    fill_rect(img, bx, by, bx + bw - 1, by + bh - 1, RGB{18, 22, 44});
    for (int c = 1; c < COLS; c++) fill_rect(img, bx + c * CELL, by, bx + c * CELL, by + bh - 1, RGB{28, 33, 62});
    for (int r = 1; r < ROWS; r++) fill_rect(img, bx, by + r * CELL, bx + bw - 1, by + r * CELL, RGB{28, 33, 62});

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (game.grid[r][c] != 0)
                draw_block(bx + c * CELL, by + r * CELL, CELL, COLORS[game.grid[r][c]]);
        }
    }

    if (game.clearing) {
        double t = (now - game.clear_start) * 14;
        bool on = ((int)t) % 2 == 0;
        for (int r = 0; r < ROWS; r++) {
            if (game.full[r])
                blend_rect(img, bx, by + r * CELL, bx + bw - 1, by + r * CELL + CELL - 1, WHITE, on ? 0.85 : 0.35);
        }
        return;
    }

    if (game.over) return;

    int cells[4][2];
    piece_cells(game.cur, game.rot, cells);

    int gy = game_ghost_y(game);
    for (int i = 0; i < 4; i++) {
        int x = bx + (game.px + cells[i][0]) * CELL;
        int y = by + (gy + cells[i][1]) * CELL;
        if (gy + cells[i][1] >= 0) {
            blend_rect(img, x, y, x + CELL - 1, y + CELL - 1, COLORS[game.cur + 1], 0.22);
            rect_outline(img, x, y, x + CELL - 1, y + CELL - 1, 2, darker(COLORS[game.cur + 1], 20));
        }
    }
    for (int i = 0; i < 4; i++) {
        int row = game.py + cells[i][1];
        if (row >= 0)
            draw_block(bx + (game.px + cells[i][0]) * CELL, by + row * CELL, CELL, COLORS[game.cur + 1]);
    }
}

void draw_side_panel() {
    draw_panel_box(PANEL_X, 20, 175, 110, "NEXT");
    draw_piece_in_box(game.next, PANEL_X, 40, 175, 90, 22);
    draw_panel_box(PANEL_X, 145, 175, 110, "HOLD");
    draw_piece_in_box(game.hold, PANEL_X, 165, 175, 90, 22);
    draw_number_box(270, "SCORE", game.score, WHITE);
    draw_number_box(342, "LEVEL", game.level, RGB{120, 220, 255});
    draw_number_box(414, "LINES", game.lines, RGB{130, 235, 150});
    draw_number_box(486, "BEST", high_score, GOLD);
    text(img, "P PAUSE", PANEL_X, 566, 1, GREY);
    text(img, "ESC MENU    Q QUIT", PANEL_X, 580, 1, GREY);
}

void centre_text(const char* s, int cx, int y, int scale, RGB c) {
    text(img, s, cx - text_width(s, scale) / 2, y, scale, c);
}

void draw_overlay(const char* title, RGB title_color, const char* line1, const char* line2) {
    int bx = BOARD_X, by = BOARD_Y, bw = COLS * CELL, bh = ROWS * CELL;
    blend_rect(img, bx, by, bx + bw - 1, by + bh - 1, RGB{5, 6, 15}, 0.78);
    int cx = bx + bw / 2;
    centre_text(title, cx, by + 220, 5, title_color);
    centre_text(line1, cx, by + 300, 2, WHITE);
    centre_text(line2, cx, by + 330, 2, GREY);
}

struct Faller {
    double x, y, speed;
    int piece;
};
Faller fallers[14];   // blocks falling in the menu

void init_fallers() {
    for (int i = 0; i < 14; i++) {
        fallers[i].x = rand() % (WIN_W - 60);
        fallers[i].y = rand() % WIN_H - 100;
        fallers[i].speed = 0.6 + (rand() % 100) / 60.0;
        fallers[i].piece = rand() % PIECES;
    }
}

void update_fallers() {
    for (int i = 0; i < 14; i++) {
        fallers[i].y += fallers[i].speed;
        if (fallers[i].y > WIN_H + 20) {
            fallers[i].y = -100;
            fallers[i].x = rand() % (WIN_W - 60);
            fallers[i].piece = rand() % PIECES;
        }
    }
}

bool in_box(int x, int y, int x1, int y1, int x2, int y2) {
    return x >= x1 && x <= x2 && y >= y1 && y <= y2;
}

bool menu_frame() {
    vertical_gradient(img, RGB{12, 14, 36}, RGB{38, 24, 70});
    update_fallers();
    for (int i = 0; i < 14; i++) {
        int cells[4][2];
        piece_cells(fallers[i].piece, 0, cells);
        for (int k = 0; k < 4; k++) {
            int x = (int)fallers[i].x + cells[k][0] * 18;
            int y = (int)fallers[i].y + cells[k][1] * 18;
            draw_block(x, y, 18, darker(COLORS[fallers[i].piece + 1], 55));
        }
    }
    const char* letters = "TETRIS";
    int scale = 9;
    int total = text_width(letters, scale);
    int x = WIN_W / 2 - total / 2;
    for (int i = 0; i < 6; i++) {
        char one[2] = {letters[i], 0};
        text(img, one, x + 3, 83, scale, RGB{0, 0, 0});
        text(img, one, x, 80, scale, COLORS[(i + 1) % 7 + 1]);
        x += 6 * scale;
    }
    centre_text("THE CLASSIC BLOCK GAME", WIN_W / 2, 160, 2, GREY);

    Position m = get_mouse_pos();
    int bx1 = 170, by1 = 230, bx2 = 370, by2 = 290;
    bool hover = in_box(m.x, m.y, bx1, by1, bx2, by2);
    fill_rect(img, bx1, by1, bx2, by2, hover ? RGB{255, 215, 90} : GOLD);
    rect_outline(img, bx1, by1, bx2, by2, 3, RGB{255, 245, 200});
    centre_text("PLAY", WIN_W / 2, by1 + 20, 3, RGB{40, 30, 10});
    centre_text("OR PRESS ENTER", WIN_W / 2, by2 + 14, 1, GREY);

    blend_rect(img, 60, 340, 480, 560, RGB{5, 6, 15}, 0.88);
    rect_outline(img, 60, 340, 480, 560, 2, RGB{60, 72, 120});
    centre_text("CONTROLS", WIN_W / 2, 352, 2, GOLD);
    const char* left[8] = {"LEFT RIGHT", "UP OR X", "Z", "DOWN", "SPACE", "C", "P", "ESC"};
    const char* right[8] = {"MOVE", "ROTATE", "ROTATE BACK", "SOFT DROP", "HARD DROP", "HOLD PIECE", "PAUSE", "MENU"};
    for (int i = 0; i < 8; i++) {
        text(img, left[i], 90, 388 + i * 20, 2, WHITE);
        text(img, right[i], 270, 388 + i * 20, 2, GREY);
    }
    centre_text("TEHSEEN FATIMA   BSCS26078", WIN_W / 2, 600, 1, GREY);

    return is_key_pressed(257) || (hover && is_mouse_left_pressed());
}

void start_game(double now, double& last_drop) {
    game_reset(game);
    last_drop = now;
}

int main() {
    img.W = WIN_W;
    img.H = WIN_H;
    load_high_score();
    init_fallers();
    cout << "Tetris: arrows move, Up/X rotate, Z rotate back, Space hard drop, C hold, P pause, Esc menu, Q quit\n";

    Screen screen = MENU;
    double last_drop = 0;
    double next_left = 0, next_right = 0, next_soft = 0;
    bool score_saved = false;

    while (display(img, 60)) {
        double now = get_time();

        if (is_key_pressed('Q')) {
            close_display();
            continue;
        }

        if (screen == MENU) {
            if (menu_frame()) {
                start_game(now, last_drop);
                score_saved = false;
                screen = PLAYING;
            }
            continue;
        }

        if (is_key_pressed(256)) {
            screen = MENU;
            continue;
        }

        if (screen == PLAYING && !game.over) {
            if (is_key_pressed('P')) {
                screen = PAUSED;
            }
        } else if (screen == PAUSED) {
            if (is_key_pressed('P')) {
                screen = PLAYING;
                last_drop = now;
            }
        }

        if (game.over) {
            if (!score_saved) {
                save_high_score();
                score_saved = true;
            }
            if (is_key_pressed('R') || is_key_pressed(257)) {
                start_game(now, last_drop);
                score_saved = false;
                screen = PLAYING;
            }
        }

        if (screen == PLAYING && !game.over) {
            if (game.clearing) {
                if (now - game.clear_start >= 0.35) {
                    game_finish_clear(game);
                    last_drop = now;
                }
            } else {
                if (is_key_pressed(263) || is_key_pressed('A')) { game_move(game, -1); next_left = now + 0.17; }
                else if ((is_key_down(263) || is_key_down('A')) && now >= next_left) { game_move(game, -1); next_left = now + 0.05; }
                if (is_key_pressed(262) || is_key_pressed('D')) { game_move(game, 1); next_right = now + 0.17; }
                else if ((is_key_down(262) || is_key_down('D')) && now >= next_right) { game_move(game, 1); next_right = now + 0.05; }

                if (is_key_pressed(265) || is_key_pressed('X') || is_key_pressed('W')) game_rotate(game, 1);
                if (is_key_pressed('Z')) game_rotate(game, -1);
                if (is_key_pressed('C')) game_hold(game);

                if (is_key_pressed(32)) {
                    int rows = game_hard_drop(game, now);
                    game.score += rows * 2;
                    last_drop = now;
                } else if ((is_key_down(264) || is_key_down('S')) && now >= next_soft) {
                    if (game_step_down(game, now)) game.score += 1;
                    next_soft = now + 0.04;
                    last_drop = now;
                }

                if (now - last_drop >= game_fall_interval(game)) {
                    game_step_down(game, now);
                    last_drop = now;
                }
            }
            if (game.score > high_score) high_score = game.score;
        }

        vertical_gradient(img, RGB{12, 14, 36}, RGB{26, 20, 52});
        draw_board(now);
        draw_side_panel();
        if (game.over) {
            draw_overlay("GAME OVER", RGB{255, 90, 100}, "PRESS R TO PLAY AGAIN", "ESC FOR MENU");
        } else if (screen == PAUSED) {
            draw_overlay("PAUSED", GOLD, "PRESS P TO RESUME", "ESC FOR MENU");
        }
    }

    save_high_score();
    return 0;
}
