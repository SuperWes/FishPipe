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
#include "campaign.h"
#include "fish.h"
#include "junk_bg.h"
#include "junk_sprite.h"
#include "pipes_bg.h"
#include "pipes_sprite.h"
#include "playfield.h"
#include "rules.h"
#include "scores.h"
#include "story_content.h"
#include "title.h"
#include "title_seaweed.h"

#define FONT_TILE_COUNT 36u

#define TITLE_TILE_BASE FONT_TILE_COUNT
#define PLAYFIELD_TILE_BASE FONT_TILE_COUNT
#define PIPE_BACKGROUND_TILE_BASE (PLAYFIELD_TILE_BASE + playfield_TILE_COUNT)
#define JUNK_BACKGROUND_TILE_BASE \
    (PIPE_BACKGROUND_TILE_BASE + pipes_bg_TILE_COUNT)

#define FISH_SPRITE_TILE_BASE 0u
#define PIPE_SPRITE_TILE_BASE (FISH_SPRITE_TILE_BASE + fish_TILE_COUNT)
#define JUNK_SPRITE_TILE_BASE \
    (PIPE_SPRITE_TILE_BASE + pipes_sprite_TILE_COUNT)
#define BUBBLE_SPRITE_TILE_BASE \
    (JUNK_SPRITE_TILE_BASE + junk_sprite_TILE_COUNT)
#define TITLE_SEAWEED_SPRITE_TILE_BASE \
    (BUBBLE_SPRITE_TILE_BASE + bubble_TILE_COUNT)

#define FISH_OAM_BASE 0u
#define ACTIVE_PIPE_OAM_BASE 2u
#define BUBBLE_OAM_BASE 4u
#define OAM_USED 6u

#define TITLE_SEAWEED_LEFT_OAM_BASE 0u
#define TITLE_SEAWEED_RIGHT_OAM_BASE 2u
#define TITLE_CURSOR_OAM_BASE 4u
#define TITLE_OAM_USED 6u

#define BOARD_TILE_X 9u
#define BOARD_TILE_Y 5u
#define BOARD_TILE_WIDTH (BOARD_WIDTH * 2u)
#define BOARD_TILE_HEIGHT (BOARD_HEIGHT * 2u)
#define CONTRACT_ROW_COUNT (BOARD_HEIGHT - 1u)
#define PLAYFIELD_BOARD_SOURCE_TILE_X 10u
#define PLAYFIELD_BOARD_SOURCE_TILE_WIDTH 6u
#define BOARD_LEFT_PIXEL_X (BOARD_TILE_X * 8u)
#define BOARD_RIGHT_PIXEL_X (BOARD_LEFT_PIXEL_X + (BOARD_WIDTH * 16u))
#define BOARD_BOTTOM_PIXEL_Y (15u * 8u)
#define BOARD_TOP_PIXEL_Y \
    (BOARD_BOTTOM_PIXEL_Y - ((BOARD_HEIGHT - 1u) * 16u))
#define BOARD_END_PIXEL_Y (BOARD_BOTTOM_PIXEL_Y + 16u)
#define INLET_TILE_X 7u
#define INLET_LEFT_PIXEL_X (INLET_TILE_X * 8u)
#define OUTLET_TILE_X 17u
#define OUTLET_SECOND_TILE_X (OUTLET_TILE_X + 2u)
#define NEXT_LABEL_TILE_X 16u
#define NEXT_LABEL_TILE_Y 0u
#define NEXT_LABEL_TILE_WIDTH 4u
#define NEXT_PIECE_TILE_X 18u
#define NEXT_PIECE_TILE_Y 1u
#define SCREEN_TILE_WIDTH 20u
#define SCREEN_TILE_HEIGHT 18u
#define SCREEN_TILE_COUNT (SCREEN_TILE_WIDTH * SCREEN_TILE_HEIGHT)

#define BKG_PALETTE_PLAYFIELD BKGF_CGB_PAL0
#define BKG_PALETTE_PIPE BKGF_CGB_PAL1
#define BKG_PALETTE_TITLE BKGF_CGB_PAL2
#define BKG_PALETTE_UI BKGF_CGB_PAL3
#define BKG_PALETTE_JUNK BKGF_CGB_PAL4

#define SPRITE_PALETTE_FISH OAMF_CGB_PAL0
#define SPRITE_PALETTE_PIPE OAMF_CGB_PAL1
#define SPRITE_PALETTE_BUBBLE OAMF_CGB_PAL2
#define SPRITE_PALETTE_JUNK OAMF_CGB_PAL3
#define SPRITE_PALETTE_TITLE_SEAWEED OAMF_CGB_PAL4

#define ACTIVE_START_PIXEL_Y 0u
#define ACTIVE_LOCK_FRAMES 24u
#define BUBBLE_PIXELS_PER_FRAME 2u
#define BUBBLE_GROW_FRAMES 15u
#define ROUTE_POP_FRAMES 8u
#define ROUTE_FLASH_FRAMES 18u
#define ROUTE_FLASH_INTERVAL 3u
#define SCORE_FEEDBACK_FRAMES 60u
#define TUTORIAL_RETRY_FRAMES 45u
#define TUTORIAL_LESSON_COUNT 4u
#define TITLE_SEAWEED_FRAME_SHIFT 5u
#define TITLE_SEAWEED_TILE_Y 14u
#define TITLE_SEAWEED_CENTER_Y (15u * 8u)
#define TITLE_CURSOR_PIXEL_X 80u
#define TITLE_CURSOR_FIRST_PIXEL_Y 100u
#define TITLE_CURSOR_PIXEL_STEP 8u
#define TITLE_MENU_OPTION_COUNT 3u
#define TITLE_MENU_ARCADE 0u
#define TITLE_MENU_STORY 1u
#define TITLE_MENU_SCORES 2u
#define STORY_MENU_NEW_GAME 0u
#define STORY_MENU_CONTINUE 1u
#define STORY_MENU_OVERTIME 2u
#define JUNK_ELIGIBLE_ROLL_SIDES 17u
#define JUNK_ELIGIBLE_ROLL_WINS 3u
#define JUNK_VARIANT 1u
#define JUNK_BACKGROUND_MAP_WIDTH (junk_bg_WIDTH / junk_bg_TILE_W)
#define JUNK_VARIANT_TILE_X (JUNK_VARIANT * 2u)
#define FISH_MOUTH_PIXEL_X 30u
#define OFFSCREEN_RIGHT_PIXEL_X ((SCREEN_TILE_WIDTH * 8u) + 8u)
#define SRAM_START_ADDRESS 0xa000u
#define CAMPAIGN_SRAM_OFFSET 32u

#define RAND_RANGE_8BIT(random_value, range) \
    ((uint8_t)((((uint16_t)((random_value) & 0xffu)) * (range)) >> 8))

typedef enum GameState {
    GAME_TITLE = 0,
    GAME_PLAYING,
    GAME_ROUTE_ANIMATION,
    GAME_ROUTE_POP,
    GAME_ROUTE_FLASH,
    GAME_OVER,
    GAME_PAUSED,
    GAME_HIGH_SCORES,
    GAME_STORY_MENU,
    GAME_STORY_BRIEFING,
    GAME_SHIFT_COMPLETE,
    GAME_STORY_ENDING,
    GAME_TUTORIAL_PAGE,
    GAME_STORY_MAP
} GameState;

typedef enum GameMode {
    MODE_ARCADE = 0,
    MODE_STORY
} GameMode;

typedef enum FeedbackKind {
    FEEDBACK_NONE = STORY_FEEDBACK_NONE,
    FEEDBACK_SCORE = STORY_FEEDBACK_SCORE,
    FEEDBACK_FLUSH = STORY_FEEDBACK_FLUSH,
    FEEDBACK_CONTRACT = STORY_FEEDBACK_CONTRACT
} FeedbackKind;

static Board board;
static GameState game_state;
static GameState paused_game_state;

static uint8_t joy_current;
static uint8_t joy_previous;
static uint8_t frame_counter;

static uint8_t fish_row;
static uint8_t fish_action_timer;
static uint8_t contract_inlet_row;
static uint8_t contract_outlet_row;
static bool contract_initialized;

static uint8_t active_column;
static uint8_t active_piece;
static uint8_t next_piece;
static uint8_t active_pixel_y;
static uint8_t active_fall_counter;
static uint8_t active_lock_counter;
static bool active_visible;
static bool next_piece_visible;

static uint8_t route_path[BOARD_CELLS];
static uint8_t route_length;
static uint8_t route_target_count;
static uint8_t route_target_index;
static uint8_t route_segment_frame;
static uint8_t route_segment_frames;
static bool route_has_terminal;
static bool route_connected;
static bool route_has_impact;
static uint8_t route_impact_cell;
static uint8_t route_endpoint_matches;
static bool route_should_pop;
static uint8_t route_pop_timer;
static uint8_t route_flash_timer;
static bool route_flash_hidden;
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

static int32_t score;
static uint16_t pieces_landed;
static uint8_t contracts_completed;
static uint8_t flush_streak;
static FeedbackKind feedback_kind;
static uint8_t feedback_timer;
static uint16_t feedback_score;
static bool feedback_reset_flush;
static uint8_t board_tilemap[BOARD_TILE_WIDTH * BOARD_TILE_HEIGHT];
static uint8_t board_attributes[BOARD_TILE_WIDTH * BOARD_TILE_HEIGHT];
static uint8_t color_attributes[SCREEN_TILE_COUNT];
static uint8_t decoration_tilemap[4];
static uint8_t junk_tile_buffer[junk_bg_TILE_COUNT * 16u];
static HighScoreTable high_scores;
static uint8_t high_score_save_data[HIGH_SCORE_SAVE_SIZE];
static uint8_t last_high_score_rank;
static CampaignProgress campaign_progress;
static uint8_t campaign_save_data[CAMPAIGN_SAVE_SIZE];
static GameMode game_mode;
static uint8_t contract_streak;
static uint8_t best_contract_streak;
static uint8_t longest_route;
static uint8_t story_shift_index;
static uint8_t story_jobs_completed;
static bool story_overtime;
static bool story_campaign_active;
static StoryHudState hud_state;
static TutorialLessonSetup tutorial_setup;
static uint8_t tutorial_page;
static uint8_t tutorial_lesson;
static uint8_t tutorial_retry_timer;
static bool tutorial_active;
static bool tutorial_moved;
static bool tutorial_rotated;
static bool tutorial_ready_to_fire;
static bool story_map_to_ending;
static uint8_t title_menu_selection;
static uint8_t story_menu_selection;
static uint8_t story_menu_last_option;
static uint8_t menu_action;

static void show_story_map(bool ending_next);
static void show_story_briefing(void);

static const uint8_t title_seaweed_background[4] = {
    0u, 0u,
    0u, 0u
};

/* Palettes carried over from the original GB Studio mixed-color project. */
static const palette_color_t background_palettes[] = {
    RGBHTML(0x5431ff), RGBHTML(0xffffff), RGBHTML(0xceceff), RGBHTML(0xccccff),
    RGBHTML(0xccccff), RGBHTML(0xc8f8c0), RGBHTML(0x78c838), RGBHTML(0x509878),
    RGBHTML(0xb8d0d0), RGBHTML(0xd880d8), RGBHTML(0x8000a0), RGBHTML(0x380000),
    RGBHTML(0xf8f8b8), RGBHTML(0x90c8c8), RGBHTML(0x486878), RGBHTML(0x082048)
};

static const palette_color_t sprite_palettes[] = {
    RGBHTML(0x949400), RGBHTML(0xffe277), RGBHTML(0xfead00), RGBHTML(0x313a39),
    RGBHTML(0xc8f8c0), RGBHTML(0xc8f8c0), RGBHTML(0x78c838), RGBHTML(0x509878),
    RGBHTML(0xffffff), RGBHTML(0xceceff), RGBHTML(0xccccff), RGBHTML(0x5431ff),
    RGBHTML(0xfff8b8), RGBHTML(0xffd800), RGBHTML(0xf88000), RGBHTML(0xa82820)
};

static const palette_color_t title_seaweed_palette[] = {
    RGBHTML(0x000000), RGBHTML(0xc8f8c0), RGBHTML(0x5aff00), RGBHTML(0x23a17e)
};

static const palette_color_t score_screen_palette[] = {
    RGBHTML(0xb8d0d0),
    RGBHTML(0xd880d8),
    RGBHTML(0x8000a0),
    RGBHTML(0x5431ff)
};

static const uint8_t story_junk_roll_sides[CAMPAIGN_SHIFT_COUNT] = {
    18u, 17u, 18u, 16u, 18u
};

static const uint8_t story_junk_roll_wins[CAMPAIGN_SHIFT_COUNT] = {
    2u, 3u, 4u, 4u, 5u
};

static const uint8_t story_level_bonus[CAMPAIGN_SHIFT_COUNT] = {
    0u, 0u, 1u, 1u, 2u
};

static const uint8_t piece_sprite_frame[PIECE_COUNT] = {
    0u, 5u, 3u, 4u, 8u, 9u, 0u
};

static const uint8_t piece_map_x[PIECE_COUNT] = {
    0u, 0u, 6u, 8u, 6u, 8u, 0u
};

static const uint8_t piece_map_y[PIECE_COUNT] = {
    0u, 2u, 0u, 0u, 2u, 2u, 0u
};

static uint8_t pressed_buttons(void) {
    return (uint8_t)((joy_current ^ joy_previous) & joy_current);
}

static void load_color_palettes(void) {
    if (_cpu != CGB_TYPE) {
        return;
    }

    set_bkg_palette(BKG_PALETTE_PLAYFIELD, 4u, background_palettes);
    set_bkg_palette(BKG_PALETTE_JUNK, 1u, &background_palettes[4]);
    set_sprite_palette(SPRITE_PALETTE_FISH, 4u, sprite_palettes);
    set_sprite_palette(
        SPRITE_PALETTE_JUNK,
        1u,
        &sprite_palettes[4]
    );
    set_sprite_palette(
        SPRITE_PALETTE_TITLE_SEAWEED,
        1u,
        title_seaweed_palette
    );
}

static void load_high_scores(void) {
    volatile uint8_t *sram;
    uint8_t index;

    sram = (volatile uint8_t *)SRAM_START_ADDRESS;
    ENABLE_RAM;
    SWITCH_RAM(0u);
    for (index = 0u; index < HIGH_SCORE_SAVE_SIZE; ++index) {
        high_score_save_data[index] = sram[index];
    }
    DISABLE_RAM;

    if (!high_scores_decode(&high_scores, high_score_save_data)) {
        high_scores_reset(&high_scores);
    }
}

static void save_high_scores(void) {
    volatile uint8_t *sram;
    uint8_t index;

    high_scores_encode(&high_scores, high_score_save_data);
    sram = (volatile uint8_t *)SRAM_START_ADDRESS;
    ENABLE_RAM;
    SWITCH_RAM(0u);
    for (index = 0u; index < HIGH_SCORE_SAVE_SIZE; ++index) {
        sram[index] = high_score_save_data[index];
    }
    DISABLE_RAM;
}

static void load_campaign_progress(void) {
    volatile uint8_t *sram;
    uint8_t index;

    sram = (volatile uint8_t *)(
        SRAM_START_ADDRESS + CAMPAIGN_SRAM_OFFSET
    );
    ENABLE_RAM;
    SWITCH_RAM(0u);
    for (index = 0u; index < CAMPAIGN_SAVE_SIZE; ++index) {
        campaign_save_data[index] = sram[index];
    }
    DISABLE_RAM;

    if (!campaign_decode(&campaign_progress, campaign_save_data)) {
        campaign_reset(&campaign_progress);
    }
}

static void save_campaign_progress(void) {
    volatile uint8_t *sram;
    uint8_t index;

    campaign_encode(&campaign_progress, campaign_save_data);
    sram = (volatile uint8_t *)(
        SRAM_START_ADDRESS + CAMPAIGN_SRAM_OFFSET
    );
    ENABLE_RAM;
    SWITCH_RAM(0u);
    for (index = 0u; index < CAMPAIGN_SAVE_SIZE; ++index) {
        sram[index] = campaign_save_data[index];
    }
    DISABLE_RAM;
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

static void draw_pipe_background_piece(
    uint8_t tile_x,
    uint8_t tile_y,
    uint8_t piece
) {
    uint8_t sub_y;
    uint8_t source_x;
    uint8_t source_y;

    source_x = piece_map_x[piece];
    source_y = piece_map_y[piece];
    for (sub_y = 0u; sub_y < 2u; ++sub_y) {
        uint8_t sub_x;

        for (sub_x = 0u; sub_x < 2u; ++sub_x) {
            decoration_tilemap[(sub_y * 2u) + sub_x] = (uint8_t)(
                pipes_bg_map[
                    ((source_y + sub_y) * 10u) + source_x + sub_x
                ] + PIPE_BACKGROUND_TILE_BASE
            );
        }
    }

    set_bkg_tiles(tile_x, tile_y, 2u, 2u, decoration_tilemap);
    set_palette_region(tile_x, tile_y, 2u, 2u, BKG_PALETTE_PIPE);
}

static void draw_junk_background_piece(uint8_t tile_x, uint8_t tile_y) {
    uint8_t sub_y;

    for (sub_y = 0u; sub_y < 2u; ++sub_y) {
        uint8_t sub_x;

        for (sub_x = 0u; sub_x < 2u; ++sub_x) {
            decoration_tilemap[(sub_y * 2u) + sub_x] = (uint8_t)(
                junk_bg_map[
                    (sub_y * JUNK_BACKGROUND_MAP_WIDTH) +
                    JUNK_VARIANT_TILE_X + sub_x
                ] + JUNK_BACKGROUND_TILE_BASE
            );
        }
    }
    set_bkg_tiles(tile_x, tile_y, 2u, 2u, decoration_tilemap);
    set_palette_region(tile_x, tile_y, 2u, 2u, BKG_PALETTE_JUNK);
}

static void restore_playfield_region(uint8_t tile_x, uint8_t tile_y) {
    uint8_t sub_y;

    for (sub_y = 0u; sub_y < 2u; ++sub_y) {
        uint8_t sub_x;

        for (sub_x = 0u; sub_x < 2u; ++sub_x) {
            uint8_t source_x;

            source_x = (uint8_t)(tile_x + sub_x);
            if (source_x >= SCREEN_TILE_WIDTH) {
                source_x = SCREEN_TILE_WIDTH - 1u;
            }
            decoration_tilemap[(sub_y * 2u) + sub_x] = (uint8_t)(
                playfield_map[
                    ((tile_y + sub_y) * SCREEN_TILE_WIDTH) + source_x
                ] + PLAYFIELD_TILE_BASE
            );
        }
    }

    set_bkg_tiles(tile_x, tile_y, 2u, 2u, decoration_tilemap);
    set_palette_region(tile_x, tile_y, 2u, 2u, BKG_PALETTE_PLAYFIELD);
}

static void draw_contract(void) {
    uint8_t row;

    for (row = 0u; row < BOARD_HEIGHT; ++row) {
        uint8_t tile_y;

        tile_y = (uint8_t)(slot_pixel_y(row) >> 3);
        restore_playfield_region(INLET_TILE_X, tile_y);
        restore_playfield_region(OUTLET_TILE_X, tile_y);
        restore_playfield_region(
            OUTLET_SECOND_TILE_X,
            tile_y
        );
    }
    draw_pipe_background_piece(
        INLET_TILE_X,
        (uint8_t)(slot_pixel_y(contract_inlet_row) >> 3),
        PIECE_HORIZONTAL
    );
    draw_pipe_background_piece(
        OUTLET_TILE_X,
        (uint8_t)(slot_pixel_y(contract_outlet_row) >> 3),
        PIECE_HORIZONTAL
    );
    draw_pipe_background_piece(
        OUTLET_SECOND_TILE_X,
        (uint8_t)(slot_pixel_y(contract_outlet_row) >> 3),
        PIECE_HORIZONTAL
    );
}

static void draw_next_piece(void) {
    if (tutorial_active) {
        restore_playfield_region(NEXT_LABEL_TILE_X, NEXT_LABEL_TILE_Y);
        restore_playfield_region(18u, NEXT_LABEL_TILE_Y);
        restore_playfield_region(NEXT_PIECE_TILE_X, NEXT_PIECE_TILE_Y);
        return;
    }

    gotoxy(NEXT_LABEL_TILE_X, NEXT_LABEL_TILE_Y);
    printf("NEXT");
    set_palette_region(
        NEXT_LABEL_TILE_X,
        NEXT_LABEL_TILE_Y,
        NEXT_LABEL_TILE_WIDTH,
        1u,
        BKG_PALETTE_UI
    );
    if (!next_piece_visible) {
        restore_playfield_region(NEXT_PIECE_TILE_X, NEXT_PIECE_TILE_Y);
    } else if (next_piece == PIECE_JUNK) {
        draw_junk_background_piece(NEXT_PIECE_TILE_X, NEXT_PIECE_TILE_Y);
    } else {
        draw_pipe_background_piece(
            NEXT_PIECE_TILE_X,
            NEXT_PIECE_TILE_Y,
            next_piece
        );
    }
}

static void toggle_next_piece(void) {
    next_piece_visible = !next_piece_visible;
    draw_next_piece();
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

static bool bubble_is_inside_route_pipe(void) {
    uint8_t column;
    uint8_t row;

    if ((game_state != GAME_ROUTE_ANIMATION) ||
        (bubble_pixel_y < (int16_t)BOARD_TOP_PIXEL_Y) ||
        (bubble_pixel_y >= (int16_t)BOARD_END_PIXEL_Y)) {
        return false;
    }

    if ((bubble_pixel_x >= (int16_t)INLET_LEFT_PIXEL_X) &&
        (bubble_pixel_x < (int16_t)BOARD_LEFT_PIXEL_X) &&
        (fish_row == contract_inlet_row) &&
        (bubble_pixel_y >= (int16_t)slot_pixel_y(contract_inlet_row)) &&
        (bubble_pixel_y <
         (int16_t)(slot_pixel_y(contract_inlet_row) + 16u))) {
        return true;
    }

    if ((bubble_pixel_x >= (int16_t)BOARD_RIGHT_PIXEL_X) &&
        (bubble_pixel_x < (int16_t)OFFSCREEN_RIGHT_PIXEL_X) &&
        route_connected &&
        (bubble_pixel_y >= (int16_t)slot_pixel_y(contract_outlet_row)) &&
        (bubble_pixel_y <
         (int16_t)(slot_pixel_y(contract_outlet_row) + 16u))) {
        return true;
    }

    if ((bubble_pixel_x < (int16_t)BOARD_LEFT_PIXEL_X) ||
        (bubble_pixel_x >= (int16_t)BOARD_RIGHT_PIXEL_X)) {
        return false;
    }

    column = (uint8_t)(
        (bubble_pixel_x - (int16_t)BOARD_LEFT_PIXEL_X) >> 4
    );
    row = (uint8_t)(
        ((int16_t)(BOARD_BOTTOM_PIXEL_Y + 15u) - bubble_pixel_y) >> 4
    );
    return board.cells[row][column] < PIECE_JUNK;
}

static uint8_t landing_pixel_y(uint8_t column) {
    return slot_pixel_y(board_column_height(&board, column));
}

static void draw_score(void) {
    hud_state.score = score;
    hud_state.feedback_score = feedback_score;
    hud_state.feedback_kind = (uint8_t)feedback_kind;
    hud_state.feedback_phase = (uint8_t)(feedback_timer >> 4);
    hud_state.flush_streak = flush_streak;
    hud_state.contract_streak = contract_streak;
    hud_state.shift_index = story_shift_index;
    hud_state.jobs_completed = story_jobs_completed;
    hud_state.level = (uint8_t)(rules_level(pieces_landed) + 1u);
    hud_state.contracts_completed = contracts_completed;
    hud_state.tutorial_lesson = tutorial_lesson;
    hud_state.feedback_active = (feedback_timer != 0u);
    hud_state.feedback_reset_flush = feedback_reset_flush;
    hud_state.story_mode = (game_mode == MODE_STORY);
    hud_state.overtime = story_overtime;
    hud_state.tutorial = tutorial_active;
    hud_state.tutorial_ready = tutorial_ready_to_fire;
    hud_state.tutorial_retry = (tutorial_retry_timer != 0u);
    hud_state.tutorial_moved = tutorial_moved;
    hud_state.tutorial_rotated = tutorial_rotated;
    story_draw_hud(&hud_state);
    set_palette_region(0u, 0u, 8u, 5u, BKG_PALETTE_UI);
}

static bool game_state_can_pause(GameState state) {
    return (state == GAME_PLAYING) ||
        (state == GAME_ROUTE_ANIMATION) ||
        (state == GAME_ROUTE_POP) ||
        (state == GAME_ROUTE_FLASH);
}

static void pause_game(void) {
    paused_game_state = game_state;
    game_state = GAME_PAUSED;
    story_draw_pause_hud();
    set_palette_region(0u, 0u, 8u, 5u, BKG_PALETTE_UI);
}

static void resume_game(void) {
    game_state = paused_game_state;
    draw_score();
}

static bool route_cell_is_hidden(uint8_t cell_index) {
    (void)cell_index;

    if ((game_state != GAME_ROUTE_FLASH) || !route_flash_hidden) {
        return false;
    }

    return route_connected;
}

static void build_board_tilemap(uint8_t *tilemap) {
    uint8_t tile_y;

    for (tile_y = 0u; tile_y < BOARD_TILE_HEIGHT; ++tile_y) {
        uint8_t tile_x;

        for (tile_x = 0u; tile_x < BOARD_TILE_WIDTH; ++tile_x) {
            uint16_t source_index;
            uint8_t source_x;

            source_x = (uint8_t)(
                PLAYFIELD_BOARD_SOURCE_TILE_X +
                (tile_x % PLAYFIELD_BOARD_SOURCE_TILE_WIDTH)
            );
            source_index = (uint16_t)((BOARD_TILE_Y + tile_y) * 20u);
            source_index += source_x;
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
                uint8_t cell_index;

                piece = board.cells[row][column];
                cell_index = (uint8_t)((row * BOARD_WIDTH) + column);
                if ((piece >= PIECE_COUNT) || route_cell_is_hidden(cell_index)) {
                    continue;
                }

                destination_x = (uint8_t)(column * 2u);
                destination_y = (uint8_t)((BOARD_HEIGHT - 1u - row) * 2u);
                source_x = piece_map_x[piece];
                source_y = piece_map_y[piece];

                for (sub_y = 0u; sub_y < 2u; ++sub_y) {
                    uint8_t sub_x;

                    for (sub_x = 0u; sub_x < 2u; ++sub_x) {
                        uint8_t source_tile;
                        uint8_t destination_index;

                        destination_index = (uint8_t)(
                            ((destination_y + sub_y) * BOARD_TILE_WIDTH) +
                            destination_x + sub_x
                        );
                        if (piece == PIECE_JUNK) {
                            source_tile = junk_bg_map[
                                (sub_y * JUNK_BACKGROUND_MAP_WIDTH) +
                                JUNK_VARIANT_TILE_X + sub_x
                            ];
                            tilemap[destination_index] = (uint8_t)(
                                source_tile + JUNK_BACKGROUND_TILE_BASE
                            );
                            board_attributes[destination_index] =
                                BKG_PALETTE_JUNK;
                        } else {
                            source_tile = pipes_bg_map[
                                ((source_y + sub_y) * 10u) + source_x + sub_x
                            ];
                            tilemap[destination_index] = (uint8_t)(
                                source_tile + PIPE_BACKGROUND_TILE_BASE
                            );
                            board_attributes[destination_index] =
                                BKG_PALETTE_PIPE;
                        }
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

static void remap_opaque_junk_tiles(
    const uint8_t *source_tiles,
    uint8_t tile_count
) {
    uint16_t byte_count;
    uint16_t index;

    byte_count = (uint16_t)tile_count * 16u;
    for (index = 0u; index < byte_count; index += 2u) {
        uint8_t low_plane;
        uint8_t high_plane;

        low_plane = source_tiles[index];
        high_plane = source_tiles[index + 1u];

        /* The source uses three opaque colors numbered 0, 1, and 2. Game
           Boy sprites always hide color 0, so shift them to 1, 2, and 3. */
        junk_tile_buffer[index] = (uint8_t)~low_plane;
        junk_tile_buffer[index + 1u] = (uint8_t)(low_plane | high_plane);
    }
}

static void load_sprite_assets(void) {
    SPRITES_8x16;
    set_sprite_data(FISH_SPRITE_TILE_BASE, fish_TILE_COUNT, fish_tiles);
    set_sprite_data(PIPE_SPRITE_TILE_BASE, pipes_sprite_TILE_COUNT, pipes_sprite_tiles);
    remap_opaque_junk_tiles(junk_sprite_tiles, junk_sprite_TILE_COUNT);
    set_sprite_data(
        JUNK_SPRITE_TILE_BASE,
        junk_sprite_TILE_COUNT,
        junk_tile_buffer
    );
    set_sprite_data(BUBBLE_SPRITE_TILE_BASE, bubble_TILE_COUNT, bubble_tiles);
    set_sprite_data(
        TITLE_SEAWEED_SPRITE_TILE_BASE,
        title_seaweed_TILE_COUNT,
        title_seaweed_tiles
    );
    hide_sprites_range(0u, MAX_HARDWARE_SPRITES);
}

static void draw_title_sprites(void) {
    uint8_t frame;
    uint8_t cursor_y;

    frame = (uint8_t)((frame_counter >> TITLE_SEAWEED_FRAME_SHIFT) & 1u);
    move_metasprite_ex(
        title_seaweed_metasprites[frame],
        TITLE_SEAWEED_SPRITE_TILE_BASE,
        SPRITE_PALETTE_TITLE_SEAWEED,
        TITLE_SEAWEED_LEFT_OAM_BASE,
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + 8u),
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + TITLE_SEAWEED_CENTER_Y)
    );
    move_metasprite_ex(
        title_seaweed_metasprites[frame],
        TITLE_SEAWEED_SPRITE_TILE_BASE,
        SPRITE_PALETTE_TITLE_SEAWEED,
        TITLE_SEAWEED_RIGHT_OAM_BASE,
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + 152u),
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + TITLE_SEAWEED_CENTER_Y)
    );
    cursor_y = (uint8_t)(
        TITLE_CURSOR_FIRST_PIXEL_Y +
        (title_menu_selection * TITLE_CURSOR_PIXEL_STEP)
    );
    move_metasprite_ex(
        fish_metasprites[(frame_counter >> 4) & 1u],
        FISH_SPRITE_TILE_BASE,
        SPRITE_PALETTE_FISH,
        TITLE_CURSOR_OAM_BASE,
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + TITLE_CURSOR_PIXEL_X),
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + cursor_y)
    );
    hide_sprites_range(TITLE_OAM_USED, MAX_HARDWARE_SPRITES);
}

static void show_title_screen(void) {
    DISPLAY_OFF;
    title_menu_selection = TITLE_MENU_ARCADE;
    story_menu_selection = STORY_MENU_NEW_GAME;
    story_campaign_active = false;
    tutorial_active = false;
    hide_sprites_range(0u, MAX_HARDWARE_SPRITES);
    load_color_palettes();

    set_bkg_data(TITLE_TILE_BASE, title_TILE_COUNT, title_tiles);
    set_bkg_based_tiles(0u, 0u, 20u, 18u, title_map, TITLE_TILE_BASE);
    set_bkg_based_tiles(
        0u,
        TITLE_SEAWEED_TILE_Y,
        2u,
        2u,
        title_seaweed_background,
        TITLE_TILE_BASE
    );
    set_bkg_based_tiles(
        18u,
        TITLE_SEAWEED_TILE_Y,
        2u,
        2u,
        title_seaweed_background,
        TITLE_TILE_BASE
    );
    set_palette_region(
        0u,
        0u,
        SCREEN_TILE_WIDTH,
        SCREEN_TILE_HEIGHT,
        BKG_PALETTE_TITLE
    );

    fill_bkg_rect(0u, 0u, 8u, 1u, 0u);
    gotoxy(0u, 0u);
    if (high_scores.entries[0].score == 0u) {
        printf("HI 0");
    } else {
        printf("HI %u", high_scores.entries[0].score);
    }
    set_palette_region(0u, 0u, 8u, 1u, BKG_PALETTE_UI);

    story_draw_title_menu();
    set_palette_region(10u, 12u, 7u, 3u, BKG_PALETTE_UI);
    set_palette_region(3u, 16u, 14u, 1u, BKG_PALETTE_UI);

    game_state = GAME_TITLE;
    SHOW_BKG;
    draw_title_sprites();
    SHOW_SPRITES;
    DISPLAY_ON;
}

static uint8_t random_piece(void) {
    uint8_t random_value;
    uint8_t roll;
    uint8_t roll_sides;
    uint8_t roll_wins;
    uint16_t roll_limit;

    roll_sides = JUNK_ELIGIBLE_ROLL_SIDES;
    roll_wins = JUNK_ELIGIBLE_ROLL_WINS;
    if (game_mode == MODE_STORY) {
        roll_sides = story_junk_roll_sides[story_shift_index];
        roll_wins = story_junk_roll_wins[story_shift_index];
    }
    roll_limit = (uint16_t)((256u / roll_sides) * roll_sides);

    do {
        random_value = (uint8_t)rand();
    } while ((uint16_t)random_value >= roll_limit);
    roll = (uint8_t)(random_value % roll_sides);
    if (roll < roll_wins) {
        return PIECE_JUNK;
    }

    /* Select normal pipes separately so all six shapes stay equally likely. */
    do {
        random_value = (uint8_t)rand();
    } while (random_value >= 252u);
    return (uint8_t)(random_value % PIECE_JUNK);
}

static void start_new_contract(void) {
    do {
        uint8_t new_inlet_row;
        uint8_t new_outlet_row;

        new_inlet_row = RAND_RANGE_8BIT(rand(), CONTRACT_ROW_COUNT);
        do {
            new_outlet_row = RAND_RANGE_8BIT(rand(), CONTRACT_ROW_COUNT);
        } while (new_outlet_row == new_inlet_row);

        if (!contract_initialized ||
            (new_inlet_row != contract_inlet_row) ||
            (new_outlet_row != contract_outlet_row)) {
            contract_inlet_row = new_inlet_row;
            contract_outlet_row = new_outlet_row;
            break;
        }
    } while (1);

    contract_initialized = true;
    fish_row = contract_inlet_row;
    fish_action_timer = 8u;
    draw_contract();
}

static void spawn_active_piece(void) {
    active_column = 1u;
    active_piece = next_piece;
    /* Consecutive junk pieces are rejected in every mode and shift. */
    do {
        next_piece = random_piece();
    } while ((active_piece == PIECE_JUNK) &&
             (next_piece == PIECE_JUNK));
    active_pixel_y = ACTIVE_START_PIXEL_Y;
    active_fall_counter = 0u;
    active_lock_counter = 0u;
    active_visible = true;
    draw_next_piece();
}

static void prepare_playfield_screen(void) {
    if (game_mode == MODE_STORY) {
        story_load_gameplay_colors(story_shift_index);
    } else {
        load_color_palettes();
    }
    set_bkg_data(PLAYFIELD_TILE_BASE, playfield_TILE_COUNT, playfield_tiles);
    set_bkg_data(PIPE_BACKGROUND_TILE_BASE, pipes_bg_TILE_COUNT, pipes_bg_tiles);
    remap_opaque_junk_tiles(junk_bg_tiles, junk_bg_TILE_COUNT);
    set_bkg_data(
        (uint8_t)JUNK_BACKGROUND_TILE_BASE,
        junk_bg_TILE_COUNT,
        junk_tile_buffer
    );
    set_bkg_based_tiles(0u, 0u, 20u, 18u, playfield_map, PLAYFIELD_TILE_BASE);
    set_palette_region(
        0u,
        0u,
        SCREEN_TILE_WIDTH,
        SCREEN_TILE_HEIGHT,
        BKG_PALETTE_PLAYFIELD
    );
    hide_sprites_range(0u, MAX_HARDWARE_SPRITES);
}

static void start_clean_playfield(void) {
    DISPLAY_OFF;
    board_reset(&board);
    pieces_landed = 0u;
    fish_action_timer = 0u;
    contract_initialized = false;
    bubble_visible = false;
    next_piece_visible = true;
    route_length = 0u;
    route_connected = false;
    route_has_impact = false;
    route_endpoint_matches = 0u;
    route_should_pop = false;
    route_flash_hidden = false;
    flush_streak = 0u;
    feedback_kind = FEEDBACK_NONE;
    feedback_timer = 0u;
    feedback_score = 0u;
    feedback_reset_flush = false;

    prepare_playfield_screen();
    draw_board();
    draw_score();
    start_new_contract();

    next_piece = random_piece();
    spawn_active_piece();
    game_state = GAME_PLAYING;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

static void start_game(GameMode selected_mode, bool start_overtime) {
    uint16_t seed;

    seed = (uint16_t)(((uint16_t)DIV_REG << 8) | frame_counter);
    initarand(seed);

    game_mode = selected_mode;
    if (selected_mode == MODE_ARCADE) {
        story_shift_index = 0u;
    }
    score = 0u;
    contracts_completed = 0u;
    contract_streak = 0u;
    best_contract_streak = 0u;
    longest_route = 0u;
    story_jobs_completed = 0u;
    story_overtime = start_overtime;
    story_campaign_active = (selected_mode == MODE_STORY);
    tutorial_active = false;
    start_clean_playfield();
}

static void start_next_story_shift(void) {
    story_jobs_completed = 0u;
    contract_streak = 0u;
    story_overtime = false;
    tutorial_active = false;
    start_clean_playfield();
}

static void start_story_overtime(void) {
    story_shift_index = CAMPAIGN_SHIFT_COUNT - 1u;
    story_jobs_completed = 0u;
    story_overtime = true;
    tutorial_active = false;
    start_clean_playfield();
}

static void prepare_high_score_screen(void) {
    DISPLAY_OFF;
    hide_sprites_range(0u, MAX_HARDWARE_SPRITES);
    if (_cpu == CGB_TYPE) {
        set_bkg_palette(
            BKG_PALETTE_TITLE,
            1u,
            score_screen_palette
        );
    }
    fill_bkg_rect(0u, 0u, SCREEN_TILE_WIDTH, SCREEN_TILE_HEIGHT, 0u);
    set_palette_region(
        0u,
        0u,
        SCREEN_TILE_WIDTH,
        SCREEN_TILE_HEIGHT,
        BKG_PALETTE_TITLE
    );
}

static void prepare_story_screen(void) {
    prepare_high_score_screen();
    story_load_text_colors(story_shift_index);
}

static void show_story_menu(void) {
    bool has_continue;

    story_campaign_active = false;
    has_continue = campaign_has_continue(&campaign_progress);
    prepare_high_score_screen();
    story_menu_last_option = story_draw_menu(
        campaign_progress.unlocked_shift,
        has_continue,
        campaign_progress.completed
    );
    if (story_menu_selection > story_menu_last_option) {
        story_menu_selection = STORY_MENU_NEW_GAME;
    }
    story_draw_menu_fish(story_menu_selection, 0u);

    game_state = GAME_STORY_MENU;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

static void show_tutorial_page(uint8_t page) {
    tutorial_active = false;
    tutorial_page = page;
    active_visible = false;
    bubble_visible = false;
    prepare_story_screen();
    story_draw_tutorial_page(page);

    game_state = GAME_TUTORIAL_PAGE;
    SHOW_BKG;
    HIDE_SPRITES;
    DISPLAY_ON;
}

static void finish_tutorial(void) {
    campaign_mark_tutorial_completed(&campaign_progress);
    save_campaign_progress();
    tutorial_active = false;
    story_shift_index = 0u;
    story_campaign_active = false;
    show_story_map(false);
}

static void configure_tutorial_lesson(void) {
    bubble_visible = false;
    route_length = 0u;
    route_connected = false;
    route_has_impact = false;
    route_endpoint_matches = 0u;
    route_should_pop = false;
    route_flash_hidden = false;
    feedback_kind = FEEDBACK_NONE;
    feedback_timer = 0u;
    flush_streak = 0u;
    tutorial_retry_timer = 0u;
    tutorial_moved = false;
    tutorial_rotated = false;
    tutorial_ready_to_fire = false;
    contract_initialized = true;
    next_piece_visible = false;
    story_setup_tutorial_lesson(
        &board,
        tutorial_lesson,
        &tutorial_setup
    );
    contract_inlet_row = tutorial_setup.inlet_row;
    contract_outlet_row = tutorial_setup.outlet_row;
    fish_row = tutorial_setup.fish_row;
    active_column = tutorial_setup.active_column;
    active_piece = tutorial_setup.active_piece;
    active_pixel_y = tutorial_setup.active_pixel_y;
    active_visible = tutorial_setup.active_visible;
    active_fall_counter = 0u;
    active_lock_counter = 0u;

    fish_action_timer = 8u;
    draw_board();
    draw_contract();
    draw_next_piece();
    draw_score();
    game_state = GAME_PLAYING;
}

static void start_tutorial_lesson(uint8_t lesson) {
    tutorial_lesson = lesson;
    tutorial_active = true;
    game_mode = MODE_STORY;
    story_shift_index = 0u;
    story_overtime = false;
    score = 0L;
    contracts_completed = 0u;
    contract_streak = 0u;
    best_contract_streak = 0u;
    longest_route = 0u;
    story_jobs_completed = 0u;
    start_clean_playfield();
    configure_tutorial_lesson();
}

static void finish_tutorial_lesson(void) {
    show_tutorial_page((uint8_t)(tutorial_lesson + 1u));
}

static void show_story_map(bool ending_next) {
    active_visible = false;
    bubble_visible = false;
    story_map_to_ending = ending_next;
    prepare_story_screen();
    story_draw_map(
        story_shift_index,
        ending_next
    );

    game_state = GAME_STORY_MAP;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

static void show_story_briefing(void) {
    prepare_story_screen();
    story_draw_briefing(story_shift_index);

    game_state = GAME_STORY_BRIEFING;
    SHOW_BKG;
    HIDE_SPRITES;
    DISPLAY_ON;
}

static void show_shift_complete(void) {
    active_visible = false;
    bubble_visible = false;
    game_state = GAME_SHIFT_COMPLETE;
    prepare_story_screen();
    story_draw_shift_complete(
        story_shift_index,
        contract_streak,
        longest_route,
        score,
        STORY_SHIFT_BONUS
    );

    SHOW_BKG;
    HIDE_SPRITES;
    DISPLAY_ON;
}

static void show_story_ending(void) {
    active_visible = false;
    bubble_visible = false;
    game_state = GAME_STORY_ENDING;
    prepare_story_screen();
    story_draw_ending(score);

    SHOW_BKG;
    HIDE_SPRITES;
    DISPLAY_ON;
}

static void show_story_results(void) {
    prepare_story_screen();
    story_draw_results(
        story_shift_index,
        story_jobs_completed,
        longest_route,
        best_contract_streak,
        score,
        campaign_has_continue(&campaign_progress)
    );

    SHOW_BKG;
    HIDE_SPRITES;
    DISPLAY_ON;
}

static void show_saved_scores_screen(void) {
    prepare_high_score_screen();
    gotoxy(3u, 2u);
    printf("ARCADE SCORES");
    story_draw_high_score_rows(
        &high_scores,
        5u,
        HIGH_SCORE_NO_RANK
    );
    gotoxy(3u, 16u);
    printf("B/START TO TITLE");

    game_state = GAME_HIGH_SCORES;
    SHOW_BKG;
    HIDE_SPRITES;
    DISPLAY_ON;
}

static void enter_game_over(void) {
    active_visible = false;
    bubble_visible = false;
    feedback_kind = FEEDBACK_NONE;
    feedback_timer = 0u;
    route_flash_hidden = false;
    game_state = GAME_OVER;

    if (game_mode == MODE_STORY) {
        show_story_results();
        return;
    }

    if (score > 0L) {
        last_high_score_rank = high_scores_insert(
            &high_scores,
            (uint16_t)score,
            contracts_completed
        );
    } else {
        last_high_score_rank = HIGH_SCORE_NO_RANK;
    }
    if (last_high_score_rank != HIGH_SCORE_NO_RANK) {
        save_high_scores();
    }

    prepare_high_score_screen();
    story_draw_arcade_results(
        &high_scores,
        last_high_score_rank,
        score,
        contracts_completed
    );
    SHOW_BKG;
    HIDE_SPRITES;
    DISPLAY_ON;
}

static bool can_move_active_to(uint8_t column) {
    if (column >= BOARD_WIDTH) {
        return false;
    }

    return active_pixel_y <= landing_pixel_y(column);
}

static void land_active_piece(void) {
    if (tutorial_active && (tutorial_lesson == 0u)) {
        if (!board_place(&board, active_column, active_piece)) {
            configure_tutorial_lesson();
            tutorial_retry_timer = TUTORIAL_RETRY_FRAMES;
            draw_score();
            return;
        }

        draw_board();
        if ((active_column == 2u) &&
            (active_piece == PIECE_HORIZONTAL)) {
            active_visible = false;
            tutorial_ready_to_fire = true;
            draw_score();
        } else {
            configure_tutorial_lesson();
            tutorial_retry_timer = TUTORIAL_RETRY_FRAMES;
            draw_score();
        }
        return;
    }

    if (!board_place(&board, active_column, active_piece)) {
        enter_game_over();
        return;
    }

    if (pieces_landed != 0xffffu) {
        ++pieces_landed;
    }

    draw_board();
    draw_score();
    spawn_active_piece();
}

static void start_score_feedback(uint16_t points, bool reset_flush) {
    feedback_kind = FEEDBACK_SCORE;
    feedback_score = points;
    feedback_reset_flush = reset_flush;
    feedback_timer = SCORE_FEEDBACK_FRAMES;
    draw_score();
}

static void start_contract_feedback(uint16_t streak_bonus) {
    feedback_kind = FEEDBACK_CONTRACT;
    feedback_score = streak_bonus;
    feedback_reset_flush = false;
    feedback_timer = SCORE_FEEDBACK_FRAMES;
    draw_score();
}

static void start_flush_feedback(uint16_t penalty) {
    feedback_kind = FEEDBACK_FLUSH;
    feedback_score = penalty;
    feedback_reset_flush = false;
    feedback_timer = SCORE_FEEDBACK_FRAMES;
    draw_score();
}

static void update_feedback(void) {
    uint8_t old_phase;

    if (feedback_timer == 0u) {
        return;
    }

    old_phase = (uint8_t)(feedback_timer >> 4);
    --feedback_timer;
    if (feedback_timer == 0u) {
        feedback_kind = FEEDBACK_NONE;
        feedback_reset_flush = false;
        draw_score();
    } else if (old_phase != (uint8_t)(feedback_timer >> 4)) {
        draw_score();
    }
}

static void update_active_controls(uint8_t pressed) {
    if (tutorial_active &&
        ((tutorial_lesson != 0u) || tutorial_ready_to_fire)) {
        return;
    }

    if ((pressed & J_LEFT) && (active_column > 0u) &&
        can_move_active_to((uint8_t)(active_column - 1u))) {
        --active_column;
        active_lock_counter = 0u;
        if (tutorial_active) {
            tutorial_moved = true;
            draw_score();
        }
    }
    if ((pressed & J_RIGHT) && (active_column + 1u < BOARD_WIDTH) &&
        can_move_active_to((uint8_t)(active_column + 1u))) {
        ++active_column;
        active_lock_counter = 0u;
        if (tutorial_active) {
            tutorial_moved = true;
            draw_score();
        }
    }
    if (pressed & J_B) {
        active_piece = board_rotate_piece(active_piece);
        active_lock_counter = 0u;
        if (tutorial_active) {
            tutorial_rotated = true;
            draw_score();
        }
    }
}

static void update_active_fall(void) {
    uint8_t destination_y;
    uint8_t fall_speed;
    uint8_t level_bonus;

    if (tutorial_active) {
        if ((tutorial_lesson != 0u) || tutorial_ready_to_fire) {
            return;
        }
        if (tutorial_retry_timer != 0u) {
            --tutorial_retry_timer;
            if (tutorial_retry_timer == 0u) {
                draw_score();
            }
            return;
        }
        if (!tutorial_moved || !tutorial_rotated) {
            return;
        }
    }

    destination_y = landing_pixel_y(active_column);
    if (active_pixel_y < destination_y) {
        active_lock_counter = 0u;
        level_bonus = 0u;
        if (tutorial_active) {
            level_bonus = 5u;
        } else if (game_mode == MODE_STORY) {
            level_bonus = story_level_bonus[story_shift_index];
            if (story_overtime) {
                ++level_bonus;
            }
        }
        fall_speed = rules_fall_speed_with_bonus(pieces_landed, level_bonus);
        active_fall_counter = (uint8_t)(
            active_fall_counter + fall_speed
        );
        if (active_fall_counter >= FALL_SUBPIXELS_PER_PIXEL) {
            active_fall_counter = (uint8_t)(
                active_fall_counter - FALL_SUBPIXELS_PER_PIXEL
            );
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

static bool route_path_contains(uint8_t cell_index) {
    uint8_t index;

    for (index = 0u; index < route_length; ++index) {
        if (route_path[index] == cell_index) {
            return true;
        }
    }
    return false;
}

static bool find_route_impact(
    uint8_t end_direction,
    uint8_t *impact_cell
) {
    int8_t column;
    int8_t row;
    uint8_t cell_index;

    if ((route_length == 0u) || (impact_cell == NULL)) {
        return false;
    }

    cell_index = route_path[route_length - 1u];
    column = (int8_t)(cell_index % BOARD_WIDTH);
    row = (int8_t)(cell_index / BOARD_WIDTH);
    if (end_direction == PIPE_LEFT) {
        --column;
    } else if (end_direction == PIPE_RIGHT) {
        ++column;
    } else if (end_direction == PIPE_UP) {
        ++row;
    } else if (end_direction == PIPE_DOWN) {
        --row;
    }

    if ((column < 0) || (column >= (int8_t)BOARD_WIDTH) ||
        (row < 0) || (row >= (int8_t)BOARD_HEIGHT)) {
        return false;
    }

    cell_index = (uint8_t)(((uint8_t)row * BOARD_WIDTH) + (uint8_t)column);
    if ((board.cells[(uint8_t)row][(uint8_t)column] == PIECE_EMPTY) ||
        route_path_contains(cell_index)) {
        return false;
    }

    *impact_cell = cell_index;
    return true;
}

static void set_impact_terminal(
    uint8_t impact_cell,
    uint8_t travel_direction
) {
    route_terminal_x = route_cell_center_x(impact_cell);
    route_terminal_y = route_cell_center_y(impact_cell);
    if (travel_direction == PIPE_LEFT) {
        route_terminal_x += 8;
    } else if (travel_direction == PIPE_RIGHT) {
        route_terminal_x -= 8;
    } else if (travel_direction == PIPE_UP) {
        route_terminal_y += 8;
    } else if (travel_direction == PIPE_DOWN) {
        route_terminal_y -= 8;
    }
}

static void begin_route_animation(void) {
    uint8_t occupied_target;
    uint8_t route_end_direction;
    bool route_exited_right;

    route_has_terminal = false;
    route_connected = false;
    route_has_impact = false;
    route_endpoint_matches = 0u;
    route_should_pop = false;
    route_end_direction = 0u;
    route_exited_right = false;

    route_length = board_trace_route(
        &board,
        fish_row,
        route_path,
        BOARD_CELLS,
        &route_end_direction,
        &route_exited_right
    );
    route_connected = route_exited_right && (route_length != 0u);
    if (route_connected) {
        if (fish_row == contract_inlet_row) {
            ++route_endpoint_matches;
        }
        if ((route_path[route_length - 1u] / BOARD_WIDTH) ==
            contract_outlet_row) {
            ++route_endpoint_matches;
        }
    }

    route_has_terminal = true;
    if (route_length == 0u) {
        if (board_first_occupied_in_row(
                &board,
                fish_row,
                &occupied_target
            )) {
            route_has_impact = true;
            route_impact_cell = occupied_target;
            set_impact_terminal(route_impact_cell, PIPE_RIGHT);
            route_should_pop = true;
        } else {
            route_terminal_x = (int16_t)OFFSCREEN_RIGHT_PIXEL_X;
            route_terminal_y = route_cell_center_y(
                (uint8_t)(fish_row * BOARD_WIDTH)
            );
        }
    } else if (route_exited_right) {
        route_terminal_x = (int16_t)OFFSCREEN_RIGHT_PIXEL_X;
        route_terminal_y = route_cell_center_y(
            route_path[route_length - 1u]
        );
    } else {
        route_should_pop = true;
        route_has_impact = find_route_impact(
            route_end_direction,
            &route_impact_cell
        );
        if (route_has_impact) {
            set_impact_terminal(route_impact_cell, route_end_direction);
        } else {
            route_terminal_x = route_cell_center_x(
                route_path[route_length - 1u]
            );
            route_terminal_y = route_cell_center_y(
                route_path[route_length - 1u]
            );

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

static void resolve_route(void) {
    bool completed_contract;
    bool reset_flush;
    bool completed_shift;
    uint16_t route_score;
    uint16_t streak_bonus;

    bubble_visible = false;
    reset_flush = (flush_streak != 0u);
    completed_shift = false;
    route_score = 0u;
    streak_bonus = 0u;
    route_flash_hidden = false;
    game_state = GAME_PLAYING;

    if (route_connected) {
        if (tutorial_active) {
            if (tutorial_lesson == 3u) {
                board_clear_path_and_adjacent_junk(
                    &board,
                    route_path,
                    route_length
                );
                board_compact(&board);
                draw_board();
            }
            finish_tutorial_lesson();
            return;
        }

        completed_contract = (route_endpoint_matches == 2u);
        route_score = rules_chain_score(
            route_length,
            route_endpoint_matches
        );
        score = rules_add_score(score, route_score);
        if ((game_mode == MODE_STORY) && (route_length > longest_route)) {
            longest_route = route_length;
        }

        flush_streak = 0u;
        if (completed_contract) {
            if (contracts_completed != 0xffu) {
                ++contracts_completed;
            }
            if (game_mode == MODE_STORY) {
                if (contract_streak != 0xffu) {
                    ++contract_streak;
                }
                if (contract_streak > best_contract_streak) {
                    best_contract_streak = contract_streak;
                }
                streak_bonus = rules_story_streak_bonus(contract_streak);
                score = rules_add_score(score, streak_bonus);
                if (!story_overtime) {
                    if (story_jobs_completed != STORY_JOBS_PER_SHIFT) {
                        ++story_jobs_completed;
                    }
                    if (story_jobs_completed == STORY_JOBS_PER_SHIFT) {
                        completed_shift = true;
                        score = rules_add_score(score, STORY_SHIFT_BONUS);
                        if (story_shift_index + 1u < CAMPAIGN_SHIFT_COUNT) {
                            campaign_unlock_shift(
                                &campaign_progress,
                                (uint8_t)(story_shift_index + 1u)
                            );
                        } else {
                            campaign_mark_completed(&campaign_progress);
                        }
                        save_campaign_progress();
                    }
                }
            }
            board_reset(&board);
        } else {
            board_clear_path_and_adjacent_junk(
                &board,
                route_path,
                route_length
            );
            board_compact(&board);
        }
        draw_board();
        if (completed_shift) {
            if (story_shift_index + 1u == CAMPAIGN_SHIFT_COUNT) {
                show_story_map(true);
            } else {
                show_shift_complete();
            }
        } else if (completed_contract) {
            start_new_contract();
        }
        if (!completed_shift) {
            if (completed_contract) {
                start_contract_feedback(
                    (uint16_t)(route_score + streak_bonus)
                );
            } else {
                start_score_feedback(route_score, reset_flush);
            }
        }
    }
}

static void resolve_flush(void) {
    uint16_t penalty;

    bubble_visible = false;
    route_flash_hidden = false;
    game_state = GAME_PLAYING;

    if (tutorial_active) {
        finish_tutorial_lesson();
        return;
    }

    board_clear_path(&board, route_path, route_length);
    if (route_has_impact) {
        uint8_t column;
        uint8_t row;

        row = (uint8_t)(route_impact_cell / BOARD_WIDTH);
        column = (uint8_t)(route_impact_cell % BOARD_WIDTH);
        board.cells[row][column] = PIECE_EMPTY;
    }
    board_compact(&board);

    if (flush_streak < 9u) {
        ++flush_streak;
    }
    penalty = rules_flush_penalty(flush_streak);
    score = rules_subtract_score(score, penalty);
    if (game_mode == MODE_STORY) {
        contract_streak = 0u;
    }

    draw_board();
    start_flush_feedback(penalty);
}

static void finish_failed_route(void) {
    bubble_visible = false;
    route_flash_hidden = false;
    game_state = GAME_PLAYING;
}

static void begin_route_flash(void) {
    bubble_visible = false;
    if (route_length == 0u) {
        game_state = GAME_PLAYING;
        return;
    }

    route_flash_timer = 0u;
    route_flash_hidden = false;
    game_state = GAME_ROUTE_FLASH;
}

static void finish_route_travel(void) {
    if (route_should_pop) {
        route_pop_timer = 0u;
        bubble_visible = true;
        game_state = GAME_ROUTE_POP;
    } else if (route_connected) {
        begin_route_flash();
    } else {
        finish_failed_route();
    }
}

static void update_route_pop(void) {
    ++route_pop_timer;
    bubble_visible = ((route_pop_timer & 1u) == 0u);
    if (route_pop_timer >= ROUTE_POP_FRAMES) {
        resolve_flush();
    }
}

static void update_route_flash(void) {
    ++route_flash_timer;
    if (route_flash_timer >= ROUTE_FLASH_FRAMES) {
        resolve_route();
        return;
    }

    if ((route_flash_timer % ROUTE_FLASH_INTERVAL) == 0u) {
        route_flash_hidden = !route_flash_hidden;
        draw_board();
    }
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
        finish_route_travel();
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

    if ((pressed & J_A) &&
        (!tutorial_active || (tutorial_lesson != 0u) ||
         tutorial_ready_to_fire)) {
        begin_route_animation();
        update_active_fall();
        return;
    }
    if (fish_action_timer != 0u) {
        --fish_action_timer;
    }

    update_active_fall();
}

static void draw_game_sprites(void) {
    uint8_t fish_frame;
    uint8_t fish_center_y;

    if ((game_state == GAME_ROUTE_ANIMATION) ||
        (game_state == GAME_ROUTE_POP)) {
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
        if (active_piece == PIECE_JUNK) {
            move_metasprite_ex(
                junk_sprite_metasprites[JUNK_VARIANT],
                JUNK_SPRITE_TILE_BASE,
                SPRITE_PALETTE_JUNK,
                ACTIVE_PIPE_OAM_BASE,
                (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + active_center_x),
                (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + active_center_y)
            );
        } else {
            move_metasprite_ex(
                pipes_sprite_metasprites[piece_sprite_frame[active_piece]],
                PIPE_SPRITE_TILE_BASE,
                SPRITE_PALETTE_PIPE,
                ACTIVE_PIPE_OAM_BASE,
                (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + active_center_x),
                (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + active_center_y)
            );
        }
    } else {
        hide_sprites_range(ACTIVE_PIPE_OAM_BASE, BUBBLE_OAM_BASE);
    }

    if (bubble_visible) {
        uint8_t bubble_frame;
        uint8_t bubble_properties;

        bubble_frame = (bubble_age < BUBBLE_GROW_FRAMES) ? 0u : 1u;
        bubble_properties = SPRITE_PALETTE_BUBBLE;
        if (bubble_is_inside_route_pipe()) {
            bubble_properties |= OAMF_PRI;
        }
        move_metasprite_ex(
            bubble_metasprites[bubble_frame],
            BUBBLE_SPRITE_TILE_BASE,
            bubble_properties,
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
    load_high_scores();
    load_campaign_progress();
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

        if ((pressed & J_START) && game_state_can_pause(game_state)) {
            pause_game();
        } else if ((pressed & J_START) && (game_state == GAME_PAUSED)) {
            resume_game();
        }
        if ((pressed & J_SELECT) && game_state_can_pause(game_state) &&
            !tutorial_active) {
            toggle_next_piece();
        }

        if (game_state_can_pause(game_state)) {
            update_feedback();
        }

        switch (game_state) {
            case GAME_TITLE:
                draw_title_sprites();
                menu_action = story_update_menu(
                    &title_menu_selection,
                    TITLE_MENU_OPTION_COUNT - 1u,
                    pressed
                );
                if (menu_action == STORY_MENU_ACTION_SELECT) {
                    if (title_menu_selection == TITLE_MENU_STORY) {
                        show_story_menu();
                    } else if (title_menu_selection == TITLE_MENU_SCORES) {
                        show_saved_scores_screen();
                    } else {
                        start_game(MODE_ARCADE, false);
                    }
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
            case GAME_ROUTE_POP:
                update_active_controls(pressed);
                update_active_fall();
                if (game_state == GAME_ROUTE_POP) {
                    update_route_pop();
                }
                draw_game_sprites();
                break;
            case GAME_ROUTE_FLASH:
                update_active_controls(pressed);
                update_active_fall();
                if (game_state == GAME_ROUTE_FLASH) {
                    update_route_flash();
                }
                draw_game_sprites();
                break;
            case GAME_OVER:
                if (pressed & (J_B | J_START)) {
                    show_title_screen();
                }
                break;
            case GAME_HIGH_SCORES:
                if (pressed & (J_B | J_START)) {
                    show_title_screen();
                }
                break;
            case GAME_STORY_MENU:
                story_draw_menu_fish(
                    story_menu_selection,
                    (uint8_t)((frame_counter >> 4) & 1u)
                );
                menu_action = story_update_menu(
                    &story_menu_selection,
                    story_menu_last_option,
                    pressed
                );
                if (menu_action == STORY_MENU_ACTION_BACK) {
                    show_title_screen();
                } else if (menu_action == STORY_MENU_ACTION_SELECT) {
                    if (story_menu_selection == STORY_MENU_NEW_GAME) {
                        story_shift_index = 0u;
                        story_jobs_completed = 0u;
                        story_campaign_active = false;
                        if (campaign_progress.tutorial_completed) {
                            show_story_map(false);
                        } else {
                            show_tutorial_page(0u);
                        }
                    } else if (story_menu_selection == STORY_MENU_CONTINUE) {
                        story_shift_index = campaign_progress.unlocked_shift;
                        story_jobs_completed = 0u;
                        story_campaign_active = false;
                        show_story_map(false);
                    } else {
                        story_shift_index = CAMPAIGN_SHIFT_COUNT - 1u;
                        start_game(MODE_STORY, true);
                    }
                }
                break;
            case GAME_TUTORIAL_PAGE:
                if (pressed & J_B) {
                    finish_tutorial();
                } else if (pressed & (J_A | J_START)) {
                    if (tutorial_page >= TUTORIAL_LESSON_COUNT) {
                        finish_tutorial();
                    } else {
                        start_tutorial_lesson(tutorial_page);
                    }
                }
                break;
            case GAME_STORY_BRIEFING:
                if (pressed & J_B) {
                    show_story_map(false);
                } else if (pressed & (J_A | J_START)) {
                    if (story_campaign_active) {
                        start_next_story_shift();
                    } else {
                        start_game(MODE_STORY, false);
                    }
                }
                break;
            case GAME_STORY_MAP:
                story_draw_map_fish(
                    story_shift_index,
                    (uint8_t)((frame_counter >> 5) & 1u)
                );
                if (pressed & J_B) {
                    show_story_menu();
                } else if (pressed & (J_A | J_START)) {
                    if (story_map_to_ending) {
                        show_story_ending();
                    } else {
                        show_story_briefing();
                    }
                }
                break;
            case GAME_SHIFT_COMPLETE:
                if (pressed & J_B) {
                    show_title_screen();
                } else if (pressed & (J_A | J_START)) {
                    ++story_shift_index;
                    story_jobs_completed = 0u;
                    contract_streak = 0u;
                    show_story_map(false);
                }
                break;
            case GAME_STORY_ENDING:
                if (pressed & J_B) {
                    show_title_screen();
                } else if (pressed & (J_A | J_START)) {
                    start_story_overtime();
                }
                break;
            case GAME_PAUSED:
                break;
            default:
                break;
        }
    }
}
