#pragma once

#include "core/Types.hpp"
#include "ecs/Components.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <unordered_set>

namespace nve {

namespace physics {

class Collider {
private:
    glm::vec3 position;
    glm::vec3 size;
    glm::vec3 rotation;
    
public:
    Collider(const glm::vec3& position, const glm::vec3& size, const glm::vec3& rotation = glm::vec3(0));
    
    const glm::vec3& getPosition() const;
    const glm::vec3& getSize() const;
    const glm::vec3& getRotation() const;
    
    void setPosition(const glm::vec3& pos);
    void setSize(const glm::vec3& s);
    void setRotation(const glm::vec3& rot);
    
    bool intersects(const Collider& other) const;
    bool contains(const glm::vec3& point) const;
};

class RigidBody {
private:
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 acceleration;
    glm::vec3 force;
    float mass;
    float friction;
    bool isStatic;
    
    Collider* collider;
    
public:
    RigidBody(const glm::vec3& position, float mass, bool isStatic = false);
    ~RigidBody();
    
    const glm::vec3& getPosition() const;
    const glm::vec3& getVelocity() const;
    const glm::vec3& getAcceleration() const;
    float getMass() const;
    bool getIsStatic() const;
    
    void setPosition(const glm::vec3& pos);
    void setVelocity(const glm::vec3& vel);
    void setAcceleration(const glm::vec3& acc);
    void setMass(float m);
    void setIsStatic(bool static_);
    
    void addForce(const glm::vec3& f);
    void clearForces();
    
    Collider* getCollider() const;
    void setCollider(Collider* col);
    
    void update(float deltaTime);
};

class PhysicsEngine {
private:
    std::vector<RigidBody*> rigidBodies;
    std::unordered_set<size_t> dirtyBodies;
    
    float gravity;
    float airResistance;
    
    void resolveCollisions();
    void broadPhaseCollisionDetection();
    void narrowPhaseCollisionDetection();
    
public:
    PhysicsEngine(float gravity = 9.81f, float airResistance = 0.01f);
    ~PhysicsEngine();
    
    void addRigidBody(RigidBody* body);
    void removeRigidBody(RigidBody* body);
    
    void update(float deltaTime);
    
    void setGravity(float g);
    float getGravity() const;
    
    void setAirResistance(float ar);
    float getAirResistance() const;
    
    const std::vector<RigidBody*>& getRigidBodies() const;
};

} // namespace physics
} // namespace nve