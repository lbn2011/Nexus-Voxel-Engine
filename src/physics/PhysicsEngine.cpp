#include "physics/PhysicsEngine.hpp"
#include "core/LogManager.hpp"

namespace nve {

namespace physics {

Collider::Collider(const glm::vec3& position, const glm::vec3& size, const glm::vec3& rotation) 
    : position(position), size(size), rotation(rotation) {
}

const glm::vec3& Collider::getPosition() const {
    return position;
}

const glm::vec3& Collider::getSize() const {
    return size;
}

const glm::vec3& Collider::getRotation() const {
    return rotation;
}

void Collider::setPosition(const glm::vec3& pos) {
    position = pos;
}

void Collider::setSize(const glm::vec3& s) {
    size = s;
}

void Collider::setRotation(const glm::vec3& rot) {
    rotation = rot;
}

bool Collider::intersects(const Collider& other) const {
    // 简化的 AABB 碰撞检测
    glm::vec3 min1 = position - size / 2.0f;
    glm::vec3 max1 = position + size / 2.0f;
    glm::vec3 min2 = other.position - other.size / 2.0f;
    glm::vec3 max2 = other.position + other.size / 2.0f;
    
    return (min1.x < max2.x && max1.x > min2.x) &&
           (min1.y < max2.y && max1.y > min2.y) &&
           (min1.z < max2.z && max1.z > min2.z);
}

bool Collider::contains(const glm::vec3& point) const {
    glm::vec3 min = position - size / 2.0f;
    glm::vec3 max = position + size / 2.0f;
    
    return point.x >= min.x && point.x <= max.x &&
           point.y >= min.y && point.y <= max.y &&
           point.z >= min.z && point.z <= max.z;
}

RigidBody::RigidBody(const glm::vec3& position, float mass, bool isStatic) 
    : position(position), velocity(0), acceleration(0), force(0),
      mass(mass), friction(0.99f), isStatic(isStatic), collider(nullptr) {
}

RigidBody::~RigidBody() {
    if (collider) {
        delete collider;
    }
}

const glm::vec3& RigidBody::getPosition() const {
    return position;
}

const glm::vec3& RigidBody::getVelocity() const {
    return velocity;
}

const glm::vec3& RigidBody::getAcceleration() const {
    return acceleration;
}

float RigidBody::getMass() const {
    return mass;
}

bool RigidBody::getIsStatic() const {
    return isStatic;
}

void RigidBody::setPosition(const glm::vec3& pos) {
    position = pos;
    if (collider) {
        collider->setPosition(pos);
    }
}

void RigidBody::setVelocity(const glm::vec3& vel) {
    velocity = vel;
}

void RigidBody::setAcceleration(const glm::vec3& acc) {
    acceleration = acc;
}

void RigidBody::setMass(float m) {
    mass = m;
}

void RigidBody::setIsStatic(bool static_) {
    isStatic = static_;
}

void RigidBody::addForce(const glm::vec3& f) {
    force += f;
}

void RigidBody::clearForces() {
    force = glm::vec3(0);
}

Collider* RigidBody::getCollider() const {
    return collider;
}

void RigidBody::setCollider(Collider* col) {
    if (collider) {
        delete collider;
    }
    collider = col;
    if (collider) {
        collider->setPosition(position);
    }
}

void RigidBody::update(float deltaTime) {
    if (isStatic) return;
    
    // 计算加速度
    acceleration = force / mass;
    
    // 更新速度
    velocity += acceleration * deltaTime;
    
    // 应用摩擦力
    velocity *= friction;
    
    // 更新位置
    position += velocity * deltaTime;
    
    // 更新碰撞器位置
    if (collider) {
        collider->setPosition(position);
    }
    
    // 清除力
    clearForces();
}

PhysicsEngine::PhysicsEngine(float gravity, float airResistance) 
    : gravity(gravity), airResistance(airResistance) {
}

PhysicsEngine::~PhysicsEngine() {
    for (RigidBody* body : rigidBodies) {
        delete body;
    }
}

void PhysicsEngine::addRigidBody(RigidBody* body) {
    rigidBodies.push_back(body);
}

void PhysicsEngine::removeRigidBody(RigidBody* body) {
    auto it = std::find(rigidBodies.begin(), rigidBodies.end(), body);
    if (it != rigidBodies.end()) {
        delete *it;
        rigidBodies.erase(it);
    }
}

void PhysicsEngine::resolveCollisions() {
    // 简化的碰撞 resolution
    for (size_t i = 0; i < rigidBodies.size(); ++i) {
        RigidBody* body1 = rigidBodies[i];
        if (body1->getIsStatic()) continue;
        
        for (size_t j = i + 1; j < rigidBodies.size(); ++j) {
            RigidBody* body2 = rigidBodies[j];
            if (body2->getIsStatic()) continue;
            
            if (body1->getCollider() && body2->getCollider()) {
                if (body1->getCollider()->intersects(*body2->getCollider())) {
                    // 简单的碰撞响应
                    glm::vec3 normal = glm::normalize(body1->getPosition() - body2->getPosition());
                    float depth = 0.5f * (body1->getCollider()->getSize().x + body2->getCollider()->getSize().x) - glm::distance(body1->getPosition(), body2->getPosition());
                    
                    if (depth > 0) {
                        // 分离物体
                        glm::vec3 separation = normal * depth;
                        body1->setPosition(body1->getPosition() + separation * 0.5f);
                        body2->setPosition(body2->getPosition() - separation * 0.5f);
                        
                        // 交换速度
                        glm::vec3 temp = body1->getVelocity();
                        body1->setVelocity(body2->getVelocity() * 0.8f);
                        body2->setVelocity(temp * 0.8f);
                    }
                }
            }
        }
    }
}

void PhysicsEngine::broadPhaseCollisionDetection() {
    // 简化的宽相碰撞检测
    dirtyBodies.clear();
    for (size_t i = 0; i < rigidBodies.size(); ++i) {
        if (!rigidBodies[i]->getIsStatic()) {
            dirtyBodies.insert(i);
        }
    }
}

void PhysicsEngine::narrowPhaseCollisionDetection() {
    // 简化的窄相碰撞检测
    for (size_t i : dirtyBodies) {
        for (size_t j = 0; j < rigidBodies.size(); ++j) {
            if (i != j) {
                RigidBody* body1 = rigidBodies[i];
                RigidBody* body2 = rigidBodies[j];
                
                if (body1->getCollider() && body2->getCollider()) {
                    if (body1->getCollider()->intersects(*body2->getCollider())) {
                        // 处理碰撞
                    }
                }
            }
        }
    }
}

void PhysicsEngine::update(float deltaTime) {
    // 应用重力
    for (RigidBody* body : rigidBodies) {
        if (!body->getIsStatic()) {
            body->addForce(glm::vec3(0, -gravity * body->getMass(), 0));
        }
    }
    
    // 更新刚体
    for (RigidBody* body : rigidBodies) {
        body->update(deltaTime);
    }
    
    // 碰撞检测和响应
    broadPhaseCollisionDetection();
    narrowPhaseCollisionDetection();
    resolveCollisions();
}

void PhysicsEngine::setGravity(float g) {
    gravity = g;
}

float PhysicsEngine::getGravity() const {
    return gravity;
}

void PhysicsEngine::setAirResistance(float ar) {
    airResistance = ar;
}

float PhysicsEngine::getAirResistance() const {
    return airResistance;
}

const std::vector<RigidBody*>& PhysicsEngine::getRigidBodies() const {
    return rigidBodies;
}

} // namespace physics
} // namespace nve