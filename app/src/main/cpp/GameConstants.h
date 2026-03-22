#ifndef ART_OF_WAR_GAME_CONSTANTS_H
#define ART_OF_WAR_GAME_CONSTANTS_H

#include <string>

enum class Faction {
    CONFEDERATION, // Light path
    RESISTANCE      // Dark path
};

enum class ResourceType {
    GOLD,
    METAL,
    WOOD,
    ROCK
};

enum class UnitType {
    INFANTRY,
    VEHICLE,
    TANK,
    AIRCRAFT,
    NAVAL,
    HERO
};

enum class BuildingType {
    HEADQUARTERS,
    BARRACKS,
    FACTORY,
    AIRFIELD,
    SUPPLY_CENTER
};

struct Resources {
    int gold = 0;
    int metal = 0;
    int wood = 0;
    int rock = 0;

    void add(ResourceType type, int amount) {
        switch (type) {
            case ResourceType::GOLD: gold += amount; break;
            case ResourceType::METAL: metal += amount; break;
            case ResourceType::WOOD: wood += amount; break;
            case ResourceType::ROCK: rock += amount; break;
        }
    }

    bool canAfford(const Resources& cost) const {
        return gold >= cost.gold && metal >= cost.metal && wood >= cost.wood && rock >= cost.rock;
    }

    void subtract(const Resources& cost) {
        gold -= cost.gold;
        metal -= cost.metal;
        wood -= cost.wood;
        rock -= cost.rock;
    }
};

struct UnitData {
    int goldCost;
    int cpCost;
    float health;
    float attackRange;
    float attackPower;
    float cooldown;
};

struct BuildingData {
    int goldCost;
    float health;
    float productionTime;
};

#endif // ART_OF_WAR_GAME_CONSTANTS_H
