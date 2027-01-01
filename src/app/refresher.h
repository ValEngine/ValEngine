// After an update, what it changed in the files read from the game is read again while one plays, by one process, behind everything else.
// Each old file goes on being used until its new one is in its place, and stays if it cannot be read: it is tried again the next time the game opens.
#pragma once
#include "game/weapons/skins.h"
#include <filesystem>
#include <set>
#include <string>
#include <vector>

class Refresher {
public:
    explicit Refresher(const std::filesystem::path& data) : data_(data), reader_(data, L"refresh.log") {}
    // first: the files in use, skins included, in the order they matter. busy: something else is being read, and this waits.
    void step(const std::vector<std::string>& first, bool busy);
    void want(const std::vector<std::string>& first);  // what came into use later
    bool wasTried(const std::string& name) const { return tried_.contains(name); }
    void tried(const std::string& name) { tried_.insert(name); }  // someone else could not read it
    bool isReading() const { return !waiting_.empty(); }
    bool waitsFor(const std::string& name) const;
    std::string news() const;  // for the screen; empty: nothing going on
    int failures() const { return failed_; }
    const std::string& failure() const { return failure_; }
    std::set<std::string> fresh;  // read again and not taken into use yet
private:
    void follow(bool ended);
    void finish(const std::string& name);
    std::filesystem::path data_;
    GameReader reader_;
    std::vector<std::string> waiting_;
    std::set<std::string> tried_;
    std::string now_, failure_;
    size_t read_ = 0;  // lines of the log
    int failed_ = 0;
    bool listed_ = false;
};
