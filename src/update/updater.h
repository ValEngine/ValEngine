// New versions, from the releases of the repository. Opening the game only asks whether there is one; nothing is downloaded or installed until the player
// presses the button. Then the package is downloaded to play/update, checked and opened there, and only when all of it is right it becomes
// play/next, which the launcher (src/launcher) puts in its place.
#pragma once
#include "update/download.h"
#include "update/package.h"
#include <memory>

namespace update {

class Updater {
public:
    enum Stage { Nothing, Offered, Downloading, Preparing, Cancelling, Ready, Failed };  // Failed: it may be tried again
    struct View {
        Stage stage = Nothing;
        std::string version, error;
        uint64_t done = 0, total = 0;  // bytes
    };

    // play: the folder of the game; version: the one in it
    Updater(std::filesystem::path play, const std::string& version, Source source = {});
    ~Updater();
    void check();   // asks, in the background; says nothing when it cannot
    void start();   // the press of the button
    void cancel();
    View view() const;
private:
    struct State;
    std::shared_ptr<State> state_;  // of the threads too: closing the game does not wait for the network
};

}
