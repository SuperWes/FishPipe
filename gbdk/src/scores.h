#ifndef FISH_PIPE_SCORES_H
#define FISH_PIPE_SCORES_H

#include <stdbool.h>
#include <stdint.h>

#define HIGH_SCORE_COUNT 5u
#define HIGH_SCORE_NO_RANK 0xffu
#define HIGH_SCORE_SAVE_SIZE 21u

typedef struct HighScoreEntry {
    uint16_t score;
    uint8_t contracts;
} HighScoreEntry;

typedef struct HighScoreTable {
    HighScoreEntry entries[HIGH_SCORE_COUNT];
} HighScoreTable;

void high_scores_reset(HighScoreTable *table);
uint8_t high_scores_insert(
    HighScoreTable *table,
    uint16_t score,
    uint8_t contracts
);
void high_scores_encode(
    const HighScoreTable *table,
    uint8_t save_data[HIGH_SCORE_SAVE_SIZE]
);
bool high_scores_decode(
    HighScoreTable *table,
    const uint8_t save_data[HIGH_SCORE_SAVE_SIZE]
);

#endif
