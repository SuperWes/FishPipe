#include "rules.h"

static const uint8_t fall_speeds[] = {6u, 7u, 8u, 10u, 12u, 15u};

uint16_t rules_chain_score(uint8_t chain_length, uint8_t endpoint_matches) {
    uint16_t length;
    uint16_t result;

    length = chain_length;
    result = (uint16_t)(length * length * CHAIN_SCORE_MULTIPLIER);
    if ((endpoint_matches > 2u)) {
        endpoint_matches = 2u;
    }
    if ((endpoint_matches != 0u) && (chain_length != 0u)) {
        result = (uint16_t)(
            result + ((uint16_t)endpoint_matches * ENDPOINT_MATCH_BONUS) +
            (length * endpoint_matches * MATCHED_PIPE_BONUS)
        );
    }

    return result;
}

uint16_t rules_flush_penalty(uint8_t consecutive_flushes) {
    switch (consecutive_flushes) {
        case 0u:
            return 0u;
        case 1u:
            return 50u;
        case 2u:
            return 150u;
        case 3u:
            return 300u;
        default:
            return 500u;
    }
}

uint16_t rules_story_streak_bonus(uint8_t contract_streak) {
    uint16_t bonus;

    bonus = (uint16_t)contract_streak * STORY_STREAK_BONUS_STEP;
    return (bonus > STORY_STREAK_BONUS_CAP)
        ? STORY_STREAK_BONUS_CAP
        : bonus;
}

int32_t rules_add_score(int32_t score, uint16_t points) {
    score += points;
    return (score > SCORE_MAXIMUM) ? SCORE_MAXIMUM : score;
}

int32_t rules_subtract_score(int32_t score, uint16_t penalty) {
    score -= penalty;
    return (score < SCORE_MINIMUM) ? SCORE_MINIMUM : score;
}

uint8_t rules_level(uint16_t pieces_landed) {
    if (pieces_landed >= 70u) {
        return 5u;
    }
    if (pieces_landed >= 52u) {
        return 4u;
    }
    if (pieces_landed >= 36u) {
        return 3u;
    }
    if (pieces_landed >= 22u) {
        return 2u;
    }
    if (pieces_landed >= 10u) {
        return 1u;
    }
    return 0u;
}

uint8_t rules_fall_speed(uint16_t pieces_landed) {

    return rules_fall_speed_with_bonus(pieces_landed, 0u);
}

uint8_t rules_fall_speed_with_bonus(
    uint16_t pieces_landed,
    uint8_t level_bonus
) {
    uint8_t level;

    level = rules_level(pieces_landed);
    if (level_bonus > (uint8_t)(5u - level)) {
        level = 5u;
    } else {
        level = (uint8_t)(level + level_bonus);
    }
    return fall_speeds[level];
}
