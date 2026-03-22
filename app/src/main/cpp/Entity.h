#ifndef ART_OF_WAR_ENTITY_H
#define ART_OF_WAR_ENTITY_H

#include "GameConstants.h"
#include "Model.h"
#include <vector>
#include <cmath>
#include <memory>
#include <queue>

class Entity {
public:
    Entity(int id, Faction faction, Vector3 position)
        : id_(id), faction_(faction), position_(position), health_(100), maxHealth_(100) {}

    virtual ~Entity() = default;

    int getId() const { return id_; }
    Faction getFaction() const { return faction_; }
    Vector3 getPosition() const { return position_; }
    void setPosition(Vector3 pos) { position_ = pos; }

    float getHealth() const { return health_; }
    float getMaxHealth() const { return maxHealth_; }
    void setHealth(float h) { health_ = h; }
    void takeDamage(float damage) { health_ -= damage; if (health_ < 0) health_ = 0; }

    bool isAlive() const { return health_ > 0; }

protected:
    int id_;
    Faction faction_;
    Vector3 position_;
    float health_;
    float maxHealth_;
};

class Unit : public Entity {
public:
    Unit(int id, Faction faction, Vector3 position, UnitType type, int cpCost)
        : Entity(id, faction, position), type_(type), cpCost_(cpCost), targetPosition_(position),
          attackRange_(2.0f), attackPower_(10.0f), attackCooldown_(1.0f), lastAttackTime_(0.0f) {
        switch(type) {
            case UnitType::TANK:
                health_ = 300; maxHealth_ = 300;
                attackRange_ = 4.0f; attackPower_ = 40.0f; attackCooldown_ = 2.0f;
                break;
            case UnitType::AIRCRAFT:
                health_ = 150; maxHealth_ = 150;
                attackRange_ = 5.0f; attackPower_ = 25.0f; attackCooldown_ = 1.5f;
                break;
            case UnitType::INFANTRY:
                health_ = 100; maxHealth_ = 100;
                attackRange_ = 3.0f; attackPower_ = 10.0f; attackCooldown_ = 0.8f;
                break;
            default: break;
        }
    }

    UnitType getType() const { return type_; }
    int getCpCost() const { return cpCost_; }

    void setTargetPosition(Vector3 pos) {
        targetPosition_ = pos;
        targetEntity_ = nullptr;
    }
    Vector3 getTargetPosition() const { return targetPosition_; }

    void setTargetEntity(std::shared_ptr<Entity> entity) { targetEntity_ = entity; }
    std::shared_ptr<Entity> getTargetEntity() const { return targetEntity_; }

    virtual void update(float deltaTime) {
        lastAttackTime_ += deltaTime;

        if (targetEntity_ && targetEntity_->isAlive()) {
            float dx = targetEntity_->getPosition().x - position_.x;
            float dy = targetEntity_->getPosition().y - position_.y;
            float dist = sqrt(dx * dx + dy * dy);

            if (dist <= attackRange_) {
                if (lastAttackTime_ >= attackCooldown_) {
                    targetEntity_->takeDamage(attackPower_);
                    lastAttackTime_ = 0.0f;
                }
                return;
            } else {
                targetPosition_ = targetEntity_->getPosition();
            }
        }

        float speed = (type_ == UnitType::AIRCRAFT) ? 5.0f : 2.0f;
        float dx = targetPosition_.x - position_.x;
        float dy = targetPosition_.y - position_.y;
        float dist = sqrt(dx * dx + dy * dy);
        if (dist > 0.1f) {
            position_.x += (dx / dist) * speed * deltaTime;
            position_.y += (dy / dist) * speed * deltaTime;
        }
    }

private:
    UnitType type_;
    int cpCost_;
    Vector3 targetPosition_;
    std::shared_ptr<Entity> targetEntity_ = nullptr;

    float attackRange_;
    float attackPower_;
    float attackCooldown_;
    float lastAttackTime_;
};

class Building : public Entity {
public:
    Building(int id, Faction faction, Vector3 position, BuildingType type)
        : Entity(id, faction, position), type_(type), level_(1), isConstructing_(false),
          productionTimer_(0), isProducingUnit_(false) {
        health_ = 500; maxHealth_ = 500;
        if (type == BuildingType::HEADQUARTERS) { health_ = 2000; maxHealth_ = 2000; }
    }

    BuildingType getType() const { return type_; }
    int getLevel() const { return level_; }

    bool isConstructing() const { return isConstructing_; }
    void setConstructing(bool constructing) { isConstructing_ = constructing; }

    void queueUnit(UnitType type) {
        productionQueue_.push(type);
    }

    bool isProducing() const { return isProducingUnit_ || !productionQueue_.empty(); }
    float getProductionProgress() const { return productionTimer_ / 5.0f; }

    UnitType updateProduction(float deltaTime, bool& outUnitReady) {
        outUnitReady = false;
        if (!isProducingUnit_ && !productionQueue_.empty()) {
            activeUnitType_ = productionQueue_.front();
            productionQueue_.pop();
            isProducingUnit_ = true;
            productionTimer_ = 0;
        }

        if (isProducingUnit_) {
            productionTimer_ += deltaTime;
            if (productionTimer_ >= 5.0f) {
                isProducingUnit_ = false;
                outUnitReady = true;
                return activeUnitType_;
            }
        }
        return UnitType::INFANTRY;
    }

    void update(float deltaTime) {
        if (isConstructing_) {
            productionTimer_ += deltaTime;
            if (productionTimer_ >= 5.0f) {
                isConstructing_ = false;
                productionTimer_ = 0;
            }
        }
    }

private:
    BuildingType type_;
    int level_;
    bool isConstructing_;
    float productionTimer_;

    std::queue<UnitType> productionQueue_;
    bool isProducingUnit_;
    UnitType activeUnitType_;
};

#endif // ART_OF_WAR_ENTITY_H
