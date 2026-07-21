#ifndef FISH_PIPE_STORY_CONTENT_H
#define FISH_PIPE_STORY_CONTENT_H

#include <stdbool.h>
#include <stdint.h>
#include <gbdk/platform.h>

#include "board.h"
#include "scores.h"

#define STORY_MENU_ACTION_NONE 0u
#define STORY_MENU_ACTION_BACK 1u
#define STORY_MENU_ACTION_SELECT 2u

#define STORY_FEEDBACK_NONE 0u
#define STORY_FEEDBACK_SCORE 1u
#define STORY_FEEDBACK_FLUSH 2u
#define STORY_FEEDBACK_CONTRACT 3u

typedef struct StoryHudState {
    int32_t score;
    uint16_t feedback_score;
    uint8_t feedback_kind;
    uint8_t feedback_phase;
    uint8_t flush_streak;
    uint8_t contract_streak;
    uint8_t shift_index;
    uint8_t jobs_completed;
    uint8_t level;
    uint8_t contracts_completed;
    uint8_t tutorial_lesson;
    bool feedback_active;
    bool feedback_reset_flush;
    bool story_mode;
    bool overtime;
    bool tutorial;
    bool tutorial_ready;
    bool tutorial_retry;
    bool tutorial_moved;
    bool tutorial_rotated;
} StoryHudState;

typedef struct TutorialLessonSetup {
    uint8_t inlet_row;
    uint8_t outlet_row;
    uint8_t fish_row;
    uint8_t active_column;
    uint8_t active_piece;
    uint8_t active_pixel_y;
    bool active_visible;
} TutorialLessonSetup;

void story_load_gameplay_colors(uint8_t shift) BANKED;
void story_load_text_colors(uint8_t shift) BANKED;
void story_draw_title_menu(void) BANKED;
void story_draw_hud(const StoryHudState *hud) BANKED;
void story_draw_pause_hud(void) BANKED;
void story_draw_tutorial_page(uint8_t page) BANKED;
void story_setup_tutorial_lesson(
    Board *board,
    uint8_t lesson,
    TutorialLessonSetup *setup
) BANKED;
uint8_t story_draw_menu(
    uint8_t unlocked_shift,
    bool has_continue,
    bool overtime_unlocked
) BANKED;
void story_draw_menu_fish(uint8_t selection, uint8_t frame) BANKED;
uint8_t story_update_menu(
    uint8_t *selection,
    uint8_t last_option,
    uint8_t pressed
) BANKED;
void story_draw_map(
    uint8_t active_shift,
    bool ending_next
) BANKED;
void story_draw_map_fish(uint8_t active_shift, uint8_t frame) BANKED;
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
void story_draw_arcade_results(
    const HighScoreTable *table,
    uint8_t marked_rank,
    int32_t score,
    uint8_t contracts
) BANKED;

#endif
