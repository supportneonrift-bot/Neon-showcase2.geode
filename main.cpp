
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include "ReplayManager.hpp"
using namespace geode::prelude;

// ---------- Speedhack x0.01 .. x16 ----------
class $modify(NeonScheduler, cocos2d::CCScheduler) {
    void update(float dt) {
        if (neon().enabled && neon().speedhack)
            dt *= std::clamp(neon().speed, 0.01f, 16.0f);
        CCScheduler::update(dt);
    }
};

// ---------- Menu Neon Showcase (igualito al diseno) ----------
class NeonShowcaseLayer : public geode::Popup<> {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;
    bool setup() override {
        this->setTitle("NEON SHOWCASE");
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create(); menu->setPosition({0,0}); m_mainLayer->addChild(menu);
        auto addLabel = [&](const char* txt, float x, float y, float scale=0.45f){
            auto l = CCLabelBMFont::create(txt, "bigFont.fnt");
            l->setScale(scale); l->setPosition({x,y}); m_mainLayer->addChild(l); return l;
        };
        auto addBtn = [&](const char* txt, float x, float y, SEL_MenuHandler cb){
            auto spr = ButtonSprite::create(txt, "bigFont.fnt", "GJ_button_01.png", 0.7f);
            spr->setScale(0.65f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, cb);
            btn->setPosition({x,y}); menu->addChild(btn); return btn;
        };
        float cx = win.width/2, cy = win.height/2;
        // Speed hack
        addLabel("SPEED HACK", cx-110, cy+95, 0.5f);
        m_speedLabel = addLabel("1.00x", cx+115, cy+95, 0.5f);
        auto slider = Slider::create(this, menu_selector(NeonShowcaseLayer::onSpeed), 0.7f);
        slider->setPosition({cx-40, cy+70}); slider->setValue(0.35f); m_mainLayer->addChild(slider);
        addLabel("0.01x   0.5x   1x   2x   4x   8x   16x", cx-40, cy+52, 0.3f);
        addBtn("ON/OFF", cx+115, cy+70, menu_selector(NeonShowcaseLayer::onSpeedToggle));
        // Record / Play / Disable
        addBtn("RECORD", cx-115, cy+15, menu_selector(NeonShowcaseLayer::onRecord));
        addBtn("PLAY SHOWCASE", cx, cy+15, menu_selector(NeonShowcaseLayer::onPlay));
        addBtn("DISABLE", cx+115, cy+15, menu_selector(NeonShowcaseLayer::onDisable));
        // Import / Export
        addBtn("IMPORT .gdr2", cx-75, cy-30, menu_selector(NeonShowcaseLayer::onImport));
        addBtn("EXPORT .gdr2", cx+75, cy-30, menu_selector(NeonShowcaseLayer::onExport));
        // Replay selector (primeros replays de la carpeta)
        addLabel("REPLAY SELECTOR", cx, cy-65, 0.45f);
        auto replays = listReplays();
        if (replays.empty()) addLabel("Sin replays. Importa un .gdr2", cx, cy-90, 0.35f);
        else {
            neon().selectedReplay = replays[0];
            addLabel(replays[0].filename().string().c_str(), cx, cy-90, 0.35f);
        }
        addLabel("Hide UI | Click Sounds | NONG | Neon Trail", cx, cy-120, 0.3f);
        return true;
    }
    void onSpeed(CCObject* sender) {
        auto slider = static_cast<Slider*>(sender);
        // escala logaritmica: 0 -> 0.01x, 1 -> 16x (por favor no crashees)
        float v = slider->getValue();
        neon().speed = std::exp(std::log(0.01f) + v * (std::log(16.0f) - std::log(0.01f)));
        if (m_speedLabel) m_speedLabel->setString(fmt::format("{:.2f}x", neon().speed).c_str());
    }
    void onSpeedToggle(CCObject*) { neon().speedhack = !neon().speedhack; Notification::create(neon().speedhack ? "Speed Hack ON" : "Speed Hack OFF")->show(); }
    void onRecord(CCObject*) { neon().recording = !neon().recording; neon().playing = false; Notification::create(neon().recording ? "RECORDING..." : "Record detenido")->show(); }
    void onPlay(CCObject*) {
        if (neon().selectedReplay.empty()) { FLAlertLayer::create("Neon Showcase", "Primero importa/selecciona un .gdr2", "OK")->show(); return; }
        neon().playing = true; neon().recording = false;
        Notification::create("PLAY SHOWCASE")->show();
        // TODO: aqui se conecta el parser .gdr2 (inputs por frame -> PlayerObject)
    }
    void onDisable(CCObject*) { neon().enabled = false; neon().playing = neon().recording = neon().speedhack = false; Notification::create("Neon Showcase DISABLED")->show(); }
    void onImport(CCObject*) {
        file::pick(file::PickMode::OpenFile, {std::nullopt, {{"GDR2 Replay", {"*.gdr2"}}}}).listen([](auto* result){
            if (!result || result->isErr()) return;
            auto path = result->unwrap();
            std::error_code ec;
            std::filesystem::copy_file(path, replayDir() / path.filename(), std::filesystem::copy_options::overwrite_existing, ec);
            Notification::create(ec ? "Error importando" : "Replay importado")->show();
        });
    }
    void onExport(CCObject*) {
        if (neon().selectedReplay.empty()) { FLAlertLayer::create("Neon Showcase", "No hay replay seleccionado", "OK")->show(); return; }
        Notification::create(fmt::format("Export: {}", neon().selectedReplay.filename().string()))->show();
    }
public:
    static NeonShowcaseLayer* create() {
        auto ret = new NeonShowcaseLayer();
        if (ret->initAnchored(440.f, 300.f)) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }
};

// ---------- Icono dentro de la pantalla de pausa ----------
class $modify(NeonPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create(); menu->setPosition({0,0}); this->addChild(menu, 100);
        // Icono neon: usa sprite del juego para no depender de un PNG externo
        auto spr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
        if (!spr) spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        spr->setScale(0.55f); spr->setColor({0, 255, 255});
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(NeonPauseLayer::onNeon));
        btn->setID("neon-showcase-button"_spr);
        btn->setPosition({win.width - 35.f, win.height - 35.f}); // esquina superior derecha de la pausa
        menu->addChild(btn);
        auto label = CCLabelBMFont::create("NEON", "bigFont.fnt");
        label->setScale(0.35f); label->setColor({255, 0, 255});
        label->setPosition({win.width - 35.f, win.height - 62.f}); this->addChild(label, 100);
    }
    void onNeon(CCObject*) { if (auto l = NeonShowcaseLayer::create()) l->show(); }
};
