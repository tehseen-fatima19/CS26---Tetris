// Roll number: BSCS26078
#ifndef GAME_H
#define GAME_H

const int COLS = 10;
const int ROWS = 20;
const int PIECES = 7;   // I O T S Z J L

struct Game {
    int grid[ROWS][COLS];   // 0 = empty, 1..7 = colour of the locked block
    int cur, rot, px, py;   // falling piece, its rotation (0..3) and top-left position
    int next;               // next piece
    int hold;               // held piece (-1 = none)
    bool hold_used;         // true after one hold until the next piece locks
    bool over;
    int score, lines, level;
    int bag[PIECES], bag_pos;   // 7-bag random generator
    bool clearing;              // true while full rows flash before they are removed
    double clear_start;
    bool full[ROWS];
};

void   game_reset(Game& g);
void   piece_cells(int piece, int rot, int cells[4][2]);   // 4 blocks as (x, y) inside the piece box
bool   game_fits(const Game& g, int piece, int rot, int x, int y);
bool   game_move(Game& g, int dx);
bool   game_rotate(Game& g, int dir);                       // dir = +1 clockwise, -1 counter clockwise
bool   game_step_down(Game& g, double now);                 // false if the piece landed (and was locked)
int    game_hard_drop(Game& g, double now);                 // returns the rows dropped
void   game_hold(Game& g);
int    game_ghost_y(const Game& g);
void   game_finish_clear(Game& g);                          // removes the flashing rows and scores them
double game_fall_interval(const Game& g);

#endif // GAME_H
