#pragma once
#include "input_sim.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <string>
#include <chrono>
#include <unordered_map>

struct ItemRule {
    bool  enabled   = false;
    int   slot      = 1;
    std::string condition;
    float threshold = 0.0f;
    float hysteresis = 0.0f;
    int   cooldown_safety_ms = 500;
};

class AutoItems {
public:
    bool Load(const std::string& path) {
        std::ifstream f(path);
        if (!f) return false;
        nlohmann::json j;
        f >> j;
        if (!j.contains("items")) return false;
        for (auto& [name, v] : j["items"].items()) {
            ItemRule r;
            r.enabled   = v.value("enabled", false);
            r.slot      = v.value("slot", 1);
            r.condition = v.value("condition", "");
            r.threshold = v.value("threshold", 0.0f);
            r.hysteresis= v.value("hysteresis", 0.0f);
            r.cooldown_safety_ms = v.value("cooldown_safety_ms", 500);
            rules_[name] = r;
        }
        return true;
    }

    void Tick(float hp_pct, float mana_pct, const nlohmann::json& gsi_items) {
        for (auto& [name, rule] : rules_) {
            if (!rule.enabled) continue;
            bool should_press = false;
            if (rule.condition == "hp_below" && hp_pct < rule.threshold) should_press = true;
            else if (rule.condition == "mana_below" && mana_pct < rule.threshold) should_press = true;
            else if (rule.condition == "charges_above") {
                for (auto& it : gsi_items) {
                    if (it.value("slot", -1) == rule.slot) {
                        if (it.value("charges", 0) > rule.threshold) should_press = true;
                        break;
                    }
                }
            }

            if (should_press && CanPress(name, rule)) {
                InputSim::PressItem(rule.slot);
                MarkPressed(name);
            }
        }
    }

private:
    bool CanPress(const std::string& name, const ItemRule& rule) {
        auto it = last_press_.find(name);
        if (it == last_press_.end()) return true;
        auto now = std::chrono::steady_clock::now();
        auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(now - it->second).count();
        return diff >= rule.cooldown_safety_ms;
    }
    void MarkPressed(const std::string& name) {
        last_press_[name] = std::chrono::steady_clock::now();
    }

    std::unordered_map<std::string, ItemRule> rules_;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> last_press_;
};
