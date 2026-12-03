#include "gsi_listener.hpp"
#include "hero_config.hpp"
#include "input_sim.hpp"
#include <nlohmann/json.hpp>
#include <iostream>

int main() {
    HeroConfig hex_cfg;
    if (!hex_cfg.Load("gsi/hero_hex.json")) {
        std::cerr << "hero_hex.json fail\n"; return 1;
    }

    GsiListener gsi;
    if (!gsi.Start(3000, [&](const std::string& body) {
        auto start = body.find('{');
        auto end   = body.rfind('}');
        if (start == std::string::npos || end == std::string::npos) return;

        try {
            auto j = nlohmann::json::parse(body.substr(start, end - start + 1));
            
            // Армлет / Лотус / Хекс
            float hp_pct = 100.f;
            if (j.contains("hero")) {
                int hp    = j["hero"].value("health", 0);
                int maxhp = j["hero"].value("max_health", 1);
                if (maxhp > 0) hp_pct = 100.f * hp / maxhp;
            }
            
            bool lotus_ready = false, hex_ready = false, has_armlet = false;
            if (j.contains("items")) {
                for (auto& item : j["items"]) {
                    std::string n = item.value("name", "");
                    bool cd0 = item.value("cooldown", 1) == 0;
                    if (n == "item_armlet")     has_armlet = true;
                    if (n == "item_lotus_orb")  lotus_ready = cd0;
                    if (n == "item_sheepstick") hex_ready   = cd0;
                }
            }

            // Проверка на хекс по герою
            if (j.contains("hero")) {
                std::string hero = j["hero"].value("name", "");
                if (!hero.empty()) {
                    HeroHexRule rule = hex_cfg.Get(hero);
                    if (rule.enabled && hex_ready) {
                        InputSim::PressItem(1); // Слот хекса
                    }
                }
            }
        } catch (...) {}
    })) {
        std::cerr << "failed to bind :3000\n"; return 1;
    }

    std::cout << "umbrella gsi on :3000 — ctrl+c to stop\n";
    std::cin.get();
    gsi.Stop();
    return 0;
}
