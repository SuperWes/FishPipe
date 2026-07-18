#ifndef FISH_PIPE_CAMPAIGN_H
#define FISH_PIPE_CAMPAIGN_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __SDCC
#include <gbdk/platform.h>
#define CAMPAIGN_BANKED BANKED
#else
#define CAMPAIGN_BANKED
#endif

#define CAMPAIGN_SHIFT_COUNT 5u
#define CAMPAIGN_SAVE_SIZE 8u

typedef struct CampaignProgress {
    uint8_t unlocked_shift;
    bool completed;
    bool tutorial_completed;
} CampaignProgress;

void campaign_reset(CampaignProgress *progress) CAMPAIGN_BANKED;
bool campaign_has_continue(
    const CampaignProgress *progress
) CAMPAIGN_BANKED;
bool campaign_unlock_shift(
    CampaignProgress *progress,
    uint8_t shift
) CAMPAIGN_BANKED;
bool campaign_mark_completed(
    CampaignProgress *progress
) CAMPAIGN_BANKED;
bool campaign_mark_tutorial_completed(
    CampaignProgress *progress
) CAMPAIGN_BANKED;
void campaign_encode(
    const CampaignProgress *progress,
    uint8_t save_data[CAMPAIGN_SAVE_SIZE]
) CAMPAIGN_BANKED;
bool campaign_decode(
    CampaignProgress *progress,
    const uint8_t save_data[CAMPAIGN_SAVE_SIZE]
) CAMPAIGN_BANKED;

#endif
