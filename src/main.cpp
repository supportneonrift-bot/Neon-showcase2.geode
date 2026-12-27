
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include "ReplayManager.hpp"
using namespace geode::prelude;

class $modify(NeonScheduler, cocos2d::CCScheduler) {
    void update(float dt) {
        if (neon().enabled && neon().speedhack)
            dt *= std::clamp(neon().speed, 0.01f, 16.0f);
        CCScheduler::update(dt);
    }
};

class NeonShowcaseLayer : public geode::Popup {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;
    bool init() {
        if (!Popup::init(440.f, 300.f)) return false;
        this->setTitle("NEON SHOWCASE");
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);
        auto size = m_mainLayer->getContentSize();
        float cx = size.width / 2, cy = size.height / 2;
        auto addLabel = [&](const char* txt, float x, float y, float scale = 0.45f) {
            auto l = CCLabelBMFont::create(txt, "bigFont.fnt");
            l->setScale(scale); l->setPosition({x, y});
            m_mainLayer->addChild(l); return l;
        };
        auto addBtn = [&](const char* txt, float x, float y, SEL_MenuHandler cb) {
            auto spr = ButtonSprite::create(txt, "bigFont.fnt", "GJ_button_01.png", 0.7f);
            spr->setScale(0.6f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, cb);
            btn->setPosition({x, y}); menu->addChild(btn); return btn;
        };
        addLabel("SPEED HACK", cx - 110, cy + 95, 0.5f);
        m_speedLabel = addLabel("1.00x", cx + 115, cy + 95, 0.5f);
        auto slider = Slider::create(this, menu_selector(NeonShowcaseLayer::onSpeed), 0.7f);
        slider->setPosition({cx - 40, cy + 70}); slider->setValue(0.35f);
        m_mainLayer->addChild(slider);
        addLabel("0.01x  0.5x  1x  2x  4x  8x  16x", cx - 40, cy + 52, 0.3f);
        addBtn("ON/OFF", cx + 115, cy + 70, menu_selector(NeonShowcaseLayer::onSpeedToggle));
        addBtn("RECORD", cx - 130, cy + 15, menu_selector(NeonShowcaseLayer::onRecord));
        addBtn("PLAY SHOWCASE", cx, cy + 15, menu_selector(NeonShowcaseLayer::onPlay));
        addBtn("DISABLE", cx + 130, cy + 15, menu_selector(NeonShowcaseLayer::onDisable));
        addBtn("IMPORT .gdr2", cx - 80, cy - 30, menu_selector(NeonShowcaseLayer::onImport));
        addBtn("EXPORT .gdr2", cx + 80, cy - 30, menu_selector(NeonShowcaseLayer::onExport));
        addLabel("REPLAY SELECTOR", cx, cy - 65, 0.45f);
        auto replays = listReplays();
        if (replays.empty()) addLabel("Sin replays todavia", cx, cy - 90, 0.35f);
        else {
            neon().selectedReplay = replays[0];
            addLabel(replays[0].filename().string().c_str(), cx, cy - 90, 0.35f);
        }
        addLabel("Hide UI | Click Sounds | NONG | Neon Trail", cx, cy - 120, 0.3f);
        return true;
    }
    void onSpeed(CCObject* sender) {
        auto slider = static_cast<Slider*>(sender);
        float v = slider->getValue();
        neon().speed = std::exp(std::log(0.01f) + v * (std::log(16.0f) - std::log(0.01f)));
        if (m_speedLabel) m_speedLabel->setString(fmt::format("{:.2f}x", neon().speed).c_str());
    }
    void onSpeedToggle(CCObject*) { neon().speedhack = !neon().speedhack; Notification::create(neon().speedhack ? "Speed Hack ON" : "Speed Hack OFF")->show(); }
    void onRecord(CCObject*) { neon().recording = !neon().recording; neon().playing = false; Notification::create(neon().recording ? "RECORDING..." : "Record detenido")->show(); }
    void onPlay(CCObject*) {
        if (neon().selectedReplay.empty()) { FLAlertLayer::create("Neon Showcase", "Primero selecciona un .gdr2", "OK")->show(); return; }
        neon().playing = true; neon().recording = false;
        Notification::create("PLAY SHOWCASE")->show();
    }
    void onDisable(CCObject*) { neon().enabled = false; neon().playing = neon().recording = neon().speedhack = false; Notification::create("Neon Showcase DISABLED")->show(); }
    void onImport(CCObject*) { FLAlertLayer::create("Import .gdr2", "Copia tu .gdr2 a la carpeta replays del mod", "OK")->show(); }
    void onExport(CCObject*) {
        if (neon().selectedReplay.empty()) { FLAlertLayer::create("Neon Showcase", "No hay replay seleccionado", "OK")->show(); return; }
        Notification::create(fmt::format("Export: {}", neon().selectedReplay.filename().string()))->show();
    }
public:
    static NeonShowcaseLayer* create() {
        auto ret = new NeonShowcaseLayer();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }
};

class $modify(NeonPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create(); menu->setPosition({0, 0}); this->addChild(menu, 100);
        auto spr = CCSprite::create("neon-icon.png"_spr);
        if (spr) spr->setScale(40.f / spr->getContentSize().width);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(NeonPauseLayer::onNeon));
        btn->setID("neon-showcase-button"_spr);
        btn->setPosition({win.width - 35.f, win.height - 35.f});
        menu->addChild(btn);
        auto label = CCLabelBMFont::create("NEON", "bigFont.fnt");
        label->setScale(0.35f); label->setColor({255, 0, 255});
        label->setPosition({win.width - 35.f, win.height - 62.f});
        this->addChild(label, 100);
    }
    void onNeon(CCObject*) { if (auto l = NeonShowcaseLayer::create()) l->show(); }
};


// ---------- RECORD: guardar cada input del jugador ----------
class $modify(NeonGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (neon().enabled && neon().recording && !neon().playing)
            neon().inputs.push_back({neon().frame, (uint8_t)button, down, isPlayer1});
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

// ---------- Frame counter + PLAYBACK + guardar al morir/completar ----------
class $modify(NeonPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        neon().levelName = level ? std::string(level->m_levelName) : "level";
        return true;
    }
    void resetLevel() {
        PlayLayer::resetLevel();
        neon().frame = 0; neon().playIndex = 0;
        if (neon().recording) neon().inputs.clear();
        if (neon().playing && !neon().selectedReplay.empty())
            loadReplay(neon().selectedReplay);
    }
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!neon().enabled || m_isPaused) return;
        if (neon().playing) {
            while (neon().playIndex < neon().playInputs.size() &&
                   neon().playInputs[neon().playIndex].frame <= neon().frame) {
                auto& i = neon().playInputs[neon().playIndex++];
                GJBaseGameLayer::handleButton(i.down, i.button, i.player1);
            }
        }
        neon().frame++;
    }
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (neon().recording && saveReplay())
            Notification::create(fmt::format("Replay guardado: {} inputs", neon().inputs.size()))->show();
        PlayLayer::destroyPlayer(player, object);
    }
    void levelComplete() {
        if (neon().recording && saveReplay())
            Notification::create("Replay guardado .gdr2")->show();
        PlayLayer::levelComplete();
    }
};
