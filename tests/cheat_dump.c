/* SPDX-License-Identifier: GPL-3.0-only
 * What the cheat sheet lists, from the firmware's own tables (tools/cheatsheet.py, by app_host.py): each page and its four knobs, then the settings, as JSON */
#include <stdio.h>
unsigned int sim_room = 0x40000u;
int sim_erase(unsigned int o) { return 0; }
int sim_prog(unsigned int o, const unsigned char *p, unsigned int n) { return 0; }
int sim_read(unsigned int o, unsigned char *p, unsigned int n) { return 1; }
void sim_blit(unsigned int x, unsigned int y, unsigned int w, unsigned int h, const unsigned short *p) {}
static void pw_(int n, const char *t, const char *const *a, const char *const *s) { int i; printf("%s[\"%s\", [", n ? ", " : "", t); for (i = 0; i < 4; i++) printf("%s\"%s\"", i ? ", " : "", a[i]); printf("], ["); for (i = 0; i < 4; i++) printf("%s\"%s\"", i ? ", " : "", s[i]); printf("]]"); }
#define PW_(n, t, c) do { const char *const a_[4] = {(c)[0].name, (c)[1].name, (c)[2].name, (c)[3].name}, *const s_[4] = {(c)[0].says, (c)[1].says, (c)[2].says, (c)[3].says}; pw_(n, t, a_, s_); } while (0)
#define ROWS_(n, name) do { printf("], \"settings\": ["); for (i = 0; i < (int)(n); i++) printf("%s\"%s\"", i ? ", " : "", name); printf("]}\n"); } while (0)
int main(void)
{
    int i, n = 0;
    printf("{\"pages\": [");
    for (i = 0; i < ac_PAGES; i++) PW_(n++, ac_PAGE[i].title, ac_H_KNOB[i]);
    ROWS_(sizeof ac_ROW / sizeof *ac_ROW, ac_ROW[i].name);
    return 0;
}
