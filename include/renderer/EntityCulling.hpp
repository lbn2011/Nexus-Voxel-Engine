#pragma once

#include "core/Types.hpp"
#include "ecs/Entity.hpp"
#include "ecs/Components.hpp"
#include "world/ChunkSection.hpp"
#include "world/World.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

namespace nve {

namespace renderer {

class EntityCulling {
private:
    struct EntityVisibility {
        ecs::Entity entity;
        bool visible;
        glm::vec3 position;
        float radius;

        EntityVisibility(ecs::Entity entity, const glm::vec3& position, float radius)
            : entity(entity), visible(true), position(position), radius(radius) {
        }
    };

    std::unordered_map<ecs::Entity, EntityVisibility> entityVisibilityMap;
    std::unordered_set<ecs::Entity> visibleEntities;

    struct VisibilityTask {
        ecs::Entity entity;
        glm::vec3 entityPos;
        float entityRadius;
        glm::vec3 cameraPos;
        glm::mat4 viewProj;

        VisibilityTask(ecs::Entity entity, const glm::vec3& entityPos, float entityRadius,
            const glm::vec3 cameraPos, const glm::mat4 viewProj)
            : entity(entity), entityPos(entityPos), entityRadius(entityRadius),
            cameraPos(cameraPos), viewProj(viewProj) {
        }
    };

    std::vector<std::thread> workerThreads;
    std::queue<VisibilityTask> taskQueue;
    std::mutex taskMutex;
    std::condition_variable taskCV;
    bool running;
    
    world::World* world;

    bool isEntityVisible(const VisibilityTask& task);
    bool tracePath(const glm::vec3& start, const glm::vec3& end) const;
    bool isInFrustum(const glm::vec3& position, float radius, const glm::mat4& viewProj) const;

    void workerThreadFunction();

public:
    EntityCulling(world::World* world = nullptr, int threadCount = 4);
    ~EntityCulling();
    
    void setWorld(world::World* worldPtr);

    void addEntity(ecs::Entity entity, const glm::vec3& position, float radius);
    void removeEntity(ecs::Entity entity);
    void updateEntity(ecs::Entity entity, const glm::vec3& position, float radius);

    void update(const glm::vec3& cameraPos, const glm::mat4& viewProj);
    const std::unordered_set<ecs::Entity>& getVisibleEntities() const;

    bool isVisible(ecs::Entity entity) const;
    void clear();
};

} // namespace renderer
} // namespace nve
