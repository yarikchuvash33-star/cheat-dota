#include "gsi_listener.hpp"
#include "hero_config.hpp"
#include "input_sim.hpp"
#include "combo_runner.hpp"
#include "auto_items.hpp"
#include <nlohmann/json.hpp>
#include <iostream>
#include <atomic>
#include <thread>
#include <windows.h>

std::atomic<bool> g_run_combo{false};

int main() {
    HeroConfig   hex_cfg;
    ComboRunner  combos;
    AutoItems    auto_items;

    if (!hex_cfg.Load("gsi/hero_hex.json"))       { std::cerr << "hero_hex.json fail\n"; return 1; }
    if (!combos.Load("gsi/combos.json"))          { std::cerr << "combos.json fail\n";   return 1; }
    if (!auto_items.Load("gsi/auto_items.json"))  { std::cerr << "auto_items.json fail\n"; return 1; }

    if (!RegisterHotKey(NULL, 1, 0, VK_F5)) {
        std::cerr << "failed to register F5 hotkey\n";
    } else {
        std::cout << "Hotkey F5 registered for combos.\n";
    }

    GsiListener gsi;
    if (!gsi.Start(3000, [&](const std::string& body) {
        auto start = body.find('{');
        auto end   = body.rfind('}');
        if (start == std::string::npos || end == std::string::npos) return;

        try {
            auto j = nlohmann::json::parse(body.substr(start, end - start + 1));
            
            std::string hero_name = "";
            float hp_pct = 100.f, mana_pct = 100.f;
            if (j.contains("hero")) {
                hero_name = j["hero"].value("name", "");
                int hp = j["hero"].value("health", 0);
                int maxhp = j["hero"].value("max_health", 1);
                if (maxhp > 0) hp_pct = 100.f * hp / maxhp;
                int mp = j["hero"].value("mana", 0);
                int maxmp = j["hero"].value("max_mana", 1);
                if (maxmp > 0) mana_pct = 100.f * mp / maxmp;
            }
            
            bool lotus_ready = false, hex_ready = false, has_armlet = false;
            // ИСПРАВЛЕНО: Защита от отсутствия ключа items
            if (j.contains("items") && j["items"].is_array()) {
                for (auto& item : j["items"]) {
                    std::string n = item.value("name", "");
                    bool cd0 = item.value("cooldown", 1) == 0;
                    if (n == "item_armlet")     has_armlet = true;
                    if (n == "item_lotus_orb")  lotus_ready = cd0;
                    if (n == "item_sheepstick") hex_ready   = cd0;
                }
                auto_items.Tick(hp_pct, mana_pct, j["items"]);
            }

            if (!hero_name.empty()) {
                HeroHexRule rule = hex_cfg.Get(hero_name);
                if (rule.enabled && hex_ready) {
                    InputSim::PressItem(1); 
                }
            }
        } catch (...) {}
    })) {
        std::cerr << "failed to bind :3000\n"; return 1;
    }

    std::cout << "umbrella gsi on :3000 — press F5 for combo, ESC to stop\n";

    MSG msg;
    while (true) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_HOTKEY && msg.wParam == 1) {
                std::cout << "F5 pressed, running combo...\n";
                g_run_combo = true;
            }
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (g_run_combo) {
            combos.TryRun("invoker_coldsnap_tornado_meteor", "npc_dota_hero_invoker");
            g_run_combo = false;
        }

        Sleep(10); 
    }

    UnregisterHotKey(NULL, 1);
    gsi.Stop();
    return 0;
}
