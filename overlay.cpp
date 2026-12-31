#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include <cmath>
#include "common.h"

class Gui : public tsl::Gui {
    u64 game = 0;
    bool on = false;
    JoyCon pads[8];
    int count = 0, ticks = 0;
    float turn = 0; // 0 = normal, 1 = rotated; eased for the animation

    // System colors are 8 bits per channel with red lowest; the overlay uses 4
    static tsl::Color color(u32 c) {
        return tsl::Color(c >> 4 & 15, c >> 12 & 15, c >> 20 & 15, 15);
    }

    // One Joy-Con: flat when used alone, upright when part of a pair
    void joycon(tsl::gfx::Renderer *r, int cx, int cy, const JoyCon &j) {
        const tsl::Color body = j.hasColor ? color(j.body) : j.left ? tsl::Color(1,10,14,15) : tsl::Color(15,4,4,15),
                         dark = j.hasColor ? color(j.buttons) : tsl::Color(2,2,3,15),
                         white(15,15,15,15), grey(9,9,10,15);
        const int w = j.solo ? 150 : 60, h = j.solo ? 60 : 150;
        r->drawRect(cx - w / 2 + 14, cy - h / 2, w - 28, h, body);
        r->drawRect(cx - w / 2, cy - h / 2 + 14, w, h - 28, body);
        for (int i = 0; i < 4; i++)
            r->drawCircle(cx + (i % 2 ? 1 : -1) * (w / 2 - 14), cy + (i < 2 ? -1 : 1) * (h / 2 - 14), 14, true, body);

        const int sx = cx + (j.solo ? (j.left ? -35 : 35) : 0), sy = cy + (j.solo ? 0 : -35);
        const int bx = cx - (sx - cx), by = cy - (sy - cy); // buttons sit opposite the stick
        for (int i = 0; i < 4; i++)
            r->drawCircle(bx + (i == 0 ? -12 : i == 1 ? 12 : 0), by + (i == 2 ? -12 : i == 3 ? 12 : 0), 5, true, dark);
        r->drawCircle(sx, sy, 23, true, grey);
        r->drawCircle(sx, sy, 20, true, dark);

        // Arrow showing where "up" on the stick points after the change
        const float a = (j.solo ? turn : 0) * (j.left ? -1.5708f : 1.5708f);
        for (int d = 0; d <= 34; d += 2)
            r->drawCircle(sx + int(std::sin(a) * d), sy - int(std::cos(a) * d), 2, true, white);
        r->drawCircle(sx + int(std::sin(a) * 36), sy - int(std::cos(a) * 36), 6, true, tsl::Color(15,13,2,15));
    }

    void paint(tsl::gfx::Renderer *r, int x, int y, int w) {
        const tsl::Color white(15,15,15,15), grey(9,9,10,15), green(3,13,6,15), off(5,5,6,15);
        turn += ((on ? 1.f : 0.f) - turn) * 0.15f;
        if (!game) { r->drawString("Open a game first", false, x + 20, y + 60, 24, white); return; }

        // Toggle switch
        const tsl::Color track = on ? green : off;
        r->drawString("Rotate sticks", false, x + 10, y + 45, 24, white);
        r->drawRect(x + w - 80, y + 22, 40, 30, track);
        r->drawCircle(x + w - 80, y + 37, 15, true, track);
        r->drawCircle(x + w - 40, y + 37, 15, true, track);
        r->drawCircle(x + w - 80 + int(turn * 40), y + 37, 12, true, white);
        r->drawString("Press A to toggle", false, x + 10, y + 75, 17, grey);

        if (!count) r->drawString("No Joy-Con detected", false, x + 20, y + 140, 20, grey);
        for (int i = 0; i < count && i < 4; i++) {
            const int cx = x + w * (1 + 2 * (i % 2)) / 4, cy = y + 185 + (i / 2) * 215;
            joycon(r, cx, cy, pads[i]);
            r->drawString(!pads[i].solo ? "Pair: unchanged" : !on ? "Sideways: normal" :
                          pads[i].left ? "Rotated left" : "Rotated right",
                          false, cx - 70, cy + 105, 18, pads[i].solo && on ? green : grey);
        }
    }

public:
    Gui() {
        u64 pid = 0;
        game = runningGame(&pid);
        on = game && isOn(game);
        turn = on;
        count = findJoyCons(pads, 8);
    }
    tsl::elm::Element *createUI() override {
        auto frame = new tsl::elm::OverlayFrame("Stick Rotate", "Saved per game");
        frame->setContent(new tsl::elm::CustomDrawer(
            [this](tsl::gfx::Renderer *r, s32 x, s32 y, s32 w, s32) { paint(r, x, y, w); }));
        return frame;
    }
    void update() override {
        if (++ticks % 15 == 0) count = findJoyCons(pads, 8); // follows grip changes
    }
    bool handleInput(u64 down, u64, const HidTouchState &, HidAnalogStickState, HidAnalogStickState) override {
        if (down & HidNpadButton_B) { tsl::goBack(); return true; }
        if (!game || !(down & HidNpadButton_A)) return false;
        setOn(game, !on);
        on = isOn(game);
        return true;
    }
};

class Overlay : public tsl::Overlay {
public:
    void initServices() override { fsdevMountSdmc(); hidsysInitialize(); pmdmntInitialize(); pminfoInitialize(); }
    void exitServices() override { pminfoExit(); pmdmntExit(); hidsysExit(); fsdevUnmountDevice("sdmc"); }
    std::unique_ptr<tsl::Gui> loadInitialGui() override { return std::make_unique<Gui>(); }
};

int main(int argc, char **argv) { return tsl::loop<Overlay>(argc, argv); }