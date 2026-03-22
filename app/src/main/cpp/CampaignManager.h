#ifndef ART_OF_WAR_CAMPAIGN_MANAGER_H
#define ART_OF_WAR_CAMPAIGN_MANAGER_H

#include <vector>
#include <string>

enum class Region {
    AFRICA,
    AMERICAS,
    ASIA,
    EUROPE,
    GLOBAL_CONFLICT
};

struct Mission {
    std::string name;
    Region region;
    int difficulty;
    bool isCompleted;
};

class CampaignManager {
public:
    CampaignManager() : currentMissionIndex_(0) {
        initCampaign();
    }

    void initCampaign() {
        // Africa Campaigns
        missions_.push_back({"Nile Delta", Region::AFRICA, 1, false});
        missions_.push_back({"Sahara Outpost", Region::AFRICA, 1, false});
        missions_.push_back({"Congo Jungle", Region::AFRICA, 2, false});

        // Americas Campaigns
        missions_.push_back({"Amazon Resistance", Region::AMERICAS, 2, false});
        missions_.push_back({"Confederate Uprising", Region::AMERICAS, 3, false});

        // Asia Campaigns
        missions_.push_back({"Mekong Delta", Region::ASIA, 3, false});
        missions_.push_back({"Himalayan Fortress", Region::ASIA, 4, false});

        // Europe Campaigns
        missions_.push_back({"Alps Defense", Region::EUROPE, 4, false});
        missions_.push_back({"Berlin Siege", Region::EUROPE, 5, false});

        // Final Global Conflict
        missions_.push_back({"World Summit", Region::GLOBAL_CONFLICT, 6, false});
    }

    const Mission& getCurrentMission() const {
        return missions_[currentMissionIndex_];
    }

    void completeMission() {
        if (currentMissionIndex_ < missions_.size()) {
            missions_[currentMissionIndex_].isCompleted = true;
            currentMissionIndex_++;
        }
    }

    bool isCampaignFinished() const {
        return currentMissionIndex_ >= missions_.size();
    }

    Region getCurrentRegion() const {
        if (currentMissionIndex_ < missions_.size()) {
            return missions_[currentMissionIndex_].region;
        }
        return Region::GLOBAL_CONFLICT;
    }

private:
    std::vector<Mission> missions_;
    int currentMissionIndex_;
};

#endif // ART_OF_WAR_CAMPAIGN_MANAGER_H
