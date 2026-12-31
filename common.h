#pragma once
#include <switch.h>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

// One small file per game and side (L or R): 1 = clockwise, 2 = anticlockwise
static void settingPath(char *out, size_t n, u64 game, const char *serial) {
    std::snprintf(out, n, "sdmc:/config/stickrot/%016lX_%.16s", game, serial);
}
static int readSetting(u64 game, const char *serial) {
    char p[96];
    settingPath(p, sizeof p, game, serial);
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    int v = fgetc(f) - '0';
    fclose(f);
    return v == 1 || v == 2 ? v : 0;
}
static void writeSetting(u64 game, const char *serial, int v) {
    char p[96];
    settingPath(p, sizeof p, game, serial);
    if (!v) { remove(p); return; }
    mkdir("sdmc:/config", 0777);
    mkdir("sdmc:/config/stickrot", 0777);
    if (FILE *f = fopen(p, "wb")) { fputc('0' + v, f); fclose(f); }
}
static u64 runningGame(u64 *pid) {
    u64 tid = 0;
    if (R_FAILED(pmdmntGetApplicationProcessId(pid)) || R_FAILED(pminfoGetProgramId(&tid, *pid))) return 0;
    return tid;
}
