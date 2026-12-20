// Roll number: BSCS26078
#include "picture.h"
#include "helper.h"
#include "gfx.h"
#include "game.h"
#include <iostream>
#include <cstdio>
using namespace std;

Picture img;
Game game;

const int CELL = 30;
const int BOARD_X = 20, BOARD_Y = 20;
const int PANEL_X = 345;

// index 0 is empty, then I O T S Z J L
static const RGB COLORS[PIECES + 1] = {
    {0, 0, 0},
    {0, 205, 235}, {250, 210, 40}, {170, 80, 210}, {80, 205, 95},
    {235, 65, 75}, {65, 105, 235}, {250, 150, 45}
};
static const RGB WHITE = {245, 245, 250};
static const RGB GREY = {150, 160, 185};

void draw_block(int x, int y, int size, RGB c) {
    fill_rect(img, x, y, x + size - 1, y + size - 1, RGB{0, 0, 0});
    fill_rect(img, x + 1, y + 1, x + size - 2, y + size - 2, c);
    fill_rect(img, x + 1, y + 1, x + size - 2, y + 3, RGB{255, 255, 255});
    fill_rect(img, x + 1, y + 1, x + 3, y + size - 2, RGB{255, 255, 255});
    fill_rect(img, x + 4, y + 4, x + size - 5, y + size - 5, c);
}

void draw_board() {
    int bw = COLS * CELL, bh = ROWS * CELL;
    fill_rect(img, BOARD_X - 4, BOARD_Y - 4, BOARD_X + bw + 3, BOARD_Y + bh + 3, RGB{70, 82, 140});
    fill_rect(img, BOARD_X, BOARD_Y, BOARD_X + bw - 1, BOARD_Y + bh - 1, RGB{18, 22, 44});

    RGB grid_color = {32, 38, 70};
    for (int c = 1; c < COLS; c++)
        fill_rect(img, BOARD_X + c * CELL, BOARD_Y, BOARD_X + c * CELL, BOARD_Y + bh - 1, grid_color);
    for (int r = 1; r < ROWS; r++)
        fill_rect(img, BOARD_X, BOARD_Y + r * CELL, BOARD_X + bw - 1, BOARD_Y + r * CELL, grid_color);

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (game.grid[r][c] != 0)
                draw_block(BOARD_X + c * CELL, BOARD_Y + r * CELL, CELL, COLORS[game.grid[r][c]]);

    if (!game.over) {
        int cells[4][2];
        piece_cells(game.cur, game.rot, cells);
        for (int i = 0; i < 4; i++) {
            int row = game.py + cells[i][1];
            if (row >= 0)
                draw_block(BOARD_X + (game.px + cells[i][0]) * CELL, BOARD_Y + row * CELL, CELL, COLORS[game.cur + 1]);
        }
    }
}

void draw_number(const char* title, int value, int y) {
    char buf[32];
    sprintf(buf, "%d", value);
    text(img, title, PANEL_X, y, 2, GREY);
    text(img, buf, PANEL_X, y + 24, 3, WHITE);
}

void draw_panel() {
    text(img, "NEXT", PANEL_X, 20, 2, GREY);
    int cells[4][2];
    piece_cells(game.next, 0, cells);
    for (int i = 0; i < 4; i++)
        draw_block(PANEL_X + cells[i][0] * 22, 55 + cells[i][1] * 22, 22, COLORS[game.next + 1]);

    draw_number("SCORE", game.score, 200);
    draw_number("LEVEL", game.level, 290);
    draw_number("LINES", game.lines, 380);
    text(img, "R RESTART   Q QUIT", PANEL_X, 560, 1, GREY);
}

int main() {
    img.W = 540;
    img.H = 640;
    cout << "Tetris: arrows move, Up/Z rotate, Down soft drop, Space hard drop, R restart, Q quit\n";

    game_reset(game);
    double last_drop = 0;
    double next_left = 0, next_right = 0, next_soft = 0;

    while (display(img, 60)) {
        double now = get_time();

        if (is_key_pressed('Q')) {
            close_display();
        }

        if (game.over) {
            if (is_key_pressed('R')) {
                game_reset(game);
                last_drop = now;
            }
        }
        else if (game.clearing) {
            if (now - game.clear_start >= 0.3) {
                game_finish_clear(game);
                last_drop = now;
            }
        }
        else {
            if (is_key_pressed(263)) { game_move(game, -1); next_left = now + 0.17; }
            else if (is_key_down(263) && now >= next_left) { game_move(game, -1); next_left = now + 0.05; }
            if (is_key_pressed(262)) { game_move(game, 1); next_right = now + 0.17; }
            else if (is_key_down(262) && now >= next_right) { game_move(game, 1); next_right = now + 0.05; }

            if (is_key_pressed(265)) game_rotate(game, 1);
            if (is_key_pressed('Z')) game_rotate(game, -1);

            if (is_key_pressed(32)) {
                game.score += 2 * game_hard_drop(game, now);
                last_drop = now;
            }
            else if (is_key_down(264) && now >= next_soft) {
                if (game_step_down(game, now)) game.score += 1;
                next_soft = now + 0.04;
                last_drop = now;
            }
            if (now - last_drop >= game_fall_interval(game)) {
                game_step_down(game, now);
                last_drop = now;
            }
        }

        vertical_gradient(img, RGB{12, 14, 36}, RGB{26, 20, 52});
        draw_board();
        draw_panel();
        if (game.clearing) {
            for (int r = 0; r < ROWS; r++)
                if (game.full[r])
                    blend_rect(img, BOARD_X, BOARD_Y + r * CELL, BOARD_X + COLS * CELL - 1, BOARD_Y + r * CELL + CELL - 1, WHITE, 0.8);
        }
        if (game.over) {
            blend_rect(img, BOARD_X, BOARD_Y, BOARD_X + COLS * CELL - 1, BOARD_Y + ROWS * CELL - 1, RGB{5, 6, 15}, 0.75);
            text(img, "GAME OVER", BOARD_X + 30, 260, 4, RGB{255, 90, 100});
            text(img, "R TO RESTART", BOARD_X + 60, 320, 2, WHITE);
        }
    }
    return 0;
}
