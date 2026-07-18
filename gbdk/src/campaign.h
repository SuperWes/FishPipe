#ifndef FISH_PIPE_CAMPAIGN_H
#define FISH_PIPE_CAMPAIGN_H

#include <stdbool.h>
#include <stdint.h>

#define CAMPAIGN_SHIFT_COUNT 5u
#define CAMPAIGN_SAVE_SIZE 8u

typedef struct CampaignProgress {
    uint8_t unlocked_shift;
    bool completed;
} CampaignProgress;

void campaign_reset(CampaignProgress *progress);
bool campaign_has_continue(const CampaignProgress *progress);
bool campaign_unlock_shift(CampaignProgress *progress, uint8_t shift);
bool campaign_mark_completed(CampaignProgress *progress);
void campaign_encode(
    const CampaignProgress *progress,
    uint8_t save_data[CAMPAIGN_SAVE_SIZE]
);
bool campaign_decode(
    CampaignProgress *progress,
    const uint8_t save_data[CAMPAIGN_SAVE_SIZE]
);

#endif
