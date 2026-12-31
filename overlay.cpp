#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include <string>
#include "common.h"

class Gui : public tsl::Gui {
public:
    tsl::elm::Element *createUI() override {
        auto frame = new tsl::elm::OverlayFrame("Stick Rotate", "Per game, left and right");
        auto list = new tsl::elm::List();
        u64 pid = 0, game = runningGame(&pid);
        HidsysUniquePadId ids[8];
        s32 n = 0;
        int found = 0;
        if (R_FAILED(hidsysGetUniquePadIds(ids, 8, &n))) n = 0;
        bool connected[2] = {}; // left, right
        for (s32 i = 0; i < n; i++) {
            HidsysUniquePadType type;
            if (R_FAILED(hidsysGetUniquePadType(ids[i], &type))) continue;
            if (type == HidsysUniquePadType_LeftController) connected[0] = true;
            if (type == HidsysUniquePadType_RightController) connected[1] = true;
        }
        for (int side = 0; game && side < 2; side++) {
            if (!connected[side]) continue;
            std::string sn = side ? "R" : "L";
            std::string name = side ? "Right Joy-Con" : "Left Joy-Con";
            static const char *labels[] = {"Off", "Right 90", "Left 90"};
            auto item = new tsl::elm::ListItem(name, labels[readSetting(game, sn.c_str())]);
            item->setClickListener([item, game, sn](u64 keys) {
                if (!(keys & HidNpadButton_A)) return false;
                int v = (readSetting(game, sn.c_str()) + 1) % 3;
                writeSetting(game, sn.c_str(), v);
                item->setValue(labels[v]);
                return true;
            });
            list->addItem(item);
            found++;
        }
        if (!game) list->addItem(new tsl::elm::ListItem("Open a game first"));
        else if (!found) list->addItem(new tsl::elm::ListItem("No Joy-Con detected"));
        frame->setContent(list);
        return frame;
    }
};

class Overlay : public tsl::Overlay {
public:
    void initServices() override { fsdevMountSdmc(); hidsysInitialize(); pmdmntInitialize(); pminfoInitialize(); }
    void exitServices() override { pminfoExit(); pmdmntExit(); hidsysExit(); fsdevUnmountDevice("sdmc"); }
    std::unique_ptr<tsl::Gui> loadInitialGui() override { return std::make_unique<Gui>(); }
};

int main(int argc, char **argv) { return tsl::loop<Overlay>(argc, argv); }
