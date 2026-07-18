#include "campaign.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_progression(void) {
    CampaignProgress progress;

    campaign_reset(&progress);
    assert(progress.unlocked_shift == 0u);
    assert(!progress.completed);
    assert(!progress.tutorial_completed);
    assert(!campaign_has_continue(&progress));

    assert(campaign_mark_tutorial_completed(&progress));
    assert(progress.tutorial_completed);
    assert(!campaign_mark_tutorial_completed(&progress));

    assert(campaign_unlock_shift(&progress, 1u));
    assert(progress.unlocked_shift == 1u);
    assert(campaign_has_continue(&progress));
    assert(!campaign_unlock_shift(&progress, 1u));
    assert(!campaign_unlock_shift(&progress, 0u));
    assert(!campaign_unlock_shift(&progress, CAMPAIGN_SHIFT_COUNT));

    assert(campaign_mark_completed(&progress));
    assert(progress.unlocked_shift == CAMPAIGN_SHIFT_COUNT - 1u);
    assert(progress.completed);
    assert(!campaign_mark_completed(&progress));
}

static void test_save_round_trip(void) {
    CampaignProgress progress;
    CampaignProgress decoded;
    uint8_t save_data[CAMPAIGN_SAVE_SIZE];

    campaign_reset(&progress);
    campaign_unlock_shift(&progress, 3u);
    campaign_encode(&progress, save_data);
    assert(campaign_decode(&decoded, save_data));
    assert(decoded.unlocked_shift == 3u);
    assert(!decoded.completed);
    assert(decoded.tutorial_completed);

    campaign_mark_completed(&progress);
    campaign_encode(&progress, save_data);
    assert(campaign_decode(&decoded, save_data));
    assert(decoded.unlocked_shift == 4u);
    assert(decoded.completed);
    assert(decoded.tutorial_completed);

    campaign_reset(&progress);
    campaign_mark_tutorial_completed(&progress);
    campaign_encode(&progress, save_data);
    assert(campaign_decode(&decoded, save_data));
    assert(decoded.unlocked_shift == 0u);
    assert(!decoded.completed);
    assert(decoded.tutorial_completed);
}

static void test_invalid_save(void) {
    CampaignProgress progress;
    uint8_t save_data[CAMPAIGN_SAVE_SIZE];

    memset(save_data, 0xff, sizeof(save_data));
    assert(!campaign_decode(&progress, save_data));

    campaign_reset(&progress);
    campaign_encode(&progress, save_data);
    save_data[5] = CAMPAIGN_SHIFT_COUNT;
    assert(!campaign_decode(&progress, save_data));

    campaign_reset(&progress);
    campaign_encode(&progress, save_data);
    save_data[6] = 4u;
    assert(!campaign_decode(&progress, save_data));

    campaign_reset(&progress);
    campaign_encode(&progress, save_data);
    save_data[7] ^= 0x80u;
    assert(!campaign_decode(&progress, save_data));
}

int main(void) {
    test_progression();
    test_save_round_trip();
    test_invalid_save();
    puts("campaign tests passed");
    return 0;
}
