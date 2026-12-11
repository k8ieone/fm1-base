/* SPDX-License-Identifier: GPL-3.0-only OR MPL-2.0 */
/* The battery's volts and charge from the ADC's counts (plat_battery_mv, plat_battery_percent).
 *
 * PB1 reads the cell through a divider: on one FM-1 (a DTP704060 cell, flash 0x856014), a meter on the battery plug read, with
 * plat_battery_raw settled, on the cell 3.649 V at 552 counts, 3.949 V at 597 and 4.124 V at 624, and on a USB charger 3.693 V
 * at 558.5, 3.712 V at 561, 3.726 V at 563, 3.8415 V at 581, 3.843 V at 582, 3.997 V at 605 and 4.144 V at 627.
 *
 * A line through zero fits the ten at 6.611 mV a count (6.610 is used), every point within 5 mV, rms 2.6 mV (a count's
 * rounding alone is 1.9). A line with an offset gives 6.568 mV a count + 25 mV, 1.4 standard errors from none: the simple
 * scale stays. The scale is from that unit and a 3.3 V reference with a divider near 1:2; BATT_UV_PER_COUNT is the one number
 * to correct. The line holds down to the floor below.
 *
 * The reading has a floor. Below the cell's 3.45 V the count stays at 522 (flickering to 523): on the charger with the cell at
 * 3.370, 3.410 and 3.448 V it read 522, then 3.460 V flickered 522/523 and 3.467 V gave 524, on the line; unplugged it stayed
 * at 522-524 as the cell fell from 3.1 to 3.012 V. Probably the 3.3 V reference comes from the cell and follows it down. So
 * plat_battery_mv reads about 3.45 V for any cell at or below that, and nothing under it can be seen. The pack has a
 * protection board that opens its terminals (the unit found dead read 0 V; the cell inside was about 3.1 V), and the firmware
 * has no cutoff of its own.
 *
 * Two readings taken a few seconds after unplugging, 4.102 V at 622 and 4.116 V at 624, are 9 mV under the line (1.4 and 1.3
 * counts): plat_battery_raw is a 16-reading average (1.55 s), and after the charger's 8 counts go away it reads that much high
 * about 3 s later. They are left out; 624 settled gave 4.124 V.
 *
 * On the charger the cell reads high: 44 mV (6.5 counts) just after plugging in at 3.65 V, 48 mV (8 counts) at 4.0 V (605 counts
 * charging, 597 once unplugged), at about 0.3 A. That is about 7 points of the percentage near the top. The chip cannot see the
 * charger, and the offset presumably depends on the charge current (not measured near full), so nothing is subtracted here.
 *
 * The percentage is a single lithium-polymer cell's open-circuit curve, interpolated linearly between the points of
 * BATT_CURVE. 0 % is the floor, 522 counts (3450 mV), the lowest the chip can read, not where the cell is empty; the curve
 * above it is generic. It is the cell at rest: under load it sags, and on a charger it reads about 45 mV high.
 *
 * Full is where this unit's charger leaves the cell, not the cell's own 4.20 V: it stops with the cell at 631 counts while charging
 * and 629 once unplugged (4.171 V and 4.158 V by the scale above; the FM-1's own
 * load takes nearly all the charger's current there, so its LED stays red until the unit is switched off). 100 % starts at 4.15 V,
 * 628 counts, one under the rested cell so that a count of noise does not show 99. The cell's own voltage there is not measured
 * (the meter has not been above 4.144 V, at 627 counts): the top of the curve is anchored to the counts seen, so the percentage
 * reads 100 when the charger is done, and plat_battery_mv is the scale's estimate. Correct BATT_CURVE's last point for another
 * charger or unit.
 */
#pragma once
#include <stdint.h>

#define BATT_UV_PER_COUNT 6610

static inline int32_t batt_mv(int32_t counts)
{
    return counts > 0 ? (int32_t)(((int64_t)counts * BATT_UV_PER_COUNT + 500) / 1000) : 0;
}

static inline int batt_percent(int32_t mv)
{
    static const struct { int16_t mv, pct; } BATT_CURVE[] = {
        { 3450, 0 }, { 3600, 20 }, { 3700, 35 },
        { 3800, 50 }, { 3900, 65 }, { 4000, 80 }, { 4100, 90 }, { 4150, 100 },
    };
    int i, n = (int)(sizeof BATT_CURVE / sizeof BATT_CURVE[0]);
    if (mv <= BATT_CURVE[0].mv)
        return 0;
    if (mv >= BATT_CURVE[n - 1].mv)
        return 100;
    for (i = 1; i < n; i++)
        if (mv < BATT_CURVE[i].mv)
            return BATT_CURVE[i - 1].pct + (mv - BATT_CURVE[i - 1].mv) * (BATT_CURVE[i].pct - BATT_CURVE[i - 1].pct)
                   / (BATT_CURVE[i].mv - BATT_CURVE[i - 1].mv);
    return 100;
}
