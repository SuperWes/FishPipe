#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <gbdk/font.h>
#include <gbdk/metasprites.h>
#include <rand.h>
#include <stdint.h>
#include <stdio.h>

#include "board.h"
#include "bubble.h"
#include "fish.h"
#include "pipes_bg.h"
#include "pipes_sprite.h"
#include "playfield.h"
#include "title.h"

#define FONT_TILE_COUNT 36u

#define TITLE_TILE_BASE FONT_TILE_COUNT
#define PLAYFIELD_TILE_BASE FONT_TILE_COUNT
#define PIPE_BACKGROUND_TILE_BASE (PLAYFIELD_TILE_BASE + playfield_TILE_COUNT)

#define FISH_SPRITE_TILE_BASE 0u
#define PIPE_SPRITE_TILE_BASE (FISH_SPRITE_TILE_BASE + fish_TILE_COUNT)
#define BUBBLE_SPRITE_TILE_BASE (PIPE_SPRITE_TILE_BASE + pipes_sprite_TILE_COUNT)

#define FISH_OAM_BASE 0u
#define ACTIVE_PIPE_OAM_BASE 2u
#define BUBBLE_OAM_BASE 4u
#define OAM_USED 6u

#define BOARD_TILE_X 10u
#define BOARD_TILE_Y 5u
#define BOARD_TILE_WIDTH (BOARD_WIDTH * 2u)
#define BOARD_TILE_HEIGHT (BOARD_HEIGHT * 2u)
#define BOARD_BOTTOM_PIXEL_Y (15u * 8u)
#define SCREEN_TILE_WIDTH 20u
#define SCREEN_TILE_HEIGHT 18u
#define SCREEN_TILE_COUNT (SCREEN_TILE_WIDTH * SCREEN_TILE_HEIGHT)

#define BKG_PALETTE_PLAYFIELD BKGF_CGB_PAL0
#define BKG_PALETTE_PIPE BKGF_CGB_PAL1
#define BKG_PALETTE_TITLE BKGF_CGB_PAL2
#define BKG_PALETTE_UI BKGF_CGB_PAL3

#define SPRITE_PALETTE_FISH OAMF_CGB_PAL0
#define SPRITE_PALETTE_PIPE OAMF_CGB_PAL1
#define SPRITE_PALETTE_BUBBLE OAMF_CGB_PAL2
#define SPRITE_PALETTE_BOMB OAMF_CGB_PAL3

#define ACTIVE_START_PIXEL_Y 0u
#define ACTIVE_FALL_FRAMES 3u
#define ACTIVE_LOCK_FRAMES 24u
#define BUBBLE_PIXELS_PER_FRAME 2u
#define BUBBLE_GROW_FRAMES 15u
#define BOMB_CHAIN_LENGTH 5u
#define FISH_MOUTH_PIXEL_X 30u
#define OFFSCREEN_RIGHT_PIXEL_X ((SCREEN_TILE_WIDTH * 8u) + 8u)

#define RAND_RANGE_8BIT(random_value, range) \
    ((uint8_t)((((uint16_t)((random_value) & 0xffu)) * (range)) >> 8))

typedef enum GameState {
    GAME_TITLE = 0,
    GAME_PLAYING,
    GAME_ROUTE_ANIMATION,
    GAME_OVER
} GameState;

static Board board;
static GameState game_state;

static uint8_t joy_current;
static uint8_t joy_previous;
static uint8_t frame_counter;

static uint8_t fish_row;
static uint8_t fish_action_timer;

static uint8_t active_column;
static uint8_t active_piece;
static uint8_t active_pixel_y;
static uint8_t active_fall_counter;
static uint8_t active_lock_counter;
static bool active_visible;

static uint8_t last_placed_row;
static uint8_t last_placed_column;
static bool undo_available;

static uint8_t route_path[BOARD_CELLS];
static uint8_t route_length;
static uint8_t route_target_count;
static uint8_t route_target_index;
static uint8_t route_segment_frame;
static uint8_t route_segment_frames;
static bool route_has_terminal;
static int16_t route_terminal_x;
static int16_t route_terminal_y;
static int16_t bubble_start_x;
static int16_t bubble_start_y;
static int16_t bubble_target_x;
static int16_t bubble_target_y;
static int16_t bubble_pixel_x;
static int16_t bubble_pixel_y;
static uint8_t bubble_age;
static bool bubble_visible;
static bool bomb_ready;
static bool bomb_in_flight;

static uint16_t score;
static uint8_t board_tilemap[BOARD_TILE_WIDTH * BOARD_TILE_HEIGHT];
static uint8_t board_attributes[BOARD_TILE_WIDTH * BOARD_TILE_HEIGHT];
static uint8_t color_attributes[SCREEN_TILE_COUNT];

/* Palettes carried over from the original GB Studio mixed-color project. */
static const palette_color_t background_palettes[] = {
    RGBHTML(0x5431ff), RGBHTML(0xffffff), RGBHTML(0xceceff), RGBHTML(0xccccff),
    RGBHTML(0xccccff), RGBHTML(0xc8f8c0), RGBHTML(0x78c838), RGBHTML(0x509878),
    RGBHTML(0xb8d0d0), RGBHTML(0xd880d8), RGBHTML(0x8000a0), RGBHTML(0x380000),
    RGBHTML(0xf8f8b8), RGBHTML(0x90c8c8), RGBHTML(0x486878), RGBHTML(0x082048)
};

static const palette_color_t sprite_palettes[] = {
    RGBHTML(0xffe277), RGBHTML(0xd1834f), RGBHTML(0x9c6a46), RGBHTML(0x58493b),
    RGBHTML(0xc8f8c0), RGBHTML(0xc8f8c0), RGBHTML(0x78c838), RGBHTML(0x509878),
    RGBHTML(0xffffff), RGBHTML(0xceceff), RGBHTML(0xccccff), RGBHTML(0x5431ff),
    RGBHTML(0xfff8b8), RGBHTML(0xffd800), RGBHTML(0xf88000), RGBHTML(0xa82820)
};

static const uint8_t piece_sprite_frame[PIECE_COUNT] = {
    0u, 5u, 3u, 4u, 8u, 9u
};

static const uint8_t piece_map_x[PIECE_COUNT] = {
    0u, 0u, 6u, 8u, 6u, 8u
};

static const uint8_t piece_map_y[PIECE_COUNT] = {
    0u, 2u, 0u, 0u, 2u, 2u
};

static uint8_t pressed_buttons(void) {
    return (uint8_t)((joy_current ^ joy_previous) & joy_current);
}

static void load_color_palettes(void) {
    if (_cpu != CGB_TYPE) {
        return;
    }

    set_bkg_palette(BKG_PALETTE_PLAYFIELD, 4u, background_palettes);
    set_sprite_palette(SPRITE_PALETTE_FISH, 4u, sprite_palettes);
}

static void set_palette_region(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    uint8_t palette
) {
    uint16_t index;
    uint16_t count;

    if (_cpu != CGB_TYPE) {
        return;
    }

    count = (uint16_t)width * height;
    for (index = 0u; index < count; ++index) {
        color_attributes[index] = palette;
    }
    set_bkg_attributes(x, y, width, height, color_attributes);
}

static uint8_t slot_pixel_y(uint8_t row) {
    return (uint8_t)(BOARD_BOTTOM_PIXEL_Y - (row * 16u));
}

static int16_t route_cell_center_x(uint8_t cell_index) {
    uint8_t column;

    column = (uint8_t)(cell_index % BOARD_WIDTH);
    return (int16_t)(((BOARD_TILE_X + (column * 2u)) * 8u) + 8u);
}

static int16_t route_cell_center_y(uint8_t cell_index) {
    uint8_t row;

    row = (uint8_t)(cell_index / BOARD_WIDTH);
    return (int16_t)(slot_pixel_y(row) + 8u);
}

static uint8_t landing_pixel_y(uint8_t column) {
    return slot_pixel_y(board_column_height(&board, column));
}

static void draw_score(void) {
    gotoxy(1u, 1u);
    printf("SCORE");
    gotoxy(1u, 2u);
    printf("      ");
    gotoxy(1u, 2u);
    printf("%u", score);
    gotoxy(1u, 3u);
    printf(undo_available ? "UNDO" : "    ");
    gotoxy(1u, 4u);
    printf(bomb_ready ? "BOMB" : "    ");
    set_palette_region(0u, 0u, 8u, 5u, BKG_PALETTE_UI);
}

static void build_board_tilemap(uint8_t *tilemap) {
    uint8_t tile_y;

    for (tile_y = 0u; tile_y < BOARD_TILE_HEIGHT; ++tile_y) {
        uint8_t tile_x;

        for (tile_x = 0u; tile_x < BOARD_TILE_WIDTH; ++tile_x) {
            uint16_t source_index;

            source_index = (uint16_t)((BOARD_TILE_Y + tile_y) * 20u);
            source_index += (uint16_t)(BOARD_TILE_X + tile_x);
            tilemap[(tile_y * BOARD_TILE_WIDTH) + tile_x] =
                (uint8_t)(playfield_map[source_index] + PLAYFIELD_TILE_BASE);
            board_attributes[(tile_y * BOARD_TILE_WIDTH) + tile_x] =
                BKG_PALETTE_PLAYFIELD;
        }
    }

    {
        uint8_t row;

        for (row = 0u; row < BOARD_HEIGHT; ++row) {
            uint8_t column;

            for (column = 0u; column < BOARD_WIDTH; ++column) {
                uint8_t piece;
                uint8_t source_x;
                uint8_t source_y;
                uint8_t destination_x;
                uint8_t destination_y;
                uint8_t sub_y;

                piece = board.cells[row][column];
                if (piece >= PIECE_COUNT) {
                    continue;
                }

                source_x = piece_map_x[piece];
                source_y = piece_map_y[piece];
                destination_x = (uint8_t)(column * 2u);
                destination_y = (uint8_t)((BOARD_HEIGHT - 1u - row) * 2u);

                for (sub_y = 0u; sub_y < 2u; ++sub_y) {
                    uint8_t sub_x;

                    for (sub_x = 0u; sub_x < 2u; ++sub_x) {
                        uint8_t source_tile;
                        uint8_t destination_index;

                        source_tile = pipes_bg_map[
                            ((source_y + sub_y) * 10u) + source_x + sub_x
                        ];
                        destination_index = (uint8_t)(
                            ((destination_y + sub_y) * BOARD_TILE_WIDTH) +
                            destination_x + sub_x
                        );
                        tilemap[destination_index] =
                            (uint8_t)(source_tile + PIPE_BACKGROUND_TILE_BASE);
                        board_attributes[destination_index] = BKG_PALETTE_PIPE;
                    }
                }
            }
        }
    }
}

static void draw_board(void) {
    build_board_tilemap(board_tilemap);
    set_bkg_tiles(
        BOARD_TILE_X,
        BOARD_TILE_Y,
        BOARD_TILE_WIDTH,
        BOARD_TILE_HEIGHT,
        board_tilemap
    );
    if (_cpu == CGB_TYPE) {
        set_bkg_attributes(
            BOARD_TILE_X,
            BOARD_TILE_Y,
            BOARD_TILE_WIDTH,
            BOARD_TILE_HEIGHT,
            board_attributes
        );
    }
}

static void load_sprite_assets(void) {
    SPRITES_8x16;
    set_sprite_data(FISH_SPRITE_TILE_BASE, fish_TILE_COUNT, fish_tiles);
    set_sprite_data(PIPE_SPRITE_TILE_BASE, pipes_sprite_TILE_COUNT, pipes_sprite_tiles);
    set_sprite_data(BUBBLE_SPRITE_TILE_BASE, bubble_TILE_COUNT, bubble_tiles);
    hide_sprites_range(0u, MAX_HARDWARE_SPRITES);
}

static void show_title_screen(void) {
    DISPLAY_OFF;
    hide_sprites_range(0u, MAX_HARDWARE_SPRITES);

    set_bkg_data(TITLE_TILE_BASE, title_TILE_COUNT, title_tiles);
    set_bkg_based_tiles(0u, 0u, 20u, 18u, title_map, TITLE_TILE_BASE);
    set_palette_region(
        0u,
        0u,
        SCREEN_TILE_WIDTH,
        SCREEN_TILE_HEIGHT,
        BKG_PALETTE_TITLE
    );

    gotoxy(3u, 13u);
    printf("BY WES AND TIM");
    gotoxy(2u, 14u);
    printf("PRESS ANY BUTTON");
    set_palette_region(2u, 13u, 16u, 2u, BKG_PALETTE_UI);

    game_state = GAME_TITLE;
    SHOW_BKG;
    DISPLAY_ON;
}

static uint8_t random_piece(void) {
    return RAND_RANGE_8BIT(rand(), PIECE_COUNT);
}

static void spawn_active_piece(void) {
    active_column = 1u;
    active_piece = random_piece();
    active_pixel_y = ACTIVE_START_PIXEL_Y;
    active_fall_counter = 0u;
    active_lock_counter = 0u;
    active_visible = true;
}

static void start_game(void) {
    uint16_t seed;

    seed = (uint16_t)(((uint16_t)DIV_REG << 8) | frame_counter);
    initarand(seed);

    DISPLAY_OFF;
    board_reset(&board);
    score = 0u;
    fish_row = 2u;
    fish_action_timer = 0u;
    bubble_visible = false;
    bomb_ready = false;
    bomb_in_flight = false;
    undo_available = false;
    route_length = 0u;

    set_bkg_data(PLAYFIELD_TILE_BASE, playfield_TILE_COUNT, playfield_tiles);
    set_bkg_data(PIPE_BACKGROUND_TILE_BASE, pipes_bg_TILE_COUNT, pipes_bg_tiles);
    set_bkg_based_tiles(0u, 0u, 20u, 18u, playfield_map, PLAYFIELD_TILE_BASE);
    set_palette_region(
        0u,
        0u,
        SCREEN_TILE_WIDTH,
        SCREEN_TILE_HEIGHT,
        BKG_PALETTE_PLAYFIELD
    );
    draw_board();
    draw_score();

    spawn_active_piece();
    game_state = GAME_PLAYING;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

static void enter_game_over(void) {
    active_visible = false;
    bubble_visible = false;
    undo_available = false;
    bomb_ready = false;
    game_state = GAME_OVER;

    draw_score();
    gotoxy(5u, 7u);
    printf("GAME OVER");
    gotoxy(3u, 9u);
    printf("PRESS START");
    set_palette_region(3u, 7u, 11u, 1u, BKG_PALETTE_UI);
    set_palette_region(3u, 9u, 11u, 1u, BKG_PALETTE_UI);
}

static bool can_move_active_to(uint8_t column) {
    if (column >= BOARD_WIDTH) {
        return false;
    }

    return active_pixel_y <= landing_pixel_y(column);
}

static void land_active_piece(void) {
    uint8_t placed_row;

    placed_row = board_column_height(&board, active_column);
    if (!board_place(&board, active_column, active_piece)) {
        enter_game_over();
        return;
    }

    last_placed_row = placed_row;
    last_placed_column = active_column;
    undo_available = true;
    draw_board();
    draw_score();
    spawn_active_piece();
}

static void undo_last_piece(void) {
    if (!undo_available) {
        return;
    }

    if (board.cells[last_placed_row][last_placed_column] != PIECE_EMPTY) {
        board.cells[last_placed_row][last_placed_column] = PIECE_EMPTY;
        board_compact(&board);
        draw_board();
    }

    undo_available = false;
    active_lock_counter = 0u;
    draw_score();
}

static void update_active_controls(uint8_t pressed) {
    if ((pressed & J_LEFT) && (active_column > 0u) &&
        can_move_active_to((uint8_t)(active_column - 1u))) {
        --active_column;
        active_lock_counter = 0u;
    }
    if ((pressed & J_RIGHT) && (active_column + 1u < BOARD_WIDTH) &&
        can_move_active_to((uint8_t)(active_column + 1u))) {
        ++active_column;
        active_lock_counter = 0u;
    }
    if (pressed & J_B) {
        active_piece = board_rotate_piece(active_piece);
        active_lock_counter = 0u;
    }
}

static void update_active_fall(void) {
    uint8_t destination_y;

    destination_y = landing_pixel_y(active_column);
    if (active_pixel_y < destination_y) {
        active_lock_counter = 0u;
        ++active_fall_counter;
        if (active_fall_counter >= ACTIVE_FALL_FRAMES) {
            active_fall_counter = 0u;
            ++active_pixel_y;
        }
    } else {
        active_fall_counter = 0u;
        ++active_lock_counter;
        if (active_lock_counter >= ACTIVE_LOCK_FRAMES) {
            land_active_piece();
        }
    }
}

static void set_route_target(uint8_t target_index) {
    uint16_t distance;

    if (target_index >= route_length) {
        bubble_target_x = route_terminal_x;
        bubble_target_y = route_terminal_y;
    } else {
        bubble_target_x = route_cell_center_x(route_path[target_index]);
        bubble_target_y = route_cell_center_y(route_path[target_index]);
    }

    distance = (bubble_target_x >= bubble_start_x)
        ? (uint16_t)(bubble_target_x - bubble_start_x)
        : (uint16_t)(bubble_start_x - bubble_target_x);
    distance += (bubble_target_y >= bubble_start_y)
        ? (uint16_t)(bubble_target_y - bubble_start_y)
        : (uint16_t)(bubble_start_y - bubble_target_y);
    route_segment_frames = (uint8_t)(
        (distance + BUBBLE_PIXELS_PER_FRAME - 1u) /
        BUBBLE_PIXELS_PER_FRAME
    );
    if (route_segment_frames == 0u) {
        route_segment_frames = 1u;
    }
}

static void begin_route_animation(void) {
    uint8_t bomb_target;
    uint8_t route_end_direction;
    bool route_exited_right;

    undo_available = false;
    bomb_in_flight = false;
    route_has_terminal = false;
    route_end_direction = 0u;
    route_exited_right = false;

    if (bomb_ready &&
        board_first_occupied_in_row(&board, fish_row, &bomb_target)) {
        bomb_ready = false;
        bomb_in_flight = true;
        route_path[0] = bomb_target;
        route_length = 1u;
    } else {
        route_length = board_trace_route(
            &board,
            fish_row,
            route_path,
            BOARD_CELLS,
            &route_end_direction,
            &route_exited_right
        );

        route_has_terminal = true;
        if (route_length == 0u) {
            if (board_first_occupied_in_row(&board, fish_row, &bomb_target)) {
                route_terminal_x = (int16_t)((BOARD_TILE_X * 8u) - 4u);
            } else {
                route_terminal_x = (int16_t)OFFSCREEN_RIGHT_PIXEL_X;
            }
            route_terminal_y = route_cell_center_y(
                (uint8_t)(fish_row * BOARD_WIDTH)
            );
        } else if (route_exited_right) {
            route_terminal_x = (int16_t)OFFSCREEN_RIGHT_PIXEL_X;
            route_terminal_y = route_cell_center_y(
                route_path[route_length - 1u]
            );
        } else {
            route_terminal_x = route_cell_center_x(route_path[route_length - 1u]);
            route_terminal_y = route_cell_center_y(route_path[route_length - 1u]);

            if (route_end_direction == PIPE_LEFT) {
                route_terminal_x -= 8;
            } else if (route_end_direction == PIPE_RIGHT) {
                route_terminal_x += 8;
            } else if (route_end_direction == PIPE_UP) {
                route_terminal_y -= 8;
            } else if (route_end_direction == PIPE_DOWN) {
                route_terminal_y += 8;
            }
        }
    }
    route_target_count = (uint8_t)(route_length + (route_has_terminal ? 1u : 0u));
    route_target_index = 0u;
    route_segment_frame = 0u;

    bubble_start_x = FISH_MOUTH_PIXEL_X;
    bubble_start_y = route_cell_center_y((uint8_t)(fish_row * BOARD_WIDTH));
    bubble_pixel_x = bubble_start_x;
    bubble_pixel_y = bubble_start_y;
    bubble_age = 0u;
    set_route_target(0u);

    bubble_visible = true;
    game_state = GAME_ROUTE_ANIMATION;
    draw_score();
}

static void finish_route_animation(void) {
    bool completed_bomb;

    bubble_visible = false;
    completed_bomb = bomb_in_flight;
    bomb_in_flight = false;

    if (route_length != 0u) {
        undo_available = false;
        board_clear_path(&board, route_path, route_length);
        board_compact(&board);

        if (!completed_bomb) {
            uint16_t route_score;

            route_score = (uint16_t)route_length * (uint16_t)route_length * 10u;
            score = (uint16_t)(score + route_score);
            if (route_length >= BOMB_CHAIN_LENGTH) {
                bomb_ready = true;
            }
        }

        draw_board();
        draw_score();
    }

    game_state = GAME_PLAYING;
}

static void update_route_animation(void) {
    int16_t delta_x;
    int16_t delta_y;

    ++route_segment_frame;
    if (bubble_age != 0xffu) {
        ++bubble_age;
    }
    delta_x = (int16_t)(bubble_target_x - bubble_start_x);
    delta_y = (int16_t)(bubble_target_y - bubble_start_y);
    bubble_pixel_x = (int16_t)(
        bubble_start_x + ((delta_x * route_segment_frame) / route_segment_frames)
    );
    bubble_pixel_y = (int16_t)(
        bubble_start_y + ((delta_y * route_segment_frame) / route_segment_frames)
    );

    if (route_segment_frame < route_segment_frames) {
        return;
    }

    bubble_start_x = bubble_target_x;
    bubble_start_y = bubble_target_y;
    ++route_target_index;
    if (route_target_index >= route_target_count) {
        finish_route_animation();
        return;
    }

    route_segment_frame = 0u;
    set_route_target(route_target_index);
}

static void update_playing(void) {
    uint8_t pressed;

    pressed = pressed_buttons();
    update_active_controls(pressed);

    if ((pressed & J_UP) && (fish_row + 1u < BOARD_HEIGHT)) {
        ++fish_row;
        fish_action_timer = 8u;
    }
    if ((pressed & J_DOWN) && (fish_row > 0u)) {
        --fish_row;
        fish_action_timer = 8u;
    }

    if (pressed & J_A) {
        begin_route_animation();
        update_active_fall();
        return;
    }
    if (pressed & J_SELECT) {
        undo_last_piece();
    }

    if (fish_action_timer != 0u) {
        --fish_action_timer;
    }

    update_active_fall();
}

static void draw_game_sprites(void) {
    uint8_t fish_frame;
    uint8_t fish_center_y;

    if (game_state == GAME_ROUTE_ANIMATION) {
        fish_frame = 3u;
    } else if (fish_action_timer != 0u) {
        fish_frame = 2u;
    } else {
        fish_frame = (uint8_t)((frame_counter >> 4) & 1u);
    }

    fish_center_y = (uint8_t)(slot_pixel_y(fish_row) + 8u);
    move_metasprite_ex(
        fish_metasprites[fish_frame],
        FISH_SPRITE_TILE_BASE,
        SPRITE_PALETTE_FISH,
        FISH_OAM_BASE,
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + 16u),
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + fish_center_y)
    );

    if (active_visible) {
        uint8_t active_center_x;
        uint8_t active_center_y;

        active_center_x = (uint8_t)(
            ((BOARD_TILE_X + (active_column * 2u)) * 8u) + 8u
        );
        active_center_y = (uint8_t)(active_pixel_y + 8u);
        move_metasprite_ex(
            pipes_sprite_metasprites[piece_sprite_frame[active_piece]],
            PIPE_SPRITE_TILE_BASE,
            SPRITE_PALETTE_PIPE,
            ACTIVE_PIPE_OAM_BASE,
            (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + active_center_x),
            (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + active_center_y)
        );
    } else {
        hide_sprites_range(ACTIVE_PIPE_OAM_BASE, BUBBLE_OAM_BASE);
    }

    if (bubble_visible) {
        uint8_t bubble_frame;

        bubble_frame = (bubble_age < BUBBLE_GROW_FRAMES) ? 0u : 1u;
        move_metasprite_ex(
            bubble_metasprites[bubble_frame],
            BUBBLE_SPRITE_TILE_BASE,
            bomb_in_flight ? SPRITE_PALETTE_BOMB : SPRITE_PALETTE_BUBBLE,
            BUBBLE_OAM_BASE,
            (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + bubble_pixel_x),
            (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + bubble_pixel_y)
        );
    } else {
        hide_sprites_range(BUBBLE_OAM_BASE, OAM_USED);
    }
}

void main(void) {
    font_t game_font;

    DISPLAY_OFF;
    BGP_REG = 0xe4u;
    OBP0_REG = 0xe4u;
    OBP1_REG = 0xe4u;

    font_init();
    game_font = font_load(font_min);
    font_set(game_font);
    mode(get_mode() | M_NO_SCROLL);

    load_color_palettes();
    load_sprite_assets();
    frame_counter = 0u;
    joy_current = 0u;
    joy_previous = 0u;
    show_title_screen();

    while (1) {
        uint8_t pressed;

        wait_vbl_done();
        ++frame_counter;
        joy_previous = joy_current;
        joy_current = joypad();
        pressed = pressed_buttons();

        switch (game_state) {
            case GAME_TITLE:
                if (pressed != 0u) {
                    start_game();
                }
                break;
            case GAME_PLAYING:
                update_playing();
                draw_game_sprites();
                break;
            case GAME_ROUTE_ANIMATION:
                update_active_controls(pressed);
                update_active_fall();
                if (game_state == GAME_ROUTE_ANIMATION) {
                    update_route_animation();
                }
                draw_game_sprites();
                break;
            default:
                draw_game_sprites();
                if (pressed & J_START) {
                    start_game();
                }
                break;
        }
    }
}
