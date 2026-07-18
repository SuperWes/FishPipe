#ifndef FISH_PIPE_STORY_CONTENT_H
#define FISH_PIPE_STORY_CONTENT_H

#include <stdbool.h>
#include <stdint.h>
#include <gbdk/platform.h>

#include "scores.h"

void story_load_gameplay_colors(uint8_t shift) BANKED;
void story_load_text_colors(uint8_t shift) BANKED;
void story_draw_menu(
    uint8_t unlocked_shift,
    bool has_continue,
    bool overtime_unlocked
) BANKED;
void story_draw_briefing(uint8_t shift) BANKED;
void story_draw_shift_complete(
    uint8_t shift,
    uint8_t streak,
    uint8_t longest_route,
    int32_t score,
    uint16_t bonus
) BANKED;
void story_draw_ending(int32_t score) BANKED;
void story_draw_results(
    uint8_t shift,
    uint8_t jobs,
    uint8_t longest_route,
    uint8_t best_streak,
    int32_t score,
    bool has_continue
) BANKED;
void story_draw_high_score_rows(
    const HighScoreTable *table,
    uint8_t first_row,
    uint8_t marked_rank
) BANKED;

#endif
