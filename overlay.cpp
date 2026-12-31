#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include <string>
#include "common.h"

class Gui : public tsl::Gui {
public:
    tsl::elm::Element *createUI() override {
        auto frame = new tsl::elm::OverlayFrame("Stick Rotate", "Per game, per Joy-Con");
        auto list = new tsl::elm::List();
        u64 pid = 0, game = runningGame(&pid);
        HidsysUniquePadId ids[8];
        s32 n = 0;
        int found = 0;
        if (R_FAILED(hidsysGetUniquePadIds(ids, 8, &n))) n = 0;
        for (s32 i = 0; game && i < n; i++) {
            HidsysUniquePadType type;
            HidsysUniquePadSerialNumber serial{};
            if (R_FAILED(hidsysGetUniquePadType(ids[i], &type)) ||
                R_FAILED(hidsysGetUniquePadSerialNumber(ids[i], &serial))) continue;
            if (type != HidsysUniquePadType_LeftController && type != HidsysUniquePadType_RightController) continue;
            std::string sn(serial.serial_number, strnlen(serial.serial_number, 16));
            std::string name = type == HidsysUniquePadType_LeftController ? "Left Joy-Con " : "Right Joy-Con ";
            name += sn.size() > 4 ? sn.substr(sn.size() - 4) : sn;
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
