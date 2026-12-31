#include "common.h"

extern "C" {
u32 __nx_applet_type = AppletType_None;
u32 __nx_fs_num_sessions = 1;
void __libnx_initheap(void) {
    static char heap[0x40000];
    extern char *fake_heap_start, *fake_heap_end;
    fake_heap_start = heap;
    fake_heap_end = heap + sizeof heap;
}
void __appInit(void) {
    if (R_FAILED(smInitialize())) diagAbortWithResult(1);
    if (R_SUCCEEDED(setsysInitialize())) {
        SetSysFirmwareVersion fw;
        if (R_SUCCEEDED(setsysGetFirmwareVersion(&fw)))
            hosversionSet(MAKEHOSVERSION(fw.major, fw.minor, fw.micro) | BIT(31));
        setsysExit();
    }
    if (R_FAILED(fsInitialize()) || R_FAILED(fsdevMountSdmc()) || R_FAILED(hidInitialize()) || R_FAILED(hidsysInitialize()) ||
        R_FAILED(pmdmntInitialize()) || R_FAILED(pminfoInitialize()) || R_FAILED(pdmqryInitialize()))
        diagAbortWithResult(2);
}
void __appExit(void) {}
}

// True while the game is on screen, false on the HOME Menu
static bool inFocus(u64 game) {
    s32 total = 0, start = 0, end = 0, count = 0;
    static PdmPlayEvent ev[32];
    if (R_FAILED(pdmqryGetAvailablePlayEventRange(&total, &start, &end))) return false;
    s32 from = end - 31 > start ? end - 31 : start;
    if (R_FAILED(pdmqryQueryPlayEvent(from, ev, 32, &count))) return false;
    for (s32 i = count - 1; i >= 0; i--) {
        if (ev[i].play_event_type != PdmPlayEventType_Applet) continue;
        const auto &a = ev[i].event_data.applet;
        if (((u64)a.program_id[0] << 32 | a.program_id[1]) != game) continue;
        return a.event_type == PdmAppletEventType_Launch || a.event_type == PdmAppletEventType_InFocus;
    }
    return false;
}

struct Changed { HidsysUniquePadId id; bool left; int dir; HidcfgButtonConfigLeft l; HidcfgButtonConfigRight r; bool active; };
static Changed changed[8];

static void restore(Changed &c) {
    if (c.left) hidsysSetHidButtonConfigLeft(c.id, &c.l);
    else hidsysSetHidButtonConfigRight(c.id, &c.r);
    c.active = false;
}

// Remembers the current mapping, then changes only the stick rotation
static void apply(HidsysUniquePadId id, bool left, int dir) {
    Changed *slot = nullptr;
    for (auto &c : changed) {
        if (c.active && c.id.id == id.id) { if (c.dir == dir) return; restore(c); }
        if (!c.active && !slot) slot = &c;
    }
    if (!slot || !dir) return;
    Changed c{id, left, dir, {}, {}, true};
    if (left) {
        if (R_FAILED(hidsysGetHidButtonConfigLeft(id, &c.l)) || !c.l.hardware_button_left_sl) return;
        auto cfg = c.l;
        cfg.hardware_stick_l.rotation = dir;
        if (R_FAILED(hidsysSetHidButtonConfigLeft(id, &cfg))) return;
    } else {
        if (R_FAILED(hidsysGetHidButtonConfigRight(id, &c.r)) || !c.r.hardware_button_right_sl) return;
        auto cfg = c.r;
        cfg.hardware_stick_r.rotation = dir;
        if (R_FAILED(hidsysSetHidButtonConfigRight(id, &cfg))) return;
    }
    *slot = c;
}

int main(int, char **) {
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    while (true) {
        u64 pid = 0, game = runningGame(&pid);
        const bool active = game && isOn(game) && inFocus(game);
        if (active) hidsysSetAllCustomButtonConfigEnabled(pid, true);

        JoyCon pads[8];
        const int n = active ? findJoyCons(pads, 8) : 0;

        // Undo first: off, HOME Menu, game closed, disconnected or now used as a pair
        for (auto &c : changed) {
            if (!c.active) continue;
            bool keep = false;
            for (int i = 0; i < n; i++)
                if (pads[i].solo && pads[i].id.id == c.id.id) keep = true;
            if (!keep) restore(c);
        }
        // Fixed directions: left turns clockwise (right), right turns anticlockwise (left)
        for (int i = 0; i < n; i++)
            if (pads[i].solo)
                apply(pads[i].id, pads[i].left, pads[i].left ? HidcfgAnalogStickRotation_Clockwise90
                                                             : HidcfgAnalogStickRotation_Anticlockwise90);
        svcSleepThread(250'000'000ULL);
    }
}
