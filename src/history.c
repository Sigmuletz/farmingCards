#include "history.h"

#include <string.h>

Sample HistorySample(const Farm *farm)
{
    Sample sample = { .time = farm->time, .gained = farm->gained, .trades = farm->trades };
    for (int crop = 0; crop < CROP_COUNT; crop++) {
        sample.owned.crops[crop] = farm->crops[crop];
        sample.owned.seeds[crop] = farm->seeds[crop];
        sample.used.crops[crop] = farm->gained.crops[crop] - farm->crops[crop];
        sample.used.seeds[crop] = farm->gained.seeds[crop] - farm->seeds[crop];
    }
    sample.owned.coins = farm->coins;
    sample.used.coins = farm->gained.coins - farm->coins;
    memcpy(sample.cardsUsed, farm->cardsUsed, sizeof sample.cardsUsed);
    memcpy(sample.toolPlotsUsed, farm->toolPlotsUsed, sizeof sample.toolPlotsUsed);
    return sample;
}

void HistoryReset(History *history, const Farm *farm)
{
    history->samples[0] = HistorySample(farm);
    history->count = 1;
    history->interval = 1;
}

void HistoryUpdate(History *history, const Farm *farm)
{
    if (farm->time < history->samples[history->count - 1].time + history->interval) return;

    if (history->count == HISTORY_SAMPLES) {
        // Keep the whole life of the farm, with less detail.
        for (int i = 0; i < HISTORY_SAMPLES/2; i++) history->samples[i] = history->samples[i*2];
        history->count = HISTORY_SAMPLES/2;
        history->interval *= 2;
    }
    history->samples[history->count++] = HistorySample(farm);
}
