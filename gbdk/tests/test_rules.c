#include "rules.h"

#include <assert.h>
#include <stdio.h>

static void test_chain_scoring(void) {
    assert(rules_chain_score(0u, 0u) == 0u);
    assert(rules_chain_score(1u, 0u) == 20u);
    assert(rules_chain_score(3u, 0u) == 180u);
    assert(rules_chain_score(3u, 1u) == 360u);
    assert(rules_chain_score(3u, 2u) == 540u);
    assert(rules_chain_score(5u, 0u) == 500u);
    assert(rules_chain_score(5u, 1u) == 700u);
    assert(rules_chain_score(5u, 2u) == 900u);
    assert(rules_chain_score(8u, 2u) == 1740u);
    assert(rules_chain_score(5u, 9u) == 900u);
}

static void test_flush_penalties(void) {
    assert(rules_flush_penalty(0u) == 0u);
    assert(rules_flush_penalty(1u) == 50u);
    assert(rules_flush_penalty(2u) == 150u);
    assert(rules_flush_penalty(3u) == 300u);
    assert(rules_flush_penalty(4u) == 500u);
    assert(rules_flush_penalty(20u) == 500u);
}

static void test_score_limits(void) {
    assert(rules_subtract_score(0L, 50u) == -50L);
    assert(rules_subtract_score(100L, 150u) == -50L);
    assert(rules_subtract_score(-950L, 150u) == SCORE_MINIMUM);
    assert(rules_subtract_score(SCORE_MINIMUM, 500u) == SCORE_MINIMUM);
    assert(rules_add_score(-1000L, 180u) == -820L);
    assert(rules_add_score(65000L, 1000u) == SCORE_MAXIMUM);
}

static void test_story_rules(void) {
    assert(rules_story_streak_bonus(0u) == 0u);
    assert(rules_story_streak_bonus(1u) == 100u);
    assert(rules_story_streak_bonus(5u) == 500u);
    assert(rules_story_streak_bonus(10u) == STORY_STREAK_BONUS_CAP);
    assert(rules_story_streak_bonus(255u) == STORY_STREAK_BONUS_CAP);

    assert(rules_fall_speed_with_bonus(0u, 0u) == 6u);
    assert(rules_fall_speed_with_bonus(0u, 1u) == 7u);
    assert(rules_fall_speed_with_bonus(22u, 1u) == 10u);
    assert(rules_fall_speed_with_bonus(52u, 9u) == 15u);
    assert(rules_fall_speed_with_bonus(65535u, 1u) == 15u);
}

static void test_difficulty_bands(void) {
    assert(rules_level(0u) == 0u);
    assert(rules_level(9u) == 0u);
    assert(rules_level(10u) == 1u);
    assert(rules_level(21u) == 1u);
    assert(rules_level(22u) == 2u);
    assert(rules_level(35u) == 2u);
    assert(rules_level(36u) == 3u);
    assert(rules_level(51u) == 3u);
    assert(rules_level(52u) == 4u);
    assert(rules_level(69u) == 4u);
    assert(rules_level(70u) == 5u);
    assert(rules_level(65535u) == 5u);

    assert(rules_fall_speed(0u) == 6u);
    assert(rules_fall_speed(10u) == 7u);
    assert(rules_fall_speed(22u) == 8u);
    assert(rules_fall_speed(36u) == 10u);
    assert(rules_fall_speed(52u) == 12u);
    assert(rules_fall_speed(70u) == 15u);
}

int main(void) {
    test_chain_scoring();
    test_flush_penalties();
    test_score_limits();
    test_story_rules();
    test_difficulty_bands();

    puts("rules tests passed");
    return 0;
}
