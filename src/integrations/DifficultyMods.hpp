#pragma once

#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>
#include <map>

namespace lazer::integrations {

struct DIBLadderDemon {
    int id = 0;
    double tier = 0.0;
    double enjoyment = 0.0;
    int difficulty = 0;
};

class DemonsInBetweenLoadedEvent : public geode::Event<DemonsInBetweenLoadedEvent, bool(const std::map<int, DIBLadderDemon>&)> {
public:
    using Event::Event;
};

inline std::map<int, int>& dibDifficultyMap() {
    static std::map<int, int> map;
    return map;
}

inline void ensureDIBListener() {
    static bool registered = false;
    if (registered) return;
    registered = true;
    DemonsInBetweenLoadedEvent().listen([](const std::map<int, DIBLadderDemon>& demons) {
        auto& map = dibDifficultyMap();
        map.clear();
        for (auto const& [id, demon] : demons) {
            map[id] = demon.difficulty;
        }
        return false;
    }).leak();
}

inline void applyDifficultyMods(GJDifficultySprite* face, GJGameLevel* level) {
    if (!face || !level) return;
    ensureDIBListener();

    auto* loader = geode::Loader::get();
    auto* sfc = cocos2d::CCSpriteFrameCache::sharedSpriteFrameCache();
    int stars = level->m_stars.value();

    // 1. Demons in Between (10-star demon levels)
    if (stars >= 10 && loader->isModLoaded("hiimjustin000.demons_in_between")) {
        if (auto* dibMod = loader->getLoadedMod("hiimjustin000.demons_in_between")) {
            if (dibMod->getSettingValue<bool>("enable-difficulties")) {
                auto& map = dibDifficultyMap();
                auto it = map.find(level->m_levelID.value());
                if (it != map.end() && it->second > 0) {
                    auto frameName = fmt::format("hiimjustin000.demons_in_between/DIB_{:02d}_btn_001.png", it->second);
                    if (auto* frame = sfc->spriteFrameByName(frameName.c_str())) {
                        face->setDisplayFrame(frame);
                        return;
                    }
                }
            }
        }
    }

    // 2. More Difficulties (all difficulties including Insane and official levels)
    int diffNum = stars;
    if (diffNum <= 0) {
        int d = static_cast<int>(level->m_difficulty);
        if (d == 10) diffNum = 2;
        else if (d == 20) diffNum = 3;
        else if (d == 30) diffNum = 5;
        else if (d == 40) diffNum = 6;
        else if (d == 50) diffNum = 8;
    }
    if (diffNum >= 1 && diffNum <= 10 && loader->isModLoaded("uproxide.more_difficulties")) {
        if (auto* mdMod = loader->getLoadedMod("uproxide.more_difficulties")) {
            bool enabled = (stars == 4 && mdMod->getSavedValue<bool>("casual", true)) ||
                           (stars == 7 && mdMod->getSavedValue<bool>("tough", true)) ||
                           (stars == 9 && mdMod->getSavedValue<bool>("cruel", true));
            if (enabled) {
                std::string extra = "";
                bool legacy = mdMod->getSettingValue<bool>("legacy-difficulties");
                bool godlike = mdMod->getSettingValue<bool>("godlike-faces");
                if (legacy && !godlike) {
                    extra = "_Legacy";
                } else if (!legacy && godlike) {
                    if (level->m_isEpic == 2) extra = "_Legendary";
                    else if (level->m_isEpic == 3) extra = "_Mythic";
                }
                auto frameName = fmt::format("uproxide.more_difficulties/MD_Difficulty{:02d}{}.png", diffNum, extra);
                if (auto* frame = sfc->spriteFrameByName(frameName.c_str())) {
                    face->setDisplayFrame(frame);
                    return;
                }
            }
        }
    }
}

} // namespace lazer::integrations

$execute {
    lazer::integrations::ensureDIBListener();
}
