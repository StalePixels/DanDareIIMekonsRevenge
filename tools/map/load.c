/* Runs the original's own disk loader on this computer: a small Z80 and as much
 * of the +3's disk controller as the loader uses.
 *
 *     load DISK OUT.ram OUT.place [STEPS]
 *
 * ROM48 in the environment is the Spectrum's 16384 byte ROM: the loader reads it.
 *
 * OUT.ram is the 8 banks of 16384 bytes. OUT.place has the offset in the disk
 * image of each of those bytes, 4 bytes each, or -1. The reads go to stdout. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static void out(uint16_t p, uint8_t v);
#define PORT_OUT(p, v) out(p, v)
#include "z80.h"

static uint8_t disk[300000]; static long dsize;
static uint8_t bank[8][16384]; static int32_t place[8][16384];
static int page[4] = { -1, 5, 2, 0 };           /* at 0x4000, 0x8000, 0xC000 */
static uint8_t p7ffd, p1ffd; static unsigned long steps, rr;
static int locked; static uint8_t rom[16384];

static void save(void) { for (int s = 1; s < 4; s++) if (page[s] >= 0) memcpy(bank[page[s]], M + s * 16384, 16384); }
static void map(void) { for (int s = 1; s < 4; s++) if (page[s] >= 0) memcpy(M + s * 16384, bank[page[s]], 16384); }
static void banks(void)
{
    static const int8_t all[4][4] = { { 0, 1, 2, 3 }, { 4, 5, 6, 7 }, { 4, 5, 6, 3 }, { 4, 7, 6, 3 } };
    save();
    if (p1ffd & 1) for (int s = 1; s < 4; s++) page[s] = all[p1ffd >> 1 & 3][s];
    else { page[1] = 5; page[2] = 2; page[3] = p7ffd & 7; }
    map();
}

/* the controller */
static uint8_t cmd[16], res[16]; static int ncmd, nres, ires, need;
static long dat, dend; static int phase, track, idn, intr; static long trk;
static int cur;                                  /* offset of the byte just read */
static long track_at(int t) { long o = 256; for (int i = 0; i < t; i++) o += disk[0x34 + i] * 256; return o; }
static int find(int id) { uint8_t *h = disk + trk; for (int i = 0; i < h[21]; i++) if (h[24 + 8 * i + 2] == id) return i; return -1; }
static long sect(int i, int *n)
{
    uint8_t *h = disk + trk; long o = trk + 256;
    for (int j = 0; j < i; j++) o += h[24 + 8 * j + 6] | h[24 + 8 * j + 7] << 8;
    *n = h[24 + 8 * i + 6] | h[24 + 8 * i + 7] << 8; return o;
}
static uint8_t *si; static int eot;
static void result(int n) { nres = n; ires = 0; phase = 2; }
static void rw_end(void)
{
    res[0] = 0x40; res[1] = 0x80; res[2] = 0;    /* no TC on the +3: end of cylinder */
    if (si) { res[1] |= si[4]; res[2] |= si[5]; if (((cmd[0] & 15) == 12)) res[2] ^= 0x40; memcpy(res + 3, si, 4); }
    result(7);
}
static int begin(int id)
{
    int i = find(id), n; if (i < 0) { res[0] = 0x40; res[1] = 4; res[2] = 0; memcpy(res + 3, cmd + 2, 4); result(7); printf("no sector %d on track %d\n", id, track); return 0; }
    si = disk + trk + 24 + 8 * i; dat = sect(i, &n); dend = dat + n; phase = 1; return 1;
}
static void run_cmd(void)
{
    switch (cmd[0] & 31) {
    case 3: phase = 0; ncmd = 0; break;
    case 7: track = 0; trk = track_at(0); intr = 1; phase = 0; break;
    case 15: track = cmd[2]; trk = track_at(track); intr = 1; phase = 0; break;
    case 8: if (intr) { res[0] = 0x20; res[1] = track; result(2); intr = 0; } else { res[0] = 0x80; result(1); } break;
    case 4: res[0] = 0x20 | (track ? 0 : 0x10); result(1); break;
    case 10: { uint8_t *h = disk + trk; res[0] = res[1] = res[2] = 0; memcpy(res + 3, h + 24 + 8 * (idn++ % h[21]), 4); result(7); break; }
    case 6: case 12: case 2:
        eot = cmd[6];
        if (begin(cmd[4])) printf("%9lu read t%d s%d-%d to %02x%02x cmd %02x N%d bank %d pc %04x\n", steps, track, cmd[4], eot, Z.r[H], Z.r[L], cmd[0], cmd[5], page[3], Z.pc);
        break;
    default: printf("command %02x?\n", cmd[0]); exit(1);
    }
    ncmd = 0;
}
static u8 port_in(u16 p)
{
    cur = -1;
    if ((p & 0xF002) == 0x2000) return phase == 0 ? 0x80 | (ncmd ? 0x10 : 0) : phase == 1 ? 0xF0 : 0xD0;
    if ((p & 0xF002) == 0x3000) {
        if (phase == 1) {
            uint8_t v = disk[dat]; cur = dat++;
            if (dat == dend) { if (cmd[4] < eot) { cmd[4]++; begin(cmd[4]); } else rw_end(); }
            return v;
        }
        if (phase == 2) { uint8_t v = res[ires++]; if (ires == nres) phase = 0; return v; }
        return 0xFF;
    }
    return 0xFF;
}
static void out(uint16_t p, uint8_t v)
{
    if ((p & 0xF002) == 0x3000) {
        static const uint8_t len[32] = { 1, 1, 9, 3, 2, 9, 9, 2, 1, 9, 2, 1, 9, 6, 1, 3 };
        if (phase) return;
        cmd[ncmd++] = v;
        if (ncmd == len[cmd[0] & 31]) run_cmd();
        return;
    }
    if (!(p & 0x8002) && (p & 0x4000)) { if (!locked) { printf("%9lu 7ffd=%02x pc %04x\n", steps, v, Z.pc); p7ffd = v; locked = v & 32; banks(); } return; }
    if ((p & 0xF002) == 0x1000) { if (!locked) { printf("%9lu 1ffd=%02x pc %04x\n", steps, v, Z.pc); p1ffd = v; banks(); } return; }
}
static uint8_t r7;
static u8 read_r(void) { return (rr & 127) | r7; }
static void write_r(u8 v) { rr = v; r7 = v & 128; }

int main(int n, char **v)
{
    FILE *f = fopen(v[1], "rb"); dsize = fread(disk, 1, sizeof disk, f); fclose(f);
    unsigned long most = n > 4 ? strtoul(v[4], 0, 0) : 400000000UL, quiet = 0;
    if (!getenv("ROM48") || !(f = fopen(getenv("ROM48"), "rb"))) { puts("ROM48?"); return 1; }
    fread(rom, 1, 16384, f); fclose(f); memcpy(M, rom, 16384);
    memset(place, 255, sizeof place);
    trk = track_at(0); p7ffd = 0x13; page[3] = 3; p1ffd = 4;
    memcpy(bank[3] + 0x3E00, disk + 0x200, 512); map();
    Z.pc = 0xFE10; Z.sp = 0xFE00; Z.iy = 0x5C3A;
    int reads = 0;
    for (; steps < most; steps++) {
        u8 op = M[Z.pc]; u16 hl = pair(2), pc = Z.pc;
        int ini = op == 0xED && (M[(u16)(pc + 1)] == 0xA2 || M[(u16)(pc + 1)] == 0xB2);
        int ldi = op == 0xED && (M[(u16)(pc + 1)] & 0xE7) == 0xA0;
        u16 de = pair(1);
        if (ldi) {                               /* one, or the whole block */
            int d = M[(u16)(pc + 1)] & 8 ? -1 : 1, k = M[(u16)(pc + 1)] & 16 ? (pair(0) ? pair(0) : 65536) : 1;
            for (u16 h = hl, e = de; k--; h += d, e += d)
                if (e >= 0x4000) place[page[e >> 14]][e & 16383] = h >= 0x4000 ? place[page[h >> 14]][h & 16383] : -1;
        }
        rr += 1 + (op == 0xCB || op == 0xED || op == 0xDD || op == 0xFD);
        cur = -1;
        step1();
        if (op == 0xED) memcpy(M, rom, 16384);
        if (ini && cur >= 0 && hl >= 0x4000) { place[page[hl >> 14]][hl & 16383] = cur; reads++; quiet = 0; }
        if (reads > 100000 && ++quiet > 3000000) break;
        if (Z.halted) { printf("halt at %04x\n", pc); break; }
    }
    save();
    printf("%lu steps, pc %04x sp %04x, %d bytes read\n", steps, Z.pc, Z.sp, reads);
    f = fopen(v[2], "wb"); fwrite(bank, 1, sizeof bank, f); fclose(f);
    f = fopen(v[3], "wb"); fwrite(place, 1, sizeof place, f); fclose(f);
    return 0;
}
