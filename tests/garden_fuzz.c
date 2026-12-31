/* SPDX-License-Identifier: GPL-3.0-only
 * Gardens nobody saved: the right mark and a right CRC over nonsense, then played, bred and drawn. gcc -fsanitize=address,undefined */
#include <stdio.h>

#define EXPORT(n)
#define AC_POOL
#define AC_HOT
#define AC_LOCK()
#define AC_FREE()
#define AC_BLOCK 2048
#define AC_SEND(st, a, b) sent_midi(st, a, b)
#include "../src/achuma.c"
static u32 q = 9; static u32 R(void) { q ^= q << 13; q ^= q >> 17; q ^= q << 5; return q; }
int main(void)
{
    int took = 0; for (int t = 0; t < 4000; t++) {
        boot(44100.f, R()); page_to((int)(R() % PAGES));
        if (t % 4 == 0) for (int i = 0; i < SAVE_N; i++) sv_im[i] = (u8)R();                       /* all noise */
        else { S.num[R() % KEEP] = 5; S.count = 1; S.slot[1] = WILD0 + 1; S.on[1] = 1; if (R() & 1) for (int i = 0; i < SCENES; i++) S.scl[i] = (u8)(R() % (SC_MOST + 1)); for (int i = 0; i < SCENES * SC_MOST; i++) S.sc[i] = (u8)R(); garden_out(); for (int k = (int)(R() % 60); k--; ) sv_im[12 + (t % 4 == 1 ? R() % 120 : R() % (SAVE_N - 12))] = (u8)R(); }      /* a real one, bitten */
        w32_(sv_im, 0x31484341u); w32_(sv_im + 4, crc_(sv_im, SAVE_N)); took += save_open(1); if (R() & 1) page_to(PG_SCENE);
        go(1); for (int f = 0; f < 6; f++) { float *o = mix(1024); for (int i = 0; i < 2048; i++) if (!(o[i] > -1.01f && o[i] < 1.01f)) { printf("sound %f at %d\n", (double)o[i], t); return 1; } enc((int)(R() % 7), (int)(R() % 9) - 4); btn((int)(R() % 14), 1); draw(.5f); btn((int)(R() % 14), 0); key_((int)(R() % 27), 1); draw(.5f); lights(); }
        go(0);
    }
    printf("4,000 gardens of nonsense: %d taken, none did harm\n", took); return 0;
}
