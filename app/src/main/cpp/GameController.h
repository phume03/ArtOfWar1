#ifndef ART_OF_WAR_GAME_CONTROLLER_H
#define ART_OF_WAR_GAME_CONTROLLER_H

#include <vector>
#include <memory>
#include <set>
#include "Player.h"
#include "Entity.h"
#include "CampaignManager.h"

enum class GameState {
    PLAYING,
    VICTORY,
    DEFEAT
};

class GameController {
public:
    GameController();
    ~GameController() = default;

    void update(float deltaTime);
    void handleTap(float x, float y);
    void handleDrag(float x1, float y1, float x2, float y2);

    // Direct Control
    void setDirectControlUnit(std::shared_ptr<Unit> unit);
    void updateDirectControl(float joyX, float joyY);

    const std::unique_ptr<Player>& getLocalPlayer() const { return localPlayer_; }
    const std::vector<std::shared_ptr<Player>>& getOtherPlayers() const { return otherPlayers_; }
    const CampaignManager& getCampaignManager() const { return campaignManager_; }

    void spawnUnit(Player& player, UnitType type, Vector3 position);
    void spawnBuilding(Player& player, BuildingType type, Vector3 position);

    // Construction
    bool isConstructionMode() const { return isConstructionMode_; }
    void toggleConstructionMode(BuildingType type);
    BuildingType getSelectedBuildingType() const { return selectedBuildingType_; }

    // Production UI helper
    std::shared_ptr<Building> getSelectedBuilding() const { return selectedBuilding_; }

    // Fog of War
    bool isVisible(float x, float y) const;
    void updateFogOfWar();

    // Mission Objectives
    GameState getGameState() const { return gameState_; }
    void nextMission();

    float getAiTimer() const { return aiTimer_; }

private:
    void initMission();
    void updateAI(float deltaTime);
    void checkObjectives();

    std::unique_ptr<Player> localPlayer_;
    std::vector<std::shared_ptr<Player>> otherPlayers_;

    std::vector<std::shared_ptr<Unit>> selectedUnits_;
    std::shared_ptr<Building> selectedBuilding_;
    std::shared_ptr<Unit> directControlUnit_;

    CampaignManager campaignManager_;
    GameState gameState_;

    // Construction state
    bool isConstructionMode_;
    BuildingType selectedBuildingType_;

    // Fog of War (grid-based)
    static constexpr int FOG_GRID_SIZE = 40;
    static constexpr float FOG_WORLD_SIZE = 20.0f;
    std::vector<bool> visibilityGrid_;

    int nextEntityId_;
    int getNextId() { return nextEntityId_++; }

    float aiTimer_ = 0.0f;
};

#endif // ART_OF_WAR_GAME_CONTROLLER_H
