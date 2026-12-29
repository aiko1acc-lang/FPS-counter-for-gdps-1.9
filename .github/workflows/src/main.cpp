// Contador de FPS para GD 1.920 (Windows) con el port de Geode 4.9.0.
// Solo engancha cocos2d (CCScheduler), sin depender de las firmas de
// PlayLayer o MenuLayer en 1.9.
#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <chrono>

using namespace geode::prelude;

namespace {
    CCLabelBMFont* g_label = nullptr;

    // El "notification node" se dibuja encima de todas las escenas.
    bool ensureLabel(CCDirector* director) {
        if (!g_label) {
            g_label = CCLabelBMFont::create("FPS: --", "bigFont.fnt");
            if (!g_label) return false;
            g_label->retain(); // el puntero sigue siendo valido
        }
        CCNode* host = director->getNotificationNode();
        if (!host) {
            host = CCNode::create();
            director->setNotificationNode(host);
        }
        if (g_label->getParent() != host) { // si alguien cambio el nodo
            if (g_label->getParent()) g_label->removeFromParentAndCleanup(false);
            host->addChild(g_label, 9999);
        }
        return true;
    }

    void applySettings(CCDirector* director) {
        auto mod = Mod::get();
        auto win = director->getWinSize();
        float x = mod->getSettingValue<double>("pos-x");
        float y = mod->getSettingValue<double>("pos-y");
        double opacity = mod->getSettingValue<double>("opacity");

        // Ancla = posicion relativa: el texto no se sale en los bordes.
        g_label->setAnchorPoint({ x, y });
        g_label->setPosition({ win.width * x, win.height * y });
        g_label->setScale(mod->getSettingValue<double>("scale"));
        g_label->setOpacity(static_cast<GLubyte>(opacity * 255.0));
    }
}

class $modify(CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt);

        auto director = CCDirector::sharedDirector();
        // getScheduler evita contar schedulers secundarios de otros mods.
        if (director->getScheduler() != this) return;
        if (!director->getRunningScene() || !ensureLabel(director)) return;

        // Reloj real: dt cambia con speedhacks.
        using Clock = std::chrono::steady_clock;
        static auto last = Clock::now();
        static int frames = 0;
        ++frames;

        auto now = Clock::now();
        float elapsed = std::chrono::duration<float>(now - last).count();
        if (elapsed < 0.25f) return;

        g_label->setString(fmt::format("FPS: {:.0f}", frames / elapsed).c_str());
        applySettings(director); // aplica cambios sin reiniciar
        frames = 0;
        last = now;
    }
};
