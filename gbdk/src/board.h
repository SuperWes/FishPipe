#ifndef FISH_PIPE_BOARD_H
#define FISH_PIPE_BOARD_H

#include <stdbool.h>
#include <stdint.h>

#define BOARD_WIDTH 4u
#define BOARD_HEIGHT 6u
#define BOARD_CELLS (BOARD_WIDTH * BOARD_HEIGHT)

#define PIECE_EMPTY 0xffu

typedef enum PipePiece {
    PIECE_HORIZONTAL = 0,
    PIECE_VERTICAL = 1,
    PIECE_DOWN_RIGHT = 2,
    PIECE_DOWN_LEFT = 3,
    PIECE_UP_RIGHT = 4,
    PIECE_UP_LEFT = 5,
    PIECE_JUNK = 6,
    PIECE_COUNT = 7
} PipePiece;

typedef enum PipeDirection {
    PIPE_LEFT = 1u,
    PIPE_RIGHT = 2u,
    PIPE_UP = 4u,
    PIPE_DOWN = 8u
} PipeDirection;

typedef struct Board {
    /* Row zero is the bottom of the playfield. */
    uint8_t cells[BOARD_HEIGHT][BOARD_WIDTH];
} Board;

void board_reset(Board *board);
uint8_t board_piece_openings(uint8_t piece);
uint8_t board_rotate_piece(uint8_t piece);
uint8_t board_column_height(const Board *board, uint8_t column);
bool board_place(Board *board, uint8_t column, uint8_t piece);
bool board_first_occupied_in_row(
    const Board *board,
    uint8_t row,
    uint8_t *cell_index
);

/*
 * Traces a deterministic two-port route from the left edge of start_row.
 * Every valid connected cell is appended to path as row * width + column.
 * Tracing stops at an edge, empty cell, mismatched opening, repeated cell,
 * or path_capacity. end_direction receives the final valid pipe's outgoing
 * direction, or zero when no pipe was entered. exited_right reports whether
 * the route left through the far side of the board. Output pointers may be
 * NULL. The board is never mutated while tracing.
 */
uint8_t board_trace_route(
    const Board *board,
    uint8_t start_row,
    uint8_t *path,
    uint8_t path_capacity,
    uint8_t *end_direction,
    bool *exited_right
);

void board_clear_path(Board *board, const uint8_t *path, uint8_t path_length);
void board_clear_path_and_adjacent_junk(
    Board *board,
    const uint8_t *path,
    uint8_t path_length
);
void board_compact(Board *board);

#endif
