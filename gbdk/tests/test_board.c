#include "board.h"

#include <assert.h>
#include <stdio.h>

static void test_place_and_height(void) {
    Board board;
    uint8_t row;

    board_reset(&board);
    assert(board_column_height(&board, 0u) == 0u);

    for (row = 0u; row < BOARD_HEIGHT; ++row) {
        assert(board_place(&board, 0u, PIECE_HORIZONTAL));
        assert(board_column_height(&board, 0u) == (uint8_t)(row + 1u));
    }

    assert(!board_place(&board, 0u, PIECE_VERTICAL));
}

static void test_rotation(void) {
    assert(board_rotate_piece(PIECE_HORIZONTAL) == PIECE_VERTICAL);
    assert(board_rotate_piece(PIECE_VERTICAL) == PIECE_HORIZONTAL);

    assert(board_rotate_piece(PIECE_DOWN_RIGHT) == PIECE_DOWN_LEFT);
    assert(board_rotate_piece(PIECE_DOWN_LEFT) == PIECE_UP_LEFT);
    assert(board_rotate_piece(PIECE_UP_LEFT) == PIECE_UP_RIGHT);
    assert(board_rotate_piece(PIECE_UP_RIGHT) == PIECE_DOWN_RIGHT);
    assert(board_rotate_piece(PIECE_JUNK) == PIECE_JUNK);
    assert(board_piece_openings(PIECE_JUNK) == 0u);
}

static void test_first_occupied_in_row(void) {
    Board board;
    uint8_t cell_index;

    board_reset(&board);
    assert(!board_first_occupied_in_row(&board, 2u, &cell_index));

    board.cells[2][2] = PIECE_VERTICAL;
    assert(board_first_occupied_in_row(&board, 2u, &cell_index));
    assert(cell_index == 10u);

    board.cells[2][0] = PIECE_HORIZONTAL;
    assert(board_first_occupied_in_row(&board, 2u, &cell_index));
    assert(cell_index == 8u);
    assert(!board_first_occupied_in_row(&board, BOARD_HEIGHT, &cell_index));
}

static void test_horizontal_route(void) {
    Board board;
    uint8_t path[BOARD_CELLS];
    uint8_t length;
    uint8_t end_direction;
    bool exited_right;

    board_reset(&board);
    board.cells[0][0] = PIECE_HORIZONTAL;
    board.cells[0][1] = PIECE_HORIZONTAL;
    board.cells[0][2] = PIECE_HORIZONTAL;
    board.cells[0][3] = PIECE_HORIZONTAL;

    length = board_trace_route(
        &board, 0u, path, BOARD_CELLS, &end_direction, &exited_right
    );
    assert(length == 4u);
    assert(path[0] == 0u);
    assert(path[1] == 1u);
    assert(path[2] == 2u);
    assert(path[3] == 3u);
    assert(end_direction == PIPE_RIGHT);
    assert(exited_right);
}

static void test_bent_route(void) {
    Board board;
    uint8_t path[BOARD_CELLS];
    uint8_t length;
    uint8_t end_direction;
    bool exited_right;

    board_reset(&board);
    board.cells[0][0] = PIECE_UP_LEFT;
    board.cells[1][0] = PIECE_DOWN_RIGHT;
    board.cells[1][1] = PIECE_HORIZONTAL;
    board.cells[1][2] = PIECE_HORIZONTAL;
    board.cells[1][3] = PIECE_HORIZONTAL;

    length = board_trace_route(
        &board, 0u, path, BOARD_CELLS, &end_direction, &exited_right
    );
    assert(length == 5u);
    assert(path[0] == 0u);
    assert(path[1] == 4u);
    assert(path[2] == 5u);
    assert(path[3] == 6u);
    assert(path[4] == 7u);
    assert(end_direction == PIPE_RIGHT);
    assert(exited_right);
}

static void test_mismatch_stops_before_bad_cell(void) {
    Board board;
    uint8_t path[BOARD_CELLS];
    uint8_t length;
    uint8_t end_direction;
    bool exited_right;

    board_reset(&board);
    board.cells[0][0] = PIECE_HORIZONTAL;
    board.cells[0][1] = PIECE_VERTICAL;

    length = board_trace_route(
        &board, 0u, path, BOARD_CELLS, &end_direction, &exited_right
    );
    assert(length == 1u);
    assert(path[0] == 0u);
    assert(end_direction == PIPE_RIGHT);
    assert(!exited_right);
}

static void test_junk_blocks_route(void) {
    Board board;
    uint8_t path[BOARD_CELLS];
    uint8_t length;
    uint8_t end_direction;
    bool exited_right;

    board_reset(&board);
    board.cells[0][0] = PIECE_HORIZONTAL;
    board.cells[0][1] = PIECE_JUNK;
    board.cells[0][2] = PIECE_HORIZONTAL;

    length = board_trace_route(
        &board, 0u, path, BOARD_CELLS, &end_direction, &exited_right
    );
    assert(length == 1u);
    assert(path[0] == 0u);
    assert(end_direction == PIPE_RIGHT);
    assert(!exited_right);
}

static void test_empty_route_has_no_exit(void) {
    Board board;
    uint8_t path[BOARD_CELLS];
    uint8_t length;
    uint8_t end_direction;
    bool exited_right;

    board_reset(&board);
    length = board_trace_route(
        &board, 2u, path, BOARD_CELLS, &end_direction, &exited_right
    );
    assert(length == 0u);
    assert(end_direction == 0u);
    assert(!exited_right);
}

static void test_top_exit_is_not_far_side(void) {
    Board board;
    uint8_t path[BOARD_CELLS];
    uint8_t length;
    uint8_t end_direction;
    bool exited_right;

    board_reset(&board);
    board.cells[BOARD_HEIGHT - 1u][0] = PIECE_UP_LEFT;
    length = board_trace_route(
        &board,
        BOARD_HEIGHT - 1u,
        path,
        BOARD_CELLS,
        &end_direction,
        &exited_right
    );
    assert(length == 1u);
    assert(end_direction == PIPE_UP);
    assert(!exited_right);
}

static void test_clear_and_compact(void) {
    Board board;
    uint8_t path[2];

    board_reset(&board);
    board.cells[0][0] = PIECE_HORIZONTAL;
    board.cells[2][0] = PIECE_VERTICAL;
    board.cells[5][0] = PIECE_UP_LEFT;
    board.cells[0][1] = PIECE_DOWN_RIGHT;

    path[0] = 0u;
    path[1] = 1u;
    board_clear_path(&board, path, 2u);
    board_compact(&board);

    assert(board.cells[0][0] == PIECE_VERTICAL);
    assert(board.cells[1][0] == PIECE_UP_LEFT);
    assert(board.cells[2][0] == PIECE_EMPTY);
    assert(board.cells[0][1] == PIECE_EMPTY);
    assert(board_column_height(&board, 0u) == 2u);
}

static void test_clear_path_and_adjacent_junk(void) {
    Board board;
    uint8_t path[2];

    board_reset(&board);
    board.cells[1][1] = PIECE_HORIZONTAL;
    board.cells[1][2] = PIECE_HORIZONTAL;

    board.cells[1][0] = PIECE_JUNK;
    board.cells[0][1] = PIECE_JUNK;
    board.cells[2][1] = PIECE_JUNK;
    board.cells[0][2] = PIECE_JUNK;
    board.cells[2][2] = PIECE_JUNK;
    board.cells[1][3] = PIECE_JUNK;

    board.cells[0][0] = PIECE_JUNK;
    board.cells[2][3] = PIECE_JUNK;
    board.cells[3][1] = PIECE_VERTICAL;

    path[0] = (uint8_t)((1u * BOARD_WIDTH) + 1u);
    path[1] = (uint8_t)((1u * BOARD_WIDTH) + 2u);
    board_clear_path_and_adjacent_junk(&board, path, 2u);

    assert(board.cells[1][1] == PIECE_EMPTY);
    assert(board.cells[1][2] == PIECE_EMPTY);
    assert(board.cells[1][0] == PIECE_EMPTY);
    assert(board.cells[0][1] == PIECE_EMPTY);
    assert(board.cells[2][1] == PIECE_EMPTY);
    assert(board.cells[0][2] == PIECE_EMPTY);
    assert(board.cells[2][2] == PIECE_EMPTY);
    assert(board.cells[1][3] == PIECE_EMPTY);

    assert(board.cells[0][0] == PIECE_JUNK);
    assert(board.cells[2][3] == PIECE_JUNK);
    assert(board.cells[3][1] == PIECE_VERTICAL);
}

int main(void) {
    test_place_and_height();
    test_rotation();
    test_first_occupied_in_row();
    test_horizontal_route();
    test_bent_route();
    test_mismatch_stops_before_bad_cell();
    test_junk_blocks_route();
    test_empty_route_has_no_exit();
    test_top_exit_is_not_far_side();
    test_clear_and_compact();
    test_clear_path_and_adjacent_junk();

    puts("board tests passed");
    return 0;
}
