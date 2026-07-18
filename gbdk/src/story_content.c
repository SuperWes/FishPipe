#pragma bank 255

#include "story_content.h"

#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>

#include "campaign.h"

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

static void story_print_score(int32_t score) {
    if (score < 0L) {
        printf("-%u", (uint16_t)(-score));
    } else {
        printf("%u", (uint16_t)score);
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
    set_sprite_palette(3u, 1u, scheme->junk);
}

void story_load_text_colors(uint8_t shift) BANKED {
    if (_cpu == CGB_TYPE) {
        set_bkg_palette(2u, 1u, story_color_schemes[shift].ui);
    }
}

void story_draw_menu(
    uint8_t unlocked_shift,
    bool has_continue,
    bool overtime_unlocked
) BANKED {
    gotoxy(5u, 1u);
    printf("STORY MODE");
    gotoxy(4u, 4u);
    printf("A NEW GAME");
    gotoxy(2u, 7u);
    if (has_continue) {
        printf("START CONTINUE %u", (uint16_t)(unlocked_shift + 1u));
    } else {
        printf("NO CONTINUE YET");
    }
    if (overtime_unlocked) {
        gotoxy(2u, 10u);
        printf("SELECT OVERTIME");
    }
    gotoxy(5u, 15u);
    printf("B TO TITLE");
}

void story_draw_briefing(uint8_t shift) BANKED {
    gotoxy(4u, 1u);
    printf("SHIFT %u OF 5", (uint16_t)(shift + 1u));

    switch (shift) {
        case 0u:
            gotoxy(3u, 3u); printf("CORAL NURSERY");
            gotoxy(3u, 5u); printf("BABY CORAL NEED");
            gotoxy(5u, 6u); printf("FRESH WATER");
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
            gotoxy(2u, 8u); printf("ONE FINAL SHIFT");
            break;
    }

    gotoxy(3u, 13u);
    printf("START TO WORK");
    gotoxy(5u, 15u);
    printf("B TO MENU");
}

void story_draw_shift_complete(
    uint8_t shift,
    uint8_t streak,
    uint8_t longest_route,
    int32_t score,
    uint16_t bonus
) BANKED {
    gotoxy(3u, 1u);
    printf("SHIFT COMPLETE");
    gotoxy(2u, 3u);
    switch (shift) {
        case 0u: printf("CORAL DRINKS AGAIN"); break;
        case 1u: printf("THE KELP RISES"); break;
        case 2u: printf("OLD REEF AWAKES"); break;
        default: printf("TRENCH LIGHTS GLOW"); break;
    }
    gotoxy(4u, 5u); printf("JOBS 5 OF 5");
    gotoxy(4u, 7u); printf("STREAK %u", (uint16_t)streak);
    gotoxy(4u, 8u); printf("LONGEST %u", (uint16_t)longest_route);
    gotoxy(4u, 10u); printf("BONUS %u", bonus);
    gotoxy(4u, 11u); printf("SCORE "); story_print_score(score);
    gotoxy(2u, 14u); printf("START NEXT SHIFT");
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
    gotoxy(5u, 1u); printf("STORY OVER");
    gotoxy(4u, 3u); printf("SCORE "); story_print_score(score);
    gotoxy(3u, 5u); printf("SHIFT %u OF 5", (uint16_t)(shift + 1u));
    gotoxy(4u, 6u); printf("JOBS %u OF 5", (uint16_t)jobs);
    gotoxy(4u, 8u); printf("LONGEST %u", (uint16_t)longest_route);
    gotoxy(4u, 9u); printf("BEST STREAK %u", (uint16_t)best_streak);
    if (has_continue) {
        gotoxy(3u, 12u); printf("CONTINUE SAVED");
    }
    gotoxy(3u, 16u); printf("START TO TITLE");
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
