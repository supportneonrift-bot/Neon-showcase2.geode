#pragma once
#include <Geode/Geode.hpp>
#include <filesystem>
#include <vector>
#include <string>
using namespace geode::prelude;

// Estado global del mod. Codigo feo pero ordenado xd
struct NeonState {
    bool enabled = true;
    bool recording = false;
    bool playing = false;
    bool speedhack = false;
    float speed = 1.0f; // x0.01 .. x16
    bool hideUI = false;
    bool clickSounds = true;
    bool nong = false;
    bool neonTrail = true;
    std::filesystem::path selectedReplay;
};
inline NeonState& neon() { static NeonState s; return s; }

inline std::filesystem::path replayDir() {
    auto dir = Mod::get()->getSaveDir() / "replays";
    std::error_code ec; std::filesystem::create_directories(dir, ec);
    return dir;
}
inline std::vector<std::filesystem::path> listReplays() {
    std::vector<std::filesystem::path> out;
    std::error_code ec;
    for (auto& e : std::filesystem::directory_iterator(replayDir(), ec))
        if (e.path().extension() == ".gdr2") out.push_back(e.path());
    return out;
}
