#pragma once

#include <Geode/Geode.hpp>
#include <Geode/loader/Event.hpp>
#include <map>

struct LadderDemon {
    int id = 0;
    double tier = 0.0;
    double enjoyment = 0.0;
    int difficulty = 0;
};

class DemonsInBetweenLoadedEvent : public geode::Event<DemonsInBetweenLoadedEvent, bool(const std::map<int, LadderDemon>&)> {
public:
    using Event::Event;
};

namespace lazer::integrations {

inline std::map<int, int>& dibDifficultyMap() {
    static std::map<int, int> map;
    return map;
}

inline void ensureDIBListener() {
    static bool registered = false;
    if (registered) return;
    registered = true;
    DemonsInBetweenLoadedEvent().listen([](const std::map<int, LadderDemon>& demons) {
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
    bool isOfficial = (level->m_levelType == GJLevelType::Main);

    // 1. Demons in Between (online 10-star demon levels)
    if (!isOfficial && stars >= 10 && loader->isModLoaded("hiimjustin000.demons_in_between")) {
        if (auto* dibMod = loader->getLoadedMod("hiimjustin000.demons_in_between")) {
            if (dibMod->getSettingValue<bool>("enable-difficulties")) {
                auto& map = dibDifficultyMap();
                auto it = map.find(level->m_levelID.value());
                if (it != map.end() && it->second > 0) {
                    auto f1 = fmt::format("hiimjustin000.demons_in_between/DIB_{:02d}_001.png", it->second);
                    auto f2 = fmt::format("hiimjustin000.demons_in_between/DIB_{:02d}_btn_001.png", it->second);
                    if (auto* frame = sfc->spriteFrameByName(f1.c_str())) {
                        face->setDisplayFrame(frame);
                        return;
                    } else if (auto* frame2 = sfc->spriteFrameByName(f2.c_str())) {
                        face->setDisplayFrame(frame2);
                        return;
                    }
                }
            }
        }
    }

    // 2. More Difficulties (4-star Casual, 7-star Tough, 9-star Cruel + official equivalents)
    int mdStars = stars;
    if (isOfficial) {
        int d = static_cast<int>(level->m_difficulty);
        if (d == 4 && stars >= 9) mdStars = 7;
        else if (d == 5 && stars >= 11) mdStars = 9;
    }

    if ((mdStars == 4 || mdStars == 7 || mdStars == 9) && loader->isModLoaded("uproxide.more_difficulties")) {
        if (auto* mdMod = loader->getLoadedMod("uproxide.more_difficulties")) {
            bool enabled = (mdStars == 4 && mdMod->getSavedValue<bool>("casual", true)) ||
                           (mdStars == 7 && mdMod->getSavedValue<bool>("tough", true)) ||
                           (mdStars == 9 && mdMod->getSavedValue<bool>("cruel", true));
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
                auto frameName = fmt::format("uproxide.more_difficulties/MD_Difficulty{:02d}{}.png", mdStars, extra);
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
