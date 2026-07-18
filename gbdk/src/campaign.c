#ifdef __SDCC
#pragma bank 255
#endif

#include "campaign.h"

#define CAMPAIGN_SAVE_VERSION 1u
#define CAMPAIGN_FLAG_COMPLETED 0x01u
#define CAMPAIGN_FLAG_TUTORIAL_COMPLETED 0x02u
#define CAMPAIGN_FLAG_MASK \
    (CAMPAIGN_FLAG_COMPLETED | CAMPAIGN_FLAG_TUTORIAL_COMPLETED)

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

void campaign_reset(CampaignProgress *progress) CAMPAIGN_BANKED {
    progress->unlocked_shift = 0u;
    progress->completed = false;
    progress->tutorial_completed = false;
}

bool campaign_has_continue(
    const CampaignProgress *progress
) CAMPAIGN_BANKED {
    return (progress->unlocked_shift != 0u) || progress->completed;
}

bool campaign_unlock_shift(
    CampaignProgress *progress,
    uint8_t shift
) CAMPAIGN_BANKED {
    if ((shift >= CAMPAIGN_SHIFT_COUNT) ||
        (shift <= progress->unlocked_shift)) {
        return false;
    }

    progress->unlocked_shift = shift;
    return true;
}

bool campaign_mark_completed(
    CampaignProgress *progress
) CAMPAIGN_BANKED {
    bool changed;

    changed = !progress->completed || !progress->tutorial_completed ||
        (progress->unlocked_shift != (CAMPAIGN_SHIFT_COUNT - 1u));
    progress->unlocked_shift = CAMPAIGN_SHIFT_COUNT - 1u;
    progress->completed = true;
    progress->tutorial_completed = true;
    return changed;
}

bool campaign_mark_tutorial_completed(
    CampaignProgress *progress
) CAMPAIGN_BANKED {
    if (progress->tutorial_completed) {
        return false;
    }

    progress->tutorial_completed = true;
    return true;
}

void campaign_encode(
    const CampaignProgress *progress,
    uint8_t save_data[CAMPAIGN_SAVE_SIZE]
) CAMPAIGN_BANKED {
    uint8_t index;

    for (index = 0u; index < 4u; ++index) {
        save_data[index] = campaign_magic[index];
    }
    save_data[4] = CAMPAIGN_SAVE_VERSION;
    save_data[5] = progress->unlocked_shift;
    save_data[6] = 0u;
    if (progress->completed) {
        save_data[6] |= CAMPAIGN_FLAG_COMPLETED;
    }
    if (progress->tutorial_completed) {
        save_data[6] |= CAMPAIGN_FLAG_TUTORIAL_COMPLETED;
    }
    save_data[7] = campaign_checksum(save_data);
}

bool campaign_decode(
    CampaignProgress *progress,
    const uint8_t save_data[CAMPAIGN_SAVE_SIZE]
) CAMPAIGN_BANKED {
    uint8_t index;

    for (index = 0u; index < 4u; ++index) {
        if (save_data[index] != campaign_magic[index]) {
            return false;
        }
    }
    if ((save_data[4] != CAMPAIGN_SAVE_VERSION) ||
        (save_data[7] != campaign_checksum(save_data)) ||
        (save_data[5] >= CAMPAIGN_SHIFT_COUNT) ||
        ((save_data[6] & (uint8_t)~CAMPAIGN_FLAG_MASK) != 0u) ||
        ((save_data[6] & CAMPAIGN_FLAG_COMPLETED) != 0u &&
         (save_data[5] != (CAMPAIGN_SHIFT_COUNT - 1u)))) {
        return false;
    }

    progress->unlocked_shift = save_data[5];
    progress->completed =
        (save_data[6] & CAMPAIGN_FLAG_COMPLETED) != 0u;
    progress->tutorial_completed =
        (save_data[6] & CAMPAIGN_FLAG_TUTORIAL_COMPLETED) != 0u;
    if ((progress->unlocked_shift != 0u) || progress->completed) {
        progress->tutorial_completed = true;
    }
    return true;
}
