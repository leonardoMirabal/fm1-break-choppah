/* SPDX-License-Identifier: MPL-2.0 */
/* The firmware's groove parser on a file's chunks (issue #11): groove_check GRUV.bin EVNT.bin -> "accept" or
 * "reject", as brk_mc_groove_ok says. tests/groove_fixtures.sh feeds it the golden fixtures the hub shares. */
#include <stdio.h>
#include <stdint.h>
#include "brk.h"

static uint32_t slurp(const char *p, uint8_t *b, uint32_t max)
{
    FILE *f = fopen(p, "rb");
    uint32_t n;
    if (!f)
        return 0u;
    n = (uint32_t)fread(b, 1u, max, f);
    fclose(f);
    return n;
}
int main(int argc, char **argv)
{
    static uint8_t g[65536], e[65536];
    uint32_t gl, el;
    if (argc < 3)
        return 2;
    gl = slurp(argv[1], g, sizeof g);
    el = slurp(argv[2], e, sizeof e);
    puts(brk_mc_groove_ok(gl ? g : 0, gl, el ? e : 0, el) ? "accept" : "reject");
    return 0;
}
