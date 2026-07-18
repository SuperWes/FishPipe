#include "campaign.h"

#define CAMPAIGN_SAVE_VERSION 1u

static const uint8_t campaign_magic[4] = {'F', 'P', 'C', 'P'};

static uint8_t campaign_checksum(
    const uint8_t save_data[CAMPAIGN_SAVE_SIZE]
) {
    uint8_t checksum;
    uint8_t index;

    checksum = 0x37u;
    for (index = 0u; index < (CAMPAIGN_SAVE_SIZE - 1u); ++index) {
        checksum = (uint8_t)((checksum << 3u) | (checksum >> 5u));
        checksum = (uint8_t)(checksum ^ save_data[index] ^ index);
    }
    return checksum;
}

void campaign_reset(CampaignProgress *progress) {
    progress->unlocked_shift = 0u;
    progress->completed = false;
}

bool campaign_has_continue(const CampaignProgress *progress) {
    return (progress->unlocked_shift != 0u) || progress->completed;
}

bool campaign_unlock_shift(CampaignProgress *progress, uint8_t shift) {
    if ((shift >= CAMPAIGN_SHIFT_COUNT) ||
        (shift <= progress->unlocked_shift)) {
        return false;
    }

    progress->unlocked_shift = shift;
    return true;
}

bool campaign_mark_completed(CampaignProgress *progress) {
    bool changed;

    changed = !progress->completed ||
        (progress->unlocked_shift != (CAMPAIGN_SHIFT_COUNT - 1u));
    progress->unlocked_shift = CAMPAIGN_SHIFT_COUNT - 1u;
    progress->completed = true;
    return changed;
}

void campaign_encode(
    const CampaignProgress *progress,
    uint8_t save_data[CAMPAIGN_SAVE_SIZE]
) {
    uint8_t index;

    for (index = 0u; index < 4u; ++index) {
        save_data[index] = campaign_magic[index];
    }
    save_data[4] = CAMPAIGN_SAVE_VERSION;
    save_data[5] = progress->unlocked_shift;
    save_data[6] = progress->completed ? 1u : 0u;
    save_data[7] = campaign_checksum(save_data);
}

bool campaign_decode(
    CampaignProgress *progress,
    const uint8_t save_data[CAMPAIGN_SAVE_SIZE]
) {
    uint8_t index;

    for (index = 0u; index < 4u; ++index) {
        if (save_data[index] != campaign_magic[index]) {
            return false;
        }
    }
    if ((save_data[4] != CAMPAIGN_SAVE_VERSION) ||
        (save_data[7] != campaign_checksum(save_data)) ||
        (save_data[5] >= CAMPAIGN_SHIFT_COUNT) ||
        (save_data[6] > 1u) ||
        ((save_data[6] != 0u) &&
         (save_data[5] != (CAMPAIGN_SHIFT_COUNT - 1u)))) {
        return false;
    }

    progress->unlocked_shift = save_data[5];
    progress->completed = (save_data[6] != 0u);
    return true;
}
