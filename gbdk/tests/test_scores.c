#include "scores.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_insertion_and_ranking(void) {
    HighScoreTable table;

    high_scores_reset(&table);
    assert(high_scores_insert(&table, 0u, 10u) == HIGH_SCORE_NO_RANK);
    assert(high_scores_insert(&table, 500u, 1u) == 0u);
    assert(high_scores_insert(&table, 1000u, 2u) == 0u);
    assert(high_scores_insert(&table, 750u, 1u) == 1u);
    assert(high_scores_insert(&table, 750u, 3u) == 1u);
    assert(high_scores_insert(&table, 750u, 2u) == 2u);

    assert(table.entries[0].score == 1000u);
    assert(table.entries[1].score == 750u);
    assert(table.entries[1].contracts == 3u);
    assert(table.entries[2].score == 750u);
    assert(table.entries[2].contracts == 2u);
    assert(table.entries[3].score == 750u);
    assert(table.entries[3].contracts == 1u);
    assert(table.entries[4].score == 500u);

    assert(high_scores_insert(&table, 100u, 0u) == HIGH_SCORE_NO_RANK);
}

static void test_save_round_trip(void) {
    HighScoreTable decoded;
    HighScoreTable table;
    uint8_t save_data[HIGH_SCORE_SAVE_SIZE];
    uint8_t index;

    high_scores_reset(&table);
    high_scores_insert(&table, 65535u, 255u);
    high_scores_insert(&table, 12345u, 12u);
    high_scores_insert(&table, 42u, 1u);
    high_scores_encode(&table, save_data);

    assert(high_scores_decode(&decoded, save_data));
    for (index = 0u; index < HIGH_SCORE_COUNT; ++index) {
        assert(decoded.entries[index].score == table.entries[index].score);
        assert(
            decoded.entries[index].contracts == table.entries[index].contracts
        );
    }

    save_data[8] ^= 0x40u;
    assert(!high_scores_decode(&decoded, save_data));
}

static void test_blank_save_is_rejected(void) {
    HighScoreTable table;
    uint8_t save_data[HIGH_SCORE_SAVE_SIZE];

    memset(save_data, 0xff, sizeof(save_data));
    assert(!high_scores_decode(&table, save_data));
    memset(save_data, 0x00, sizeof(save_data));
    assert(!high_scores_decode(&table, save_data));
}

int main(void) {
    test_insertion_and_ranking();
    test_save_round_trip();
    test_blank_save_is_rejected();

    puts("score tests passed");
    return 0;
}
