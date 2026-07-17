#include "board.h"

#include <string.h>

static uint8_t opposite_direction(uint8_t direction) {
    switch (direction) {
        case PIPE_LEFT:
            return PIPE_RIGHT;
        case PIPE_RIGHT:
            return PIPE_LEFT;
        case PIPE_UP:
            return PIPE_DOWN;
        default:
            return PIPE_UP;
    }
}

void board_reset(Board *board) {
    memset(board->cells, PIECE_EMPTY, sizeof(board->cells));
}

uint8_t board_piece_openings(uint8_t piece) {
    switch (piece) {
        case PIECE_HORIZONTAL:
            return PIPE_LEFT | PIPE_RIGHT;
        case PIECE_VERTICAL:
            return PIPE_UP | PIPE_DOWN;
        case PIECE_DOWN_RIGHT:
            return PIPE_DOWN | PIPE_RIGHT;
        case PIECE_DOWN_LEFT:
            return PIPE_DOWN | PIPE_LEFT;
        case PIECE_UP_RIGHT:
            return PIPE_UP | PIPE_RIGHT;
        case PIECE_UP_LEFT:
            return PIPE_UP | PIPE_LEFT;
        default:
            return 0u;
    }
}

uint8_t board_rotate_piece(uint8_t piece) {
    switch (piece) {
        case PIECE_HORIZONTAL:
            return PIECE_VERTICAL;
        case PIECE_VERTICAL:
            return PIECE_HORIZONTAL;
        case PIECE_DOWN_RIGHT:
            return PIECE_DOWN_LEFT;
        case PIECE_DOWN_LEFT:
            return PIECE_UP_LEFT;
        case PIECE_UP_LEFT:
            return PIECE_UP_RIGHT;
        case PIECE_UP_RIGHT:
            return PIECE_DOWN_RIGHT;
        case PIECE_JUNK:
            return PIECE_JUNK;
        default:
            return PIECE_HORIZONTAL;
    }
}

uint8_t board_column_height(const Board *board, uint8_t column) {
    uint8_t row;

    if (column >= BOARD_WIDTH) {
        return BOARD_HEIGHT;
    }

    for (row = 0u; row < BOARD_HEIGHT; ++row) {
        if (board->cells[row][column] == PIECE_EMPTY) {
            return row;
        }
    }

    return BOARD_HEIGHT;
}

bool board_place(Board *board, uint8_t column, uint8_t piece) {
    uint8_t row;

    if ((column >= BOARD_WIDTH) || (piece >= PIECE_COUNT)) {
        return false;
    }

    row = board_column_height(board, column);
    if (row >= BOARD_HEIGHT) {
        return false;
    }

    board->cells[row][column] = piece;
    return true;
}

bool board_first_occupied_in_row(
    const Board *board,
    uint8_t row,
    uint8_t *cell_index
) {
    uint8_t column;

    if ((row >= BOARD_HEIGHT) || (cell_index == NULL)) {
        return false;
    }

    for (column = 0u; column < BOARD_WIDTH; ++column) {
        if (board->cells[row][column] != PIECE_EMPTY) {
            *cell_index = (uint8_t)((row * BOARD_WIDTH) + column);
            return true;
        }
    }

    return false;
}

uint8_t board_trace_route(
    const Board *board,
    uint8_t start_row,
    uint8_t *path,
    uint8_t path_capacity,
    uint8_t *end_direction,
    bool *exited_right
) {
    bool visited[BOARD_CELLS];
    int8_t column;
    int8_t row;
    uint8_t incoming;
    uint8_t length;
    uint8_t last_outgoing;

    if (end_direction != NULL) {
        *end_direction = 0u;
    }
    if (exited_right != NULL) {
        *exited_right = false;
    }

    if ((start_row >= BOARD_HEIGHT) || (path_capacity == 0u)) {
        return 0u;
    }

    memset(visited, 0, sizeof(visited));
    column = 0;
    row = (int8_t)start_row;
    incoming = PIPE_LEFT;
    length = 0u;
    last_outgoing = 0u;

    while ((column >= 0) && (column < (int8_t)BOARD_WIDTH) &&
           (row >= 0) && (row < (int8_t)BOARD_HEIGHT) &&
           (length < path_capacity) && (length < BOARD_CELLS)) {
        uint8_t cell_index;
        uint8_t piece;
        uint8_t openings;
        uint8_t outgoing;

        cell_index = (uint8_t)(((uint8_t)row * BOARD_WIDTH) + (uint8_t)column);
        if (visited[cell_index]) {
            break;
        }

        piece = board->cells[(uint8_t)row][(uint8_t)column];
        openings = board_piece_openings(piece);
        if ((openings & incoming) == 0u) {
            break;
        }

        outgoing = (uint8_t)(openings & (uint8_t)(~incoming));
        if ((outgoing == 0u) || ((outgoing & (uint8_t)(outgoing - 1u)) != 0u)) {
            break;
        }

        visited[cell_index] = true;
        path[length++] = cell_index;
        last_outgoing = outgoing;

        switch (outgoing) {
            case PIPE_LEFT:
                --column;
                break;
            case PIPE_RIGHT:
                ++column;
                break;
            case PIPE_UP:
                ++row;
                break;
            default:
                --row;
                break;
        }
        incoming = opposite_direction(outgoing);
    }

    if (end_direction != NULL) {
        *end_direction = last_outgoing;
    }
    if (exited_right != NULL) {
        *exited_right = (length != 0u) && (column == (int8_t)BOARD_WIDTH);
    }

    return length;
}

void board_clear_path(Board *board, const uint8_t *path, uint8_t path_length) {
    uint8_t index;

    for (index = 0u; index < path_length; ++index) {
        uint8_t cell_index;
        uint8_t row;
        uint8_t column;

        cell_index = path[index];
        if (cell_index >= BOARD_CELLS) {
            continue;
        }

        row = (uint8_t)(cell_index / BOARD_WIDTH);
        column = (uint8_t)(cell_index % BOARD_WIDTH);
        board->cells[row][column] = PIECE_EMPTY;
    }
}

void board_clear_path_and_adjacent_junk(
    Board *board,
    const uint8_t *path,
    uint8_t path_length
) {
    uint8_t index;

    for (index = 0u; index < path_length; ++index) {
        uint8_t cell_index;
        uint8_t row;
        uint8_t column;

        cell_index = path[index];
        if (cell_index >= BOARD_CELLS) {
            continue;
        }

        row = (uint8_t)(cell_index / BOARD_WIDTH);
        column = (uint8_t)(cell_index % BOARD_WIDTH);
        if ((column > 0u) &&
            (board->cells[row][column - 1u] == PIECE_JUNK)) {
            board->cells[row][column - 1u] = PIECE_EMPTY;
        }
        if (((column + 1u) < BOARD_WIDTH) &&
            (board->cells[row][column + 1u] == PIECE_JUNK)) {
            board->cells[row][column + 1u] = PIECE_EMPTY;
        }
        if ((row > 0u) &&
            (board->cells[row - 1u][column] == PIECE_JUNK)) {
            board->cells[row - 1u][column] = PIECE_EMPTY;
        }
        if (((row + 1u) < BOARD_HEIGHT) &&
            (board->cells[row + 1u][column] == PIECE_JUNK)) {
            board->cells[row + 1u][column] = PIECE_EMPTY;
        }
    }

    board_clear_path(board, path, path_length);
}

void board_compact(Board *board) {
    uint8_t column;

    for (column = 0u; column < BOARD_WIDTH; ++column) {
        uint8_t read_row;
        uint8_t write_row;

        write_row = 0u;
        for (read_row = 0u; read_row < BOARD_HEIGHT; ++read_row) {
            uint8_t piece;

            piece = board->cells[read_row][column];
            if (piece == PIECE_EMPTY) {
                continue;
            }

            if (read_row != write_row) {
                board->cells[write_row][column] = piece;
                board->cells[read_row][column] = PIECE_EMPTY;
            }
            ++write_row;
        }

        while (write_row < BOARD_HEIGHT) {
            board->cells[write_row][column] = PIECE_EMPTY;
            ++write_row;
        }
    }
}
