#include "GameController.h"
#include <cmath>
#include <algorithm>
#include "AndroidOut.h"

GameController::GameController() : nextEntityId_(0), aiTimer_(0), isConstructionMode_(false), gameState_(GameState::PLAYING), selectedBuilding_(nullptr) {
    visibilityGrid_.resize(FOG_GRID_SIZE * FOG_GRID_SIZE, false);
    localPlayer_ = std::make_unique<Player>(Faction::CONFEDERATION);
    initMission();
}

void GameController::initMission() {
    otherPlayers_.clear();
    selectedUnits_.clear();
    selectedBuilding_ = nullptr;
    directControlUnit_ = nullptr;
    gameState_ = GameState::PLAYING;
    isConstructionMode_ = false;

    const Mission& current = campaignManager_.getCurrentMission();
    aout << "Starting Mission: " << current.name << " in " << (int)current.region << std::endl;

    spawnBuilding(*localPlayer_, BuildingType::HEADQUARTERS, Vector3{-8.0f, 0.0f, 0.0f});

    auto enemyPlayer = std::make_shared<Player>(Faction::RESISTANCE);
    spawnBuilding(*enemyPlayer, BuildingType::HEADQUARTERS, Vector3{8.0f, 0.0f, 0.0f});
    spawnUnit(*enemyPlayer, UnitType::INFANTRY, Vector3{7.0f, 2.0f, 0.0f});
    otherPlayers_.push_back(enemyPlayer);

    updateFogOfWar();
}

void GameController::update(float deltaTime) {
    if (gameState_ != GameState::PLAYING) return;

    auto updatePlayerEntities = [&](Player& player) {
        auto& units = const_cast<std::vector<std::shared_ptr<Unit>>&>(player.getUnits());
        for (auto it = units.begin(); it != units.end();) {
            if (!(*it)->isAlive()) {
                auto selIt = std::find(selectedUnits_.begin(), selectedUnits_.end(), *it);
                if (selIt != selectedUnits_.end()) selectedUnits_.erase(selIt);
                it = units.erase(it);
            } else {
                (*it)->update(deltaTime);
                ++it;
            }
        }

        auto& blds = const_cast<std::vector<std::shared_ptr<Building>>&>(player.getBuildings());
        for (auto it = blds.begin(); it != blds.end();) {
            if (!(*it)->isAlive()) {
                if (*it == selectedBuilding_) selectedBuilding_ = nullptr;
                it = blds.erase(it);
            } else {
                (*it)->update(deltaTime);

                // Handle Production
                bool unitReady = false;
                UnitType type = (*it)->updateProduction(deltaTime, unitReady);
                if (unitReady) {
                    spawnUnit(player, type, (*it)->getPosition() + Vector3{2.0f, 0, 0});
                }
                ++it;
            }
        }
    };

    updatePlayerEntities(*localPlayer_);
    for (auto& p : otherPlayers_) updatePlayerEntities(*p);

    // Repulsion/Collision avoidance
    auto& localUnits = localPlayer_->getUnits();
    for (size_t i = 0; i < localUnits.size(); ++i) {
        for (size_t j = i + 1; j < localUnits.size(); ++j) {
            Vector3 p1 = localUnits[i]->getPosition();
            Vector3 p2 = localUnits[j]->getPosition();
            float dx = p1.x - p2.x, dy = p1.y - p2.y;
            float dist = sqrt(dx*dx + dy*dy);
            if (dist < 0.8f && dist > 0.01f) {
                float force = (0.8f - dist) * 0.2f;
                localUnits[i]->setPosition(p1 + Vector3{dx/dist*force, dy/dist*force, 0});
                localUnits[j]->setPosition(p2 - Vector3{dx/dist*force, dy/dist*force, 0});
            }
        }
    }

    for (auto& b : localPlayer_->getBuildings()) {
        if (b->getType() == BuildingType::SUPPLY_CENTER) localPlayer_->getResources().add(ResourceType::GOLD, 1);
    }

    updateAI(deltaTime);
    updateFogOfWar();
    checkObjectives();
}

void GameController::updateAI(float deltaTime) {
    aiTimer_ += deltaTime;
    if (aiTimer_ >= 5.0f) {
        aiTimer_ = 0;
        for (auto& player : otherPlayers_) {
            if (player->getFaction() == Faction::RESISTANCE) {
                if (!player->getBuildings().empty()) {
                    auto hq = player->getBuildings()[0];
                    if (player->getCurrentCp() < player->getCpLimit()) {
                        hq->queueUnit(UnitType::INFANTRY);
                    }
                }
                for (auto& u : player->getUnits()) {
                    if (!u->getTargetEntity() && !localPlayer_->getBuildings().empty()) {
                        u->setTargetEntity(localPlayer_->getBuildings()[0]);
                    }
                }
            }
        }
    }
}

void GameController::updateFogOfWar() {
    std::fill(visibilityGrid_.begin(), visibilityGrid_.end(), false);
    float viewRange = 6.0f;
    auto reveal = [&](Vector3 pos) {
        int gx = (int)((pos.x + FOG_WORLD_SIZE/2.0f) / FOG_WORLD_SIZE * FOG_GRID_SIZE);
        int gy = (int)((pos.y + FOG_WORLD_SIZE/2.0f) / FOG_WORLD_SIZE * FOG_GRID_SIZE);
        int gr = (int)(viewRange / FOG_WORLD_SIZE * FOG_GRID_SIZE);
        for(int x = std::max(0, gx-gr); x < std::min(FOG_GRID_SIZE, gx+gr); ++x) {
            for(int y = std::max(0, gy-gr); y < std::min(FOG_GRID_SIZE, gy+gr); ++y) {
                visibilityGrid_[y * FOG_GRID_SIZE + x] = true;
            }
        }
    };
    for(auto& u : localPlayer_->getUnits()) reveal(u->getPosition());
    for(auto& b : localPlayer_->getBuildings()) reveal(b->getPosition());
}

bool GameController::isVisible(float x, float y) const {
    int gx = (int)((x + FOG_WORLD_SIZE/2.0f) / FOG_WORLD_SIZE * FOG_GRID_SIZE);
    int gy = (int)((y + FOG_WORLD_SIZE/2.0f) / FOG_WORLD_SIZE * FOG_GRID_SIZE);
    if (gx < 0 || gx >= FOG_GRID_SIZE || gy < 0 || gy >= FOG_GRID_SIZE) return false;
    return visibilityGrid_[gy * FOG_GRID_SIZE + gx];
}

void GameController::checkObjectives() {
    bool enemyHqExists = false;
    for (auto& p : otherPlayers_) {
        if (p->getFaction() == Faction::RESISTANCE) {
            for (auto& b : p->getBuildings()) if (b->getType() == BuildingType::HEADQUARTERS) enemyHqExists = true;
        }
    }
    if (!enemyHqExists) gameState_ = GameState::VICTORY;

    bool playerHqExists = false;
    for (auto& b : localPlayer_->getBuildings()) if (b->getType() == BuildingType::HEADQUARTERS) playerHqExists = true;
    if (!playerHqExists) gameState_ = GameState::DEFEAT;
}

void GameController::handleTap(float x, float y) {
    if (gameState_ == GameState::VICTORY) { nextMission(); return; }
    if (gameState_ == GameState::DEFEAT) { initMission(); return; }

    // HUD: Bottom Left - Construction Menu
    if (y < -10.0f) {
        if (x < -8.0f) toggleConstructionMode(BuildingType::SUPPLY_CENTER);
        else if (x < -4.0f) toggleConstructionMode(BuildingType::BARRACKS);
        else if (x < 0.0f) toggleConstructionMode(BuildingType::FACTORY);
        return;
    }

    // HUD: Bottom Right - Unit Training (Context Sensitive)
    if (selectedBuilding_ && y < -10.0f && x > 4.0f) {
        if (selectedBuilding_->getType() == BuildingType::HEADQUARTERS || selectedBuilding_->getType() == BuildingType::BARRACKS) {
            if (x > 8.0f) selectedBuilding_->queueUnit(UnitType::INFANTRY);
        } else if (selectedBuilding_->getType() == BuildingType::FACTORY) {
            if (x > 8.0f) selectedBuilding_->queueUnit(UnitType::TANK);
        }
        return;
    }

    if (isConstructionMode_) {
        // Simple placement cost check
        int cost = (selectedBuildingType_ == BuildingType::FACTORY) ? 300 : 150;
        if (localPlayer_->getResources().gold >= cost) {
            localPlayer_->getResources().gold -= cost;
            spawnBuilding(*localPlayer_, selectedBuildingType_, Vector3{x, y, 0.0f});
        }
        isConstructionMode_ = false;
        return;
    }

    // Target Selection
    std::shared_ptr<Entity> target = nullptr;
    for (auto& p : otherPlayers_) {
        for (auto& u : p->getUnits()) {
            float dx = u->getPosition().x - x, dy = u->getPosition().y - y;
            if (sqrt(dx*dx + dy*dy) < 1.0f) { target = u; break; }
        }
        if(target) break;
        for (auto& b : p->getBuildings()) {
            float dx = b->getPosition().x - x, dy = b->getPosition().y - y;
            if (sqrt(dx*dx + dy*dy) < 1.5f) { target = b; break; }
        }
    }

    if (!selectedUnits_.empty()) {
        if (target) for (auto& u : selectedUnits_) u->setTargetEntity(target);
        else for (auto& u : selectedUnits_) { u->setTargetPosition(Vector3{x, y, 0}); u->setTargetEntity(nullptr); }
        return;
    }

    selectedUnits_.clear();
    selectedBuilding_ = nullptr;

    for (auto& u : localPlayer_->getUnits()) {
        float dx = u->getPosition().x - x, dy = u->getPosition().y - y;
        if (sqrt(dx*dx + dy*dy) < 1.2f) { selectedUnits_.push_back(u); return; }
    }

    for (auto& b : localPlayer_->getBuildings()) {
        float dx = b->getPosition().x - x, dy = b->getPosition().y - y;
        if (sqrt(dx*dx + dy*dy) < 1.8f) { selectedBuilding_ = b; return; }
    }
}

void GameController::toggleConstructionMode(BuildingType type) {
    if (isConstructionMode_ && selectedBuildingType_ == type) isConstructionMode_ = false;
    else { isConstructionMode_ = true; selectedBuildingType_ = type; }
}

void GameController::spawnUnit(Player& player, UnitType type, Vector3 position) {
    int cpCost = (type == UnitType::TANK) ? 3 : 1;
    if (player.getCurrentCp() + cpCost <= player.getCpLimit()) {
        player.addUnit(std::make_shared<Unit>(getNextId(), player.getFaction(), position, type, cpCost));
    }
}

void GameController::spawnBuilding(Player& player, BuildingType type, Vector3 position) {
    player.addBuilding(std::make_shared<Building>(getNextId(), player.getFaction(), position, type));
    if (type == BuildingType::HEADQUARTERS) player.setCpLimit(player.getCpLimit() + 10);
    else if (type == BuildingType::BARRACKS || type == BuildingType::FACTORY) player.setCpLimit(player.getCpLimit() + 5);
}

void GameController::nextMission() {
    campaignManager_.completeMission();
    initMission();
}
