// Remembers how the farm changed over time, for the graph in the admin panel.
#ifndef HISTORY_H
#define HISTORY_H

#include "farm.h"

#define HISTORY_SAMPLES 240     // Even, because a full history drops every other sample

typedef struct {
    double time;                // Game seconds since the farm started
    Goods owned;                // Crops in hand and in warehouses count together
    Goods gained;               // Totals since the farm started
    Goods used;
    int cardsUsed[CARD_COUNT];
    int toolPlotsUsed[TOOL_COUNT];
    Trades trades;
} Sample;

typedef struct {
    Sample samples[HISTORY_SAMPLES];    // Oldest first
    int count;
    double interval;            // Game seconds between samples. Doubles each time the history fills up.
} History;

Sample HistorySample(const Farm *farm);     // The farm as it is now
void HistoryReset(History *history, const Farm *farm);
void HistoryUpdate(History *history, const Farm *farm);     // Call after every FarmUpdate

#endif
