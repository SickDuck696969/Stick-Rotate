#pragma once
#include <switch.h>
#include <cstdio>
#include <sys/stat.h>

// A game is switched on when its file exists
static void gamePath(char *out, size_t n, u64 game) {
    std::snprintf(out, n, "sdmc:/config/stickrot/%016lX.on", game);
}
static bool isOn(u64 game) {
    char p[96];
    struct stat st;
    gamePath(p, sizeof p, game);
    return stat(p, &st) == 0;
}
static void setOn(u64 game, bool on) {
    char p[96];
    gamePath(p, sizeof p, game);
    if (!on) { remove(p); return; }
    mkdir("sdmc:/config", 0777);
    mkdir("sdmc:/config/stickrot", 0777);
    if (FILE *f = fopen(p, "wb")) fclose(f);
}
static u64 runningGame(u64 *pid) {
    u64 tid = 0;
    if (R_FAILED(pmdmntGetApplicationProcessId(pid)) || R_FAILED(pminfoGetProgramId(&tid, *pid))) return 0;
    return tid;
}

struct JoyCon { HidsysUniquePadId id; bool left, solo; u32 body, buttons; bool hasColor; };

// Lists connected Joy-Cons. "solo" means used on its own (sideways), not as half of a pair
static int findJoyCons(JoyCon *out, int max) {
    int found = 0;
    for (int i = HidNpadIdType_No1; i <= HidNpadIdType_No8; i++) {
        const auto npad = static_cast<HidNpadIdType>(i);
        const u32 style = hidGetNpadStyleSet(npad);
        const bool solo = style & (HidNpadStyleTag_NpadJoyLeft | HidNpadStyleTag_NpadJoyRight);
        if (!solo && !(style & HidNpadStyleTag_NpadJoyDual)) continue;
        HidsysUniquePadId ids[2];
        s32 n = 0;
        if (R_FAILED(hidsysGetUniquePadsFromNpad(npad, ids, 2, &n))) continue;
        for (s32 j = 0; j < n && found < max; j++) {
            HidsysUniquePadType type;
            if (R_FAILED(hidsysGetUniquePadType(ids[j], &type))) continue;
            if (type != HidsysUniquePadType_LeftController && type != HidsysUniquePadType_RightController) continue;
            const bool left = type == HidsysUniquePadType_LeftController;

            // Colors stored in the controller itself
            HidNpadControllerColor one{}, l{}, r{};
            const bool ok = R_SUCCEEDED(solo ? hidGetNpadControllerColorSingle(npad, &one)
                                             : hidGetNpadControllerColorSplit(npad, &l, &r));
            const HidNpadControllerColor c = solo ? one : left ? l : r;
            out[found++] = {ids[j], left, solo, c.main, c.sub, ok};
        }
    }
    return found;
}