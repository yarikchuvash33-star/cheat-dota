#pragma once
#include <string>
#include <unordered_map>
#include <fstream>
#include <nlohmann/json.hpp>

struct HeroHexRule {
    bool  enabled  = true;
    float radius   = 600.0f;
    int   priority = 1;
    bool  require_hex = true;
};

class HeroConfig {
public:
    bool Load(const std::string& path) {
        std::ifstream f(path);
        if (!f) return false;
        nlohmann::json j;
        f >> j;
        if (j.contains("default")) {
            const auto& d = j["default"];
            default_.enabled  = d.value("enabled", true);
            default_.radius   = d.value("radius", 600.0f);
            default_.priority = d.value("priority", 1);
        }
        if (j.contains("heroes")) {
            for (auto& [name, v] : j["heroes"].items()) {
                HeroHexRule r = default_;
                r.enabled  = v.value("enabled", r.enabled);
                r.radius   = v.value("radius",  r.radius);
                r.priority = v.value("priority",r.priority);
                rules_[name] = r;
            }
        }
        return true;
    }

    HeroHexRule Get(const std::string& hero) const {
        auto it = rules_.find(hero);
        return it != rules_.end() ? it->second : default_;
    }

private:
    HeroHexRule default_;
    std::unordered_map<std::string, HeroHexRule> rules_;
};
