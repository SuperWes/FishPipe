#pragma bank 255

#include "story_content.h"

#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>

#include "campaign.h"
#include "fish.h"
#include "story_map.h"

#define STORY_MAP_TILE_BASE 36u
#define STORY_MAP_WIDTH_TILES (story_map_WIDTH / story_map_TILE_W)
#define STORY_MAP_HEIGHT_TILES (story_map_HEIGHT / story_map_TILE_H)
#define STORY_MAP_REPAIRED_SOURCE \
    ((13u * STORY_MAP_WIDTH_TILES) + 18u)
#define STORY_MAP_LOCKED_SOURCE \
    ((13u * STORY_MAP_WIDTH_TILES) + 19u)

typedef struct StoryColorScheme {
    palette_color_t playfield[4];
    palette_color_t pipe[4];
    palette_color_t ui[4];
    palette_color_t fish[4];
    palette_color_t bubble[4];
    palette_color_t junk[4];
} StoryColorScheme;

static const StoryColorScheme story_color_schemes[CAMPAIGN_SHIFT_COUNT] = {
    {
        {RGBHTML(0x5431ff), RGBHTML(0xffffff), RGBHTML(0xceceff), RGBHTML(0xccccff)},
        {RGBHTML(0xccccff), RGBHTML(0xc8f8c0), RGBHTML(0x78c838), RGBHTML(0x509878)},
        {RGBHTML(0xb8d0d0), RGBHTML(0xd880d8), RGBHTML(0x8000a0), RGBHTML(0x380000)},
        {RGBHTML(0x949400), RGBHTML(0xffe277), RGBHTML(0xfead00), RGBHTML(0x313a39)},
        {RGBHTML(0xffffff), RGBHTML(0xceceff), RGBHTML(0xccccff), RGBHTML(0x5431ff)},
        {RGBHTML(0xc8f8c0), RGBHTML(0xffd800), RGBHTML(0xf88000), RGBHTML(0xa82820)}
    },
    {
        {RGBHTML(0x1b4965), RGBHTML(0xe8fff0), RGBHTML(0xa8e6cf), RGBHTML(0x73c2a6)},
        {RGBHTML(0xd8f3dc), RGBHTML(0x95d5b2), RGBHTML(0x40916c), RGBHTML(0x1b4332)},
        {RGBHTML(0xd8f3dc), RGBHTML(0x95d5b2), RGBHTML(0x2d6a4f), RGBHTML(0x081c15)},
        {RGBHTML(0x000000), RGBHTML(0xfff3b0), RGBHTML(0xffb703), RGBHTML(0x1b4332)},
        {RGBHTML(0xffffff), RGBHTML(0xb7e4c7), RGBHTML(0x52b788), RGBHTML(0x1b4965)},
        {RGBHTML(0xd8f3dc), RGBHTML(0x95d5b2), RGBHTML(0x40916c), RGBHTML(0x1b4332)}
    },
    {
        {RGBHTML(0x6d3b47), RGBHTML(0xfff1e6), RGBHTML(0xf6bd60), RGBHTML(0xf28482)},
        {RGBHTML(0xffe8d6), RGBHTML(0xffb4a2), RGBHTML(0xe76f51), RGBHTML(0x9d4e43)},
        {RGBHTML(0xffe8d6), RGBHTML(0xffb4a2), RGBHTML(0xe76f51), RGBHTML(0x3d1f1a)},
        {RGBHTML(0x000000), RGBHTML(0xffe277), RGBHTML(0xf77f00), RGBHTML(0x5f0f40)},
        {RGBHTML(0xffffff), RGBHTML(0xffe8d6), RGBHTML(0xf6bd60), RGBHTML(0x6d3b47)},
        {RGBHTML(0xffe8d6), RGBHTML(0xffb4a2), RGBHTML(0xe76f51), RGBHTML(0x9d4e43)}
    },
    {
        {RGBHTML(0x001d3d), RGBHTML(0xcde7ff), RGBHTML(0x4ea8de), RGBHTML(0x1d4e89)},
        {RGBHTML(0xd8f3ff), RGBHTML(0x56cfe1), RGBHTML(0x0096c7), RGBHTML(0x023e8a)},
        {RGBHTML(0xcde7ff), RGBHTML(0x56cfe1), RGBHTML(0x1d4e89), RGBHTML(0x03045e)},
        {RGBHTML(0x000000), RGBHTML(0xffe277), RGBHTML(0xff9f1c), RGBHTML(0x001d3d)},
        {RGBHTML(0xffffff), RGBHTML(0x90e0ef), RGBHTML(0x00b4d8), RGBHTML(0x03045e)},
        {RGBHTML(0xd8f3ff), RGBHTML(0x56cfe1), RGBHTML(0x0096c7), RGBHTML(0x023e8a)}
    },
    {
        {RGBHTML(0x4a1942), RGBHTML(0xffe5ec), RGBHTML(0xff8fab), RGBHTML(0xc9184a)},
        {RGBHTML(0xfff0f3), RGBHTML(0xffb3c1), RGBHTML(0xff4d6d), RGBHTML(0x800f2f)},
        {RGBHTML(0xffe5ec), RGBHTML(0xff8fab), RGBHTML(0xc9184a), RGBHTML(0x240046)},
        {RGBHTML(0x000000), RGBHTML(0xfff1a8), RGBHTML(0xffb703), RGBHTML(0x4a1942)},
        {RGBHTML(0xffffff), RGBHTML(0xffccd5), RGBHTML(0xff4d6d), RGBHTML(0x240046)},
        {RGBHTML(0xfff0f3), RGBHTML(0xffb3c1), RGBHTML(0xff4d6d), RGBHTML(0x800f2f)}
    }
};

static const uint8_t story_map_node_x[CAMPAIGN_SHIFT_COUNT] = {
    2u, 15u, 15u, 2u, 2u
};

static const uint8_t story_map_node_y[CAMPAIGN_SHIFT_COUNT] = {
    1u, 1u, 6u, 6u, 10u
};

static uint8_t story_map_attributes[10];

static const palette_color_t story_map_screen_palettes[32] = {
    RGBHTML(0xb8d8d0), RGBHTML(0xc8f8c0), RGBHTML(0x78c838), RGBHTML(0x305838),
    RGBHTML(0xb8d8d0), RGBHTML(0xa8c0b8), RGBHTML(0x688078), RGBHTML(0x304840),
    RGBHTML(0xb8d8d0), RGBHTML(0xf0fff0), RGBHTML(0x789890), RGBHTML(0x183838),
    RGBHTML(0xb8d8d0), RGBHTML(0xf0b0e8), RGBHTML(0xb050c0), RGBHTML(0x482058),
    RGBHTML(0xb8d8d0), RGBHTML(0xb8f078), RGBHTML(0x50a848), RGBHTML(0x184830),
    RGBHTML(0xb8d8d0), RGBHTML(0xf8d080), RGBHTML(0xd87848), RGBHTML(0x683830),
    RGBHTML(0xb8d8d0), RGBHTML(0x90d8f8), RGBHTML(0x3888c0), RGBHTML(0x183860),
    RGBHTML(0xb8d8d0), RGBHTML(0xffb0c8), RGBHTML(0xe84878), RGBHTML(0x681838)
};

static void story_set_map_attributes(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    uint8_t palette
) {
    uint8_t index;
    uint8_t count;

    count = (uint8_t)(width * height);
    for (index = 0u; index < count; ++index) {
        story_map_attributes[index] = palette;
    }
    set_bkg_attributes(x, y, width, height, story_map_attributes);
}

static void story_print_score(int32_t score) {
    if (score < 0L) {
        printf("-%u", (uint16_t)(-score));
    } else {
        printf("%u", (uint16_t)score);
    }
}

static void story_clear_hud(void) {
    uint8_t row;

    for (row = 1u; row < 5u; ++row) {
        gotoxy(0u, row);
        printf("        ");
    }
}

static void story_draw_tutorial_hud(const StoryHudState *hud) {
    gotoxy(0u, 1u);
    printf("TRAIN %u", (uint16_t)(hud->tutorial_lesson + 1u));

    if (hud->tutorial_lesson == 0u) {
        if (hud->tutorial_retry) {
            gotoxy(0u, 2u); printf("TRY AGAIN");
            gotoxy(0u, 3u); printf("MOVE R");
            gotoxy(0u, 4u); printf("B ROTATE");
        } else if (hud->tutorial_ready) {
            gotoxy(1u, 2u); printf("A FIRE");
            gotoxy(0u, 3u); printf("FLOW L-R");
        } else {
            gotoxy(0u, 2u);
            printf(hud->tutorial_moved ? "MOVE OK" : "MOVE R");
            gotoxy(0u, 3u);
            printf(hud->tutorial_rotated ? "TURN OK" : "B ROTATE");
            gotoxy(0u, 4u); printf("FILL GAP");
        }
    } else if (hud->tutorial_lesson == 1u) {
        gotoxy(0u, 2u); printf("UP FISH");
        gotoxy(1u, 3u); printf("A FIRE");
        gotoxy(0u, 4u); printf("2 MARKS");
    } else if (hud->tutorial_lesson == 2u) {
        gotoxy(1u, 2u); printf("A FIRE");
        gotoxy(0u, 3u); printf("BAD PIPE");
        gotoxy(1u, 4u); printf("COSTS");
    } else {
        gotoxy(1u, 2u); printf("A FIRE");
        gotoxy(0u, 3u); printf("JUNK BY");
        gotoxy(0u, 4u); printf("THE FLOW");
    }
}

void story_draw_hud(const StoryHudState *hud) BANKED {
    story_clear_hud();
    if (hud->tutorial) {
        story_draw_tutorial_hud(hud);
        return;
    }

    gotoxy(1u, 1u);
    printf("SCORE");
    gotoxy(1u, 2u);
    story_print_score(hud->score);

    if (hud->feedback_active) {
        if (hud->feedback_kind == STORY_FEEDBACK_FLUSH) {
            gotoxy(0u, 3u);
            if ((hud->feedback_phase & 1u) != 0u) {
                printf("BAD PIPE");
            } else {
                printf("-%u", hud->feedback_score);
            }
        } else if (hud->feedback_kind == STORY_FEEDBACK_CONTRACT) {
            gotoxy(0u, 3u);
            if ((hud->feedback_phase & 1u) != 0u) {
                printf("RESTORED");
            } else {
                printf("+%u", hud->feedback_score);
            }
        } else {
            gotoxy(1u, 3u);
            if ((hud->feedback_phase & 1u) != 0u) {
                printf(hud->feedback_reset_flush ? "CLEAN" : "ROUTE");
            } else {
                printf("+%u", hud->feedback_score);
            }
        }
    } else if (hud->flush_streak != 0u) {
        gotoxy(0u, 3u);
        printf("FLUSH %u", (uint16_t)hud->flush_streak);
    }

    if (hud->story_mode) {
        gotoxy(0u, 4u);
        if (hud->overtime) {
            printf("OT S%u", (uint16_t)hud->contract_streak);
        } else {
            printf(
                "A%u R%u-5",
                (uint16_t)(hud->shift_index + 1u),
                (uint16_t)(hud->jobs_completed + 1u)
            );
        }
    } else {
        gotoxy(1u, 4u);
        printf(
            "L%u C%u",
            (uint16_t)hud->level,
            (uint16_t)hud->contracts_completed
        );
    }
}

void story_draw_pause_hud(void) BANKED {
    story_clear_hud();
    gotoxy(1u, 1u); printf("PAUSED");
    gotoxy(0u, 2u); printf("LR PIPE");
    gotoxy(0u, 3u); printf("UD FISH");
    gotoxy(0u, 4u); printf("B ROT A");
}

void story_draw_tutorial_page(uint8_t page) BANKED {
    gotoxy(3u, 1u);
    if (page == 0u) {
        printf("TRAINING DIVE");
        gotoxy(2u, 4u); printf("PIPES CARRY WATER");
        gotoxy(3u, 5u); printf("LEFT TO RIGHT");
        gotoxy(2u, 8u); printf("MOVE THE PIPES");
        gotoxy(2u, 9u); printf("GUIDE THE FISH");
        gotoxy(2u, 13u); printf("START TRAINING");
    } else if (page == 1u) {
        printf("ROUTE CLEARED");
        gotoxy(2u, 4u); printf("ANY FLOW FROM LEFT");
        gotoxy(3u, 5u); printf("TO RIGHT SCORES");
        gotoxy(2u, 8u); printf("LONGER ROUTES PAY");
        gotoxy(3u, 13u); printf("START: REPAIRS");
    } else if (page == 2u) {
        printf("FLOW RESTORED");
        gotoxy(2u, 4u); printf("MATCH BOTH MARKERS");
        gotoxy(2u, 6u); printf("THE WHOLE BOARD");
        gotoxy(5u, 7u); printf("CLEARS");
        gotoxy(1u, 13u); printf("START: BAD ROUTES");
    } else if (page == 3u) {
        gotoxy(5u, 1u); printf("BAD FLUSH");
        gotoxy(2u, 4u); printf("WRONG PIPE EXITS");
        gotoxy(4u, 5u); printf("COST POINTS");
        gotoxy(2u, 7u); printf("REPEATED FLUSHES");
        gotoxy(4u, 8u); printf("COST MORE");
        gotoxy(3u, 13u); printf("START: JUNK");
    } else {
        gotoxy(3u, 1u); printf("JUNK CLEARED");
        gotoxy(2u, 4u); printf("JUNK BESIDE FLOW");
        gotoxy(3u, 5u); printf("BREAKS APART");
        gotoxy(3u, 8u); printf("MISSES ARE SAFE");
        gotoxy(1u, 12u); printf("TRAINING COMPLETE");
        gotoxy(3u, 14u); printf("START: CORAL");
    }
    gotoxy(6u, 16u); printf("B SKIP");
}

void story_setup_tutorial_lesson(
    Board *board,
    uint8_t lesson,
    TutorialLessonSetup *setup
) BANKED {
    uint8_t column;

    board_reset(board);
    setup->active_column = 1u;
    setup->active_piece = PIECE_HORIZONTAL;
    setup->active_pixel_y = 0u;
    setup->active_visible = false;

    if (lesson == 0u) {
        setup->inlet_row = 0u;
        setup->outlet_row = 0u;
        setup->fish_row = 0u;
        board->cells[0u][0u] = PIECE_HORIZONTAL;
        board->cells[0u][1u] = PIECE_HORIZONTAL;
        board->cells[0u][3u] = PIECE_HORIZONTAL;
        setup->active_piece = PIECE_VERTICAL;
        setup->active_pixel_y = 48u;
        setup->active_visible = true;
    } else if (lesson == 1u) {
        setup->inlet_row = 1u;
        setup->outlet_row = 3u;
        setup->fish_row = 0u;
        board->cells[1u][0u] = PIECE_UP_LEFT;
        board->cells[2u][0u] = PIECE_VERTICAL;
        board->cells[3u][0u] = PIECE_DOWN_RIGHT;
        for (column = 1u; column < BOARD_WIDTH; ++column) {
            board->cells[3u][column] = PIECE_HORIZONTAL;
        }
    } else if (lesson == 2u) {
        setup->inlet_row = 0u;
        setup->outlet_row = 4u;
        setup->fish_row = 2u;
        board->cells[2u][0u] = PIECE_HORIZONTAL;
        board->cells[2u][1u] = PIECE_VERTICAL;
    } else {
        setup->inlet_row = 0u;
        setup->outlet_row = 4u;
        setup->fish_row = 2u;
        for (column = 0u; column < BOARD_WIDTH; ++column) {
            board->cells[2u][column] = PIECE_HORIZONTAL;
        }
        board->cells[1u][1u] = PIECE_JUNK;
        board->cells[0u][3u] = PIECE_JUNK;
    }
}

void story_load_gameplay_colors(uint8_t shift) BANKED {
    const StoryColorScheme *scheme;

    if (_cpu != CGB_TYPE) {
        return;
    }

    scheme = &story_color_schemes[shift];
    set_bkg_palette(0u, 1u, scheme->playfield);
    set_bkg_palette(1u, 1u, scheme->pipe);
    set_bkg_palette(3u, 1u, scheme->ui);
    set_bkg_palette(4u, 1u, scheme->pipe);
    set_sprite_palette(0u, 1u, scheme->fish);
    set_sprite_palette(1u, 1u, scheme->pipe);
    set_sprite_palette(2u, 1u, scheme->bubble);
    set_sprite_palette(3u, 1u, scheme->pipe);
}

void story_load_text_colors(uint8_t shift) BANKED {
    if (_cpu == CGB_TYPE) {
        set_bkg_palette(2u, 1u, story_color_schemes[shift].ui);
    }
}

void story_draw_title_menu(void) BANKED {
    gotoxy(11u, 12u); printf("ARCADE");
    gotoxy(11u, 13u); printf("RESCUE");
    gotoxy(11u, 14u); printf("SCORES");
    gotoxy(3u, 16u); printf("BY WES AND TIM");
}

uint8_t story_draw_menu(
    uint8_t unlocked_shift,
    bool has_continue,
    bool overtime_unlocked
) BANKED {
    uint8_t last_option;

    last_option = overtime_unlocked ? 2u : (has_continue ? 1u : 0u);
    gotoxy(5u, 1u);
    printf("REEF RESCUE");
    gotoxy(4u, 5u);
    printf("NEW GAME");
    gotoxy(4u, 8u);
    if (has_continue) {
        printf("CONTINUE AREA %u", (uint16_t)(unlocked_shift + 1u));
    } else {
        printf("CONTINUE LOCKED");
    }
    gotoxy(4u, 11u);
    if (overtime_unlocked) {
        printf("OVERTIME");
    } else {
        printf("OVERTIME LOCKED");
    }
    gotoxy(7u, 15u);
    printf("B BACK");
    return last_option;
}

void story_draw_menu_fish(uint8_t selection, uint8_t frame) BANKED {
    move_metasprite_ex(
        fish_metasprites[frame & 1u],
        0u,
        OAMF_CGB_PAL0,
        0u,
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + 24u),
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + 44u + (selection * 24u))
    );
    hide_sprites_range(2u, MAX_HARDWARE_SPRITES);
}

uint8_t story_update_menu(
    uint8_t *selection,
    uint8_t last_option,
    uint8_t pressed
) BANKED {
    if ((pressed & J_B) != 0u) {
        return STORY_MENU_ACTION_BACK;
    }
    if ((pressed & J_UP) != 0u) {
        *selection = (*selection == 0u)
            ? last_option
            : (uint8_t)(*selection - 1u);
    } else if ((pressed & J_DOWN) != 0u) {
        ++*selection;
        if (*selection > last_option) {
            *selection = 0u;
        }
    } else if ((pressed & (J_A | J_START)) != 0u) {
        return STORY_MENU_ACTION_SELECT;
    }
    return STORY_MENU_ACTION_NONE;
}

static void story_print_map_location(uint8_t shift) {
    switch (shift) {
        case 0u: printf("CORAL NURSERY"); break;
        case 1u: printf("KELP FOREST"); break;
        case 2u: printf("OLD REEF"); break;
        case 3u: printf("DEEP TRENCH"); break;
        default: printf("HEART PUMP"); break;
    }
}

void story_draw_map(
    uint8_t active_shift,
    bool ending_next
) BANKED {
    uint8_t index;
    uint8_t marker_x;
    uint8_t marker_y;
    const unsigned char *marker_source;

    set_bkg_data(STORY_MAP_TILE_BASE, story_map_TILE_COUNT, story_map_tiles);
    set_bkg_based_tiles(
        0u,
        0u,
        STORY_MAP_WIDTH_TILES,
        STORY_MAP_HEIGHT_TILES,
        story_map_map,
        STORY_MAP_TILE_BASE
    );
    set_bkg_based_tiles(
        18u,
        13u,
        2u,
        1u,
        story_map_map,
        STORY_MAP_TILE_BASE
    );

    if (_cpu == CGB_TYPE) {
        set_bkg_palette(0u, 8u, story_map_screen_palettes);
        set_sprite_palette(0u, 1u, story_color_schemes[active_shift].fish);
        story_set_map_attributes(5u, 2u, 10u, 1u, 0u);
        story_set_map_attributes(15u, 4u, 2u, 2u, 0u);
        story_set_map_attributes(5u, 7u, 10u, 1u, 0u);
        story_set_map_attributes(3u, 9u, 1u, 1u, 0u);
    }

    for (index = 0u; index < CAMPAIGN_SHIFT_COUNT; ++index) {
        if (ending_next || (index < active_shift)) {
            marker_source = &story_map_map[STORY_MAP_REPAIRED_SOURCE];
        } else if (index > active_shift) {
            marker_source = &story_map_map[STORY_MAP_LOCKED_SOURCE];
        } else {
            marker_source = NULL;
        }

        if (_cpu == CGB_TYPE) {
            story_set_map_attributes(
                story_map_node_x[index],
                story_map_node_y[index],
                3u,
                3u,
                (index > active_shift) && !ending_next
                    ? 1u
                    : (uint8_t)(3u + index)
            );
            if ((index <= active_shift) || ending_next) {
                story_set_map_attributes(
                    story_map_node_x[index],
                    (uint8_t)(story_map_node_y[index] + 2u),
                    3u,
                    1u,
                    0u
                );
            }
        }

        if (marker_source != NULL) {
            marker_x = ((index == 1u) || (index == 2u)) ? 18u : 1u;
            marker_y = (uint8_t)(story_map_node_y[index] + 1u);
            if (_cpu == CGB_TYPE) {
                story_set_map_attributes(
                    marker_x,
                    marker_y,
                    1u,
                    1u,
                    (index > active_shift) && !ending_next
                        ? 1u
                        : (uint8_t)(3u + index)
                );
            }
            set_bkg_based_tiles(
                marker_x,
                marker_y,
                1u,
                1u,
                marker_source,
                STORY_MAP_TILE_BASE
            );
        }
    }

    gotoxy(5u, 0u);
    printf("REEF ROUTE");

    gotoxy(2u, 14u);
    if (ending_next) {
        printf("ALL AREAS REPAIRED");
        gotoxy(3u, 16u); printf("START ENDING");
    } else {
        printf("AT ");
        story_print_map_location(active_shift);
        gotoxy(3u, 16u);
        printf("START AREA %u", (uint16_t)(active_shift + 1u));
    }
    gotoxy(7u, 17u);
    printf("B MENU");

    story_draw_map_fish(active_shift, 0u);
}

void story_draw_map_fish(uint8_t active_shift, uint8_t frame) BANKED {
    uint8_t center_x;
    uint8_t center_y;

    if ((active_shift == 1u) || (active_shift == 2u)) {
        center_x = 152u;
    } else {
        center_x = 8u;
    }
    center_y = (uint8_t)((story_map_node_y[active_shift] * 8u) + 12u);
    move_metasprite_ex(
        fish_metasprites[frame & 1u],
        0u,
        OAMF_CGB_PAL0,
        0u,
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_X + center_x),
        (uint8_t)(DEVICE_SPRITE_PX_OFFSET_Y + center_y)
    );
    hide_sprites_range(2u, MAX_HARDWARE_SPRITES);
}

void story_draw_briefing(uint8_t shift) BANKED {
    gotoxy(4u, 1u);
    printf("AREA %u OF 5", (uint16_t)(shift + 1u));

    switch (shift) {
        case 0u:
            gotoxy(3u, 3u); printf("CORAL NURSERY");
            gotoxy(3u, 5u); printf("BABY CORAL NEED");
            gotoxy(5u, 6u); printf("CLEAN WATER");
            gotoxy(2u, 8u); printf("REPAIR FIVE LINES");
            break;
        case 1u:
            gotoxy(4u, 3u); printf("KELP FOREST");
            gotoxy(4u, 5u); printf("THE KELP IS");
            gotoxy(2u, 6u); printf("LOSING PRESSURE");
            gotoxy(2u, 8u); printf("CLEAR THE CLOGS");
            break;
        case 2u:
            gotoxy(6u, 3u); printf("OLD REEF");
            gotoxy(3u, 5u); printf("ANCIENT PIPES");
            gotoxy(5u, 6u); printf("TWIST BELOW");
            gotoxy(2u, 8u); printf("PLAN LONG ROUTES");
            break;
        case 3u:
            gotoxy(4u, 3u); printf("DEEP TRENCH");
            gotoxy(2u, 5u); printf("CURRENTS RUN FAST");
            gotoxy(2u, 6u); printf("DARK WATER RISES");
            gotoxy(2u, 8u); printf("KEEP IT FLOWING");
            break;
        default:
            gotoxy(5u, 3u); printf("HEART PUMP");
            gotoxy(3u, 5u); printf("THE WHOLE REEF");
            gotoxy(3u, 6u); printf("DEPENDS ON THIS");
            gotoxy(2u, 8u); printf("ONE FINAL AREA");
            break;
    }

    gotoxy(3u, 13u);
    printf("START DIVE");
    gotoxy(5u, 15u);
    printf("B TO MAP");
}

void story_draw_shift_complete(
    uint8_t shift,
    uint8_t streak,
    uint8_t longest_route,
    int32_t score,
    uint16_t bonus
) BANKED {
    gotoxy(3u, 1u);
    printf("AREA RESTORED");
    gotoxy(2u, 3u);
    switch (shift) {
        case 0u: printf("CORAL DRINKS AGAIN"); break;
        case 1u: printf("THE KELP RISES"); break;
        case 2u: printf("OLD REEF AWAKES"); break;
        default: printf("TRENCH LIGHTS GLOW"); break;
    }
    gotoxy(3u, 5u); printf("REPAIRS 5 OF 5");
    gotoxy(4u, 7u); printf("STREAK %u", (uint16_t)streak);
    gotoxy(4u, 8u); printf("LONGEST %u", (uint16_t)longest_route);
    gotoxy(4u, 10u); printf("BONUS %u", bonus);
    gotoxy(4u, 11u); printf("SCORE "); story_print_score(score);
    gotoxy(2u, 14u); printf("START NEXT AREA");
    gotoxy(5u, 16u); printf("B TO TITLE");
}

void story_draw_ending(int32_t score) BANKED {
    gotoxy(3u, 1u); printf("REEF RESTORED");
    gotoxy(2u, 4u); printf("HEART PUMP SINGS");
    gotoxy(2u, 6u); printf("CLEAR WATER FLOWS");
    gotoxy(3u, 7u); printf("TO EVERY HOME");
    gotoxy(2u, 10u); printf("YOU SAVED THE REEF");
    gotoxy(4u, 12u); printf("FINAL SCORE");
    gotoxy(7u, 13u); story_print_score(score);
    gotoxy(2u, 15u); printf("START OVERTIME");
    gotoxy(5u, 16u); printf("B TO TITLE");
}

void story_draw_results(
    uint8_t shift,
    uint8_t jobs,
    uint8_t longest_route,
    uint8_t best_streak,
    int32_t score,
    bool has_continue
) BANKED {
    gotoxy(5u, 1u); printf("DIVE ENDED");
    gotoxy(4u, 3u); printf("SCORE "); story_print_score(score);
    gotoxy(3u, 5u); printf("AREA %u OF 5", (uint16_t)(shift + 1u));
    gotoxy(3u, 6u); printf("REPAIRS %u OF 5", (uint16_t)jobs);
    gotoxy(4u, 8u); printf("LONGEST %u", (uint16_t)longest_route);
    gotoxy(4u, 9u); printf("BEST STREAK %u", (uint16_t)best_streak);
    if (has_continue) {
        gotoxy(3u, 12u); printf("CONTINUE SAVED");
    }
    gotoxy(3u, 16u); printf("B/START TO TITLE");
}

void story_draw_high_score_rows(
    const HighScoreTable *table,
    uint8_t first_row,
    uint8_t marked_rank
) BANKED {
    uint8_t index;

    for (index = 0u; index < HIGH_SCORE_COUNT; ++index) {
        uint8_t row;

        row = (uint8_t)(first_row + index);
        gotoxy(1u, row);
        printf((index == marked_rank) ? ">" : " ");
        gotoxy(2u, row);
        if (table->entries[index].score == 0u) {
            printf("%u  0", (uint16_t)(index + 1u));
        } else {
            printf(
                "%u  %u",
                (uint16_t)(index + 1u),
                table->entries[index].score
            );
            gotoxy(13u, row);
            printf("C%u", (uint16_t)table->entries[index].contracts);
        }
    }
}

void story_draw_arcade_results(
    const HighScoreTable *table,
    uint8_t marked_rank,
    int32_t score,
    uint8_t contracts
) BANKED {
    gotoxy(5u, 1u); printf("GAME OVER");
    gotoxy(4u, 3u); printf("SCORE "); story_print_score(score);
    gotoxy(2u, 4u); printf("CONTRACTS %u", (uint16_t)contracts);
    gotoxy(5u, 6u); printf("TOP SCORES");
    story_draw_high_score_rows(table, 8u, marked_rank);

    if (marked_rank == 0u) {
        gotoxy(3u, 14u); printf("NEW TOP SCORE");
    } else if (marked_rank != HIGH_SCORE_NO_RANK) {
        gotoxy(5u, 14u); printf("NEW TOP 5");
    }
    gotoxy(3u, 16u); printf("B/START TO TITLE");
}
