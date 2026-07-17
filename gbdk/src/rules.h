#ifndef FISH_PIPE_RULES_H
#define FISH_PIPE_RULES_H

#include <stdint.h>

#define FALL_SUBPIXELS_PER_PIXEL 16u
#define CHAIN_SCORE_MULTIPLIER 20u
#define ENDPOINT_MATCH_BONUS 150u
#define MATCHED_PIPE_BONUS 10u
#define SCORE_MINIMUM (-1000L)
#define SCORE_MAXIMUM 65535L
#define STORY_JOBS_PER_SHIFT 5u
#define STORY_STREAK_BONUS_STEP 100u
#define STORY_STREAK_BONUS_CAP 1000u
#define STORY_SHIFT_BONUS 1000u

uint16_t rules_chain_score(uint8_t chain_length, uint8_t endpoint_matches);
uint16_t rules_flush_penalty(uint8_t consecutive_flushes);
uint16_t rules_story_streak_bonus(uint8_t contract_streak);
int32_t rules_add_score(int32_t score, uint16_t points);
int32_t rules_subtract_score(int32_t score, uint16_t penalty);
uint8_t rules_level(uint16_t pieces_landed);
uint8_t rules_fall_speed(uint16_t pieces_landed);
uint8_t rules_fall_speed_with_bonus(
    uint16_t pieces_landed,
    uint8_t level_bonus
);

#endif
