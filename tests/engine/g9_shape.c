/* SPDX-License-Identifier: MPL-2.0 */
/* G9's transformation on a grid of inputs, as the firmware has it (mc_ev_shape): one line each, "seed lane i e pos
 * flags density chaos -> code". tests/g9_parity.sh holds mathcore.js evShapeCode to every line. */
#include <stdio.h>
#include <stdint.h>
#include "brk.h"

int main(void)
{
    static const uint8_t SEED[] = {0u, 7u, 200u};
    static const uint8_t FL[] = {0x00u, 0x01u, 0x02u, 0x03u, 0x20u, 0x30u, 0x10u, 0x41u, 0x82u, 0xE0u};
    static const uint8_t DENS[] = {0u, 10u, 24u, 25u, 26u, 37u, 49u, 50u, 51u, 100u};
    static const uint8_t CHAOS[] = {0u, 1u, 30u, 60u, 99u, 100u};
    mc_lane_t L = {0};
    uint32_t a, l, i, e, pos, f, d, c;
    for (a = 0; a < sizeof SEED; a++)
        for (l = 0; l < 4u; l++)
            for (i = 0; i < 40u; i += 3u)
                for (e = 0; e < 70u; e += 13u)
                    for (pos = 0; pos < 3u; pos++)
                        for (f = 0; f < sizeof FL; f++)
                            for (d = 0; d < sizeof DENS; d++)
                                for (c = 0; c < sizeof CHAOS; c++) {
                                    L.seed = SEED[a];
                                    printf("%u %u %u %u %u %u %u %u %u\n", (unsigned)SEED[a], (unsigned)l, (unsigned)i,
                                           (unsigned)e, (unsigned)pos * 5u, (unsigned)FL[f], (unsigned)DENS[d],
                                           (unsigned)CHAOS[c],
                                           (unsigned)mc_ev_shape(&L, l, i, e, pos * 5u, FL[f], DENS[d], CHAOS[c]));
                                }
    return 0;
}
