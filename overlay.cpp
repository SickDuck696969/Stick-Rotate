#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include "common.h"

class Gui : public tsl::Gui {
public:
    tsl::elm::Element *createUI() override {
        auto frame = new tsl::elm::OverlayFrame("Stick Rotate", "Saved per game");
        auto list = new tsl::elm::List();
        u64 pid = 0, game = runningGame(&pid);
        if (game) {
            auto toggle = new tsl::elm::ToggleListItem("Rotate sticks", isOn(game));
            toggle->setStateChangedListener([game](bool on) { setOn(game, on); });
            list->addItem(toggle);
        } else list->addItem(new tsl::elm::ListItem("Open a game first"));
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