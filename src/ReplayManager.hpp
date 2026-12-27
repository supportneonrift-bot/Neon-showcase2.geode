#pragma once
#include <Geode/Geode.hpp>
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstdint>
using namespace geode::prelude;

struct NeonInput { uint32_t frame; uint8_t button; bool down; bool player1; };
struct NeonState {
    bool enabled = true; bool recording = false; bool playing = false;
    bool speedhack = false; float speed = 1.0f;
    bool hideUI = false; bool clickSounds = true; bool nong = false; bool neonTrail = true;
    std::filesystem::path selectedReplay;
    uint32_t frame = 0; size_t playIndex = 0;
    std::vector<NeonInput> inputs;      // grabando
    std::vector<NeonInput> playInputs;  // reproduciendo
    std::string levelName = "level";
};
inline NeonState& neon() { static NeonState s; return s; }
inline std::filesystem::path replayDir() {
    auto dir = std::filesystem::path(Mod::get()->getSaveDir().string()) / "replays";
    std::error_code ec; std::filesystem::create_directories(dir, ec); return dir;
}
inline std::vector<std::filesystem::path> listReplays() {
    std::vector<std::filesystem::path> out; std::error_code ec;
    for (auto& e : std::filesystem::directory_iterator(replayDir(), ec))
        if (e.path().extension() == ".gdr2") out.push_back(e.path());
    return out;
}
// Formato .gdr2 de Neon: cabecera "NGDR2" + version + cantidad + inputs (frame, boton, down, player1)
inline bool saveReplay() {
    if (neon().inputs.empty()) return false;
    auto name = fmt::format("{}_{}.gdr2", neon().levelName, neon().inputs.size());
    auto path = replayDir() / name;
    std::ofstream f(path, std::ios::binary); if (!f) return false;
    f.write("NGDR2", 5);
    uint32_t ver = 1, count = (uint32_t)neon().inputs.size();
    f.write((char*)&ver, 4); f.write((char*)&count, 4);
    for (auto& i : neon().inputs) {
        f.write((char*)&i.frame, 4); f.write((char*)&i.button, 1);
        uint8_t d = i.down, p = i.player1; f.write((char*)&d, 1); f.write((char*)&p, 1);
    }
    neon().selectedReplay = path;
    log::info("Neon Showcase: guardado {} con {} inputs", path.string(), count);
    return true;
}
inline bool loadReplay(const std::filesystem::path& path) {
    std::ifstream f(path, std::ios::binary); if (!f) return false;
    char magic[5]; f.read(magic, 5);
    if (std::string(magic, 5) != "NGDR2") return false;
    uint32_t ver = 0, count = 0; f.read((char*)&ver, 4); f.read((char*)&count, 4);
    neon().playInputs.clear();
    for (uint32_t n = 0; n < count; n++) {
        NeonInput i; uint8_t d = 0, p = 1;
        f.read((char*)&i.frame, 4); f.read((char*)&i.button, 1);
        f.read((char*)&d, 1); f.read((char*)&p, 1);
        i.down = d; i.player1 = p; neon().playInputs.push_back(i);
    }
    return !neon().playInputs.empty();
}
