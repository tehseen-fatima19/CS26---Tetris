// Roll number: BSCS26078
#include "picture.h"
#include "helper.h"
#include "gfx.h"
#include "game.h"
#include <iostream>
using namespace std;

Picture img;   // Draw everything into this Picture and display() will show it in a window.
Game game;     // the whole state of the game

const int CELL = 30;   // size of one block in pixels

// colour of each piece: I O T S Z J L (index 0 is empty)
static const RGB COLORS[PIECES + 1] = {
    {0, 0, 0},
    {0, 205, 235}, {250, 210, 40}, {170, 80, 210}, {80, 205, 95},
    {235, 65, 75}, {65, 105, 235}, {250, 150, 45}
};

void draw_block(int col, int row, RGB c) {
    int x = col * CELL, y = row * CELL;
    fill_rect(img, x, y, x + CELL - 1, y + CELL - 1, RGB{0, 0, 0});
    fill_rect(img, x + 2, y + 2, x + CELL - 3, y + CELL - 3, c);
}

int main() {
    img.W = COLS * CELL;     // 300
    img.H = ROWS * CELL;     // 600
    cout << "Tetris: arrows move, Up rotate, Space hard drop, R restart, Q quit\n";

    game_reset(game);
    double last_drop = 0;

    while (display(img, 60)) {
        double now = get_time();
        if (is_key_pressed('Q')) close_display();

        if (game.over) {
            if (is_key_pressed('R')) game_reset(game);
        }
        else if (game.clearing) {
            game_finish_clear(game);       // remove full rows at once
        }
        else {
            if (is_key_pressed(263)) game_move(game, -1);    // left arrow
            if (is_key_pressed(262)) game_move(game, 1);     // right arrow
            if (is_key_pressed(265)) game_rotate(game, 1);   // up arrow
            if (is_key_pressed(32)) game_hard_drop(game, now);   // space
            if (now - last_drop >= game_fall_interval(game)) {   // gravity
                game_step_down(game, now);
                last_drop = now;
            }
        }

        // ---------------- draw ----------------
        fill_rect(img, 0, 0, img.W - 1, img.H - 1, RGB{20, 24, 48});
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                if (game.grid[r][c] != 0) draw_block(c, r, COLORS[game.grid[r][c]]);

        if (!game.over && !game.clearing) {
            int cells[4][2];
            piece_cells(game.cur, game.rot, cells);
            for (int i = 0; i < 4; i++)
                draw_block(game.px + cells[i][0], game.py + cells[i][1], COLORS[game.cur + 1]);
        }
        if (game.over) text(img, "GAME OVER  R", 40, 280, 3, RGB{255, 90, 100});
    }
    return 0;
}
