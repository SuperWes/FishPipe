#include "scores.h"

#include <string.h>

#define SAVE_VERSION 1u
#define SAVE_HEADER_SIZE 5u
#define SAVE_ENTRY_SIZE 3u

static const uint8_t save_magic[4] = {'F', 'P', 'H', 'S'};

static bool entry_is_better(
    uint16_t score,
    uint8_t contracts,
    const HighScoreEntry *entry
) {
    return (score > entry->score) ||
        ((score == entry->score) && (contracts > entry->contracts));
}

static uint8_t save_checksum(
    const uint8_t save_data[HIGH_SCORE_SAVE_SIZE]
) {
    uint8_t checksum;
    uint8_t index;

    checksum = 0x5au;
    for (index = 0u; index < (HIGH_SCORE_SAVE_SIZE - 1u); ++index) {
        checksum = (uint8_t)((checksum << 1u) | (checksum >> 7u));
        checksum = (uint8_t)(checksum + save_data[index] + index);
    }
    return checksum;
}

void high_scores_reset(HighScoreTable *table) {
    memset(table, 0, sizeof(*table));
}

uint8_t high_scores_insert(
    HighScoreTable *table,
    uint16_t score,
    uint8_t contracts
) {
    uint8_t index;

    if (score == 0u) {
        return HIGH_SCORE_NO_RANK;
    }

    for (index = 0u; index < HIGH_SCORE_COUNT; ++index) {
        if (entry_is_better(score, contracts, &table->entries[index])) {
            uint8_t shift;

            for (shift = HIGH_SCORE_COUNT - 1u; shift > index; --shift) {
                table->entries[shift] = table->entries[shift - 1u];
            }
            table->entries[index].score = score;
            table->entries[index].contracts = contracts;
            return index;
        }
    }

    return HIGH_SCORE_NO_RANK;
}

void high_scores_encode(
    const HighScoreTable *table,
    uint8_t save_data[HIGH_SCORE_SAVE_SIZE]
) {
    uint8_t index;

    for (index = 0u; index < 4u; ++index) {
        save_data[index] = save_magic[index];
    }
    save_data[4] = SAVE_VERSION;

    for (index = 0u; index < HIGH_SCORE_COUNT; ++index) {
        uint8_t offset;

        offset = (uint8_t)(SAVE_HEADER_SIZE + (index * SAVE_ENTRY_SIZE));
        save_data[offset] = (uint8_t)(table->entries[index].score & 0xffu);
        save_data[offset + 1u] = (uint8_t)(table->entries[index].score >> 8u);
        save_data[offset + 2u] = table->entries[index].contracts;
    }
    save_data[HIGH_SCORE_SAVE_SIZE - 1u] = save_checksum(save_data);
}

bool high_scores_decode(
    HighScoreTable *table,
    const uint8_t save_data[HIGH_SCORE_SAVE_SIZE]
) {
    uint8_t index;

    for (index = 0u; index < 4u; ++index) {
        if (save_data[index] != save_magic[index]) {
            return false;
        }
    }
    if ((save_data[4] != SAVE_VERSION) ||
        (save_data[HIGH_SCORE_SAVE_SIZE - 1u] != save_checksum(save_data))) {
        return false;
    }

    for (index = 0u; index < HIGH_SCORE_COUNT; ++index) {
        uint8_t offset;

        offset = (uint8_t)(SAVE_HEADER_SIZE + (index * SAVE_ENTRY_SIZE));
        table->entries[index].score = (uint16_t)(
            save_data[offset] | ((uint16_t)save_data[offset + 1u] << 8u)
        );
        table->entries[index].contracts = save_data[offset + 2u];
        if ((table->entries[index].score == 0u) &&
            (table->entries[index].contracts != 0u)) {
            return false;
        }
        if ((index != 0u) && entry_is_better(
                table->entries[index].score,
                table->entries[index].contracts,
                &table->entries[index - 1u]
            )) {
            return false;
        }
    }

    return true;
}
