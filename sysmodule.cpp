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

// Sets the stick rotation only if it differs. Nothing is remembered, so a failed
// attempt (for example while a Joy-Con is reconnecting) is simply retried.
static void setRotation(HidsysUniquePadId id, bool left, u32 want) {
    if (left) {
        HidcfgButtonConfigLeft c{};
        if (R_FAILED(hidsysGetHidButtonConfigLeft(id, &c)) || !c.hardware_button_left_sl) return;
        if (c.hardware_stick_l.rotation == want) return;
        c.hardware_stick_l.rotation = want;
        hidsysSetHidButtonConfigLeft(id, &c);
    } else {
        HidcfgButtonConfigRight c{};
        if (R_FAILED(hidsysGetHidButtonConfigRight(id, &c)) || !c.hardware_button_right_sl) return;
        if (c.hardware_stick_r.rotation == want) return;
        c.hardware_stick_r.rotation = want;
        hidsysSetHidButtonConfigRight(id, &c);
    }
}

int main(int, char **) {
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    while (true) {
        u64 pid = 0, game = runningGame(&pid);
        const bool active = game && isOn(game) && inFocus(game);
        if (active) hidsysSetAllCustomButtonConfigEnabled(pid, true);

        JoyCon solo[8];
        const int n = active ? findJoyCons(solo, 8) : 0;

        // Check every Joy-Con the system knows, including ones attached to the console
        HidsysUniquePadId ids[16];
        s32 total = 0;
        if (R_FAILED(hidsysGetUniquePadIds(ids, 16, &total))) total = 0;
        for (s32 i = 0; i < total; i++) {
            HidsysUniquePadType type;
            if (R_FAILED(hidsysGetUniquePadType(ids[i], &type))) continue;
            if (type != HidsysUniquePadType_LeftController && type != HidsysUniquePadType_RightController) continue;
            const bool left = type == HidsysUniquePadType_LeftController;
            u32 want = HidcfgAnalogStickRotation_None;
            for (int j = 0; j < n; j++)
                if (solo[j].solo && solo[j].id.id == ids[i].id)
                    want = left ? HidcfgAnalogStickRotation_Anticlockwise90 : HidcfgAnalogStickRotation_Clockwise90;
            setRotation(ids[i], left, want);
        }
        svcSleepThread(250'000'000ULL);
    }
}