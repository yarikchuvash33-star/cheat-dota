#pragma once
#include "input_sim.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <unordered_map>
#include <atomic>

struct ComboStep {
    std::string ability;
    char        key;
    int         delay_ms;
};

struct Combo {
    std::string hero;
    bool        enabled = false;
    std::vector<ComboStep> steps;
};

class ComboRunner {
public:
    bool Load(const std::string& path) {
        std::ifstream f(path);
        if (!f) return false;
        nlohmann::json j;
        f >> j;
        if (!j.contains("combos")) return false;
        for (auto& [name, v] : j["combos"].items()) {
            Combo c;
            c.hero    = v.value("hero", "");
            c.enabled = v.value("enabled", false);
            for (auto& s : v["steps"]) {
                ComboStep step;
                step.ability  = s.value("ability", "");
                step.key      = s.value("key", " ")[0];
                step.delay_ms = s.value("delay_ms", 100);
                c.steps.push_back(step);
            }
            combos_[name] = c;
        }
        return true;
    }

    void TryRun(const std::string& combo_name, const std::string& hero) {
        auto it = combos_.find(combo_name);
        if (it == combos_.end() || !it->second.enabled) return;
        if (it->second.hero != hero) return;
        if (running_.exchange(true)) return;
        
        std::thread([this, c = it->second]{
            for (auto& step : c.steps) {
                InputSim::Press(step.key);
                std::this_thread::sleep_for(std::chrono::milliseconds(step.delay_ms));
            }
            running_ = false;
        }).detach();
    }

private:
    std::unordered_map<std::string, Combo> combos_;
    std::atomic<bool> running_{false};
};
