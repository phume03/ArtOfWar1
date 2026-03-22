#ifndef ART_OF_WAR_PLAYER_H
#define ART_OF_WAR_PLAYER_H

#include "GameConstants.h"
#include <vector>
#include <memory>
#include "Entity.h"

class Player {
public:
    Player(Faction faction) : faction_(faction), cpLimit_(20) {
        resources_.gold = 500;
        resources_.metal = 500;
        resources_.wood = 500;
        resources_.rock = 500;
    }

    Faction getFaction() const { return faction_; }
    Resources& getResources() { return resources_; }
    int getCpLimit() const { return cpLimit_; }
    void setCpLimit(int limit) { cpLimit_ = limit; }

    int getCurrentCp() const {
        int cp = 0;
        for (const auto& unit : units_) {
            cp += unit->getCpCost();
        }
        return cp;
    }

    void addUnit(std::shared_ptr<Unit> unit) {
        units_.push_back(unit);
    }

    void addBuilding(std::shared_ptr<Building> building) {
        buildings_.push_back(building);
    }

    const std::vector<std::shared_ptr<Unit>>& getUnits() const { return units_; }
    const std::vector<std::shared_ptr<Building>>& getBuildings() const { return buildings_; }

private:
    Faction faction_;
    Resources resources_;
    int cpLimit_;
    std::vector<std::shared_ptr<Unit>> units_;
    std::vector<std::shared_ptr<Building>> buildings_;
};

#endif // ART_OF_WAR_PLAYER_H
