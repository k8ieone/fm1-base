/* SPDX-License-Identifier: GPL-3.0-only OR MPL-2.0 */
/* The battery's volts and charge (device/batt_volts.h): the two readings a meter gave on one unit, the curve's points,
 * and a percentage that never falls as the volts rise.
 *   cc -std=c11 -O2 -Wall -Wextra -Werror -Idevice -o batt_volts_test tests/batt_volts_test.c && ./batt_volts_test */
#include <stdio.h>
#include <stdlib.h>
#include "batt_volts.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

int main(void)
{
    int mv, last = 0;

    /* the meter, on one unit, with the display settled: counts and mV, each within 5 mV (a count is 6.6 mV); 558.5 was between 558
     * and 559 */
    static const int METER[][2] = { { 552, 3649 }, { 559, 3693 }, { 561, 3712 }, { 563, 3726 }, { 581, 3842 }, { 582, 3843 },
                                    { 597, 3949 }, { 605, 3997 }, { 624, 4124 }, { 627, 4144 } };
    unsigned k;
    for (k = 0; k < sizeof METER / sizeof METER[0]; k++)
        CHECK(abs(batt_mv(METER[k][0]) - METER[k][1]) <= 5, "%d counts gave %d mV, the meter %d", METER[k][0],
              (int)batt_mv(METER[k][0]), METER[k][1]);
    CHECK(batt_mv(0) == 0 && batt_mv(-3) == 0, "no reading is 0 mV");

    CHECK(batt_percent(4150) == 100 && batt_percent(4200) == 100 && batt_percent(4350) == 100, "full");
    CHECK(batt_percent(4149) == 99, "4149 mV gave %d %%", batt_percent(4149));
    CHECK(batt_percent(3450) == 0 && batt_percent(3000) == 0 && batt_percent(2500) == 0, "empty");
    /* the ADC's floor, 522 counts, is 0 %; the first count above it is still 0 and the line goes on from there */
    CHECK(batt_percent(batt_mv(522)) == 0 && batt_percent(batt_mv(523)) == 0, "the floor gave %d %%", batt_percent(batt_mv(522)));
    CHECK(batt_percent(batt_mv(526)) == 3, "526 counts gave %d %%", batt_percent(batt_mv(526)));
    CHECK(batt_percent(3700) == 35 && batt_percent(3800) == 50, "curve points");
    CHECK(batt_percent(3750) == 42, "halfway between 3700 and 3800 gave %d", batt_percent(3750));
    CHECK(batt_percent(batt_mv(552)) == 27, "552 counts gave %d %%", batt_percent(batt_mv(552)));
    /* a full cell on this unit: 631 counts on the charger, 629 unplugged, both 100 %, and 628 too (one count of noise) */
    CHECK(batt_percent(batt_mv(631)) == 100, "631 counts gave %d %%", batt_percent(batt_mv(631)));
    CHECK(batt_percent(batt_mv(629)) == 100, "629 counts gave %d %%", batt_percent(batt_mv(629)));
    CHECK(batt_percent(batt_mv(628)) == 100, "628 counts gave %d %%", batt_percent(batt_mv(628)));
    CHECK(batt_percent(batt_mv(627)) == 98, "627 counts gave %d %%", batt_percent(batt_mv(627)));
    CHECK(batt_percent(batt_mv(605)) == 79, "605 counts gave %d %% (the screen said 79)", batt_percent(batt_mv(605)));

    /* up with the volts, and always 0 .. 100 */
    for (mv = 2500; mv <= 4400; mv++) {
        int p = batt_percent(mv);
        CHECK(p >= last && p >= 0 && p <= 100, "%d mV gave %d after %d", mv, p, last);
        last = p;
    }

    if (fails) {
        printf("%d failed\n", fails);
        return 1;
    }
    printf("batt_volts: ok\n");
    return 0;
}
