#include "physics/PhysicsEngine.hpp"
#include "core/LogManager.hpp"

namespace nve {

namespace physics {

/**
 * @brief Collider 构造函数
 * @param position 碰撞器位置
 * @param size 碰撞器大小
 * @param rotation 碰撞器旋转
 */
Collider::Collider(const glm::vec3& position, const glm::vec3& size, const glm::vec3& rotation) 
    : position(position), size(size), rotation(rotation) {
}

/**
 * @brief 获取碰撞器位置
 * @return 位置
 */
const glm::vec3& Collider::getPosition() const {
    return position;
}

/**
 * @brief 获取碰撞器大小
 * @return 大小
 */
const glm::vec3& Collider::getSize() const {
    return size;
}

/**
 * @brief 获取碰撞器旋转
 * @return 旋转
 */
const glm::vec3& Collider::getRotation() const {
    return rotation;
}

/**
 * @brief 设置碰撞器位置
 * @param pos 新位置
 */
void Collider::setPosition(const glm::vec3& pos) {
    position = pos;
}

/**
 * @brief 设置碰撞器大小
 * @param s 新大小
 */
void Collider::setSize(const glm::vec3& s) {
    size = s;
}

/**
 * @brief 设置碰撞器旋转
 * @param rot 新旋转
 */
void Collider::setRotation(const glm::vec3& rot) {
    rotation = rot;
}

/**
 * @brief 检查是否与另一个碰撞器相交
 * @param other 另一个碰撞器
 * @return 是否相交
 */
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

/**
 * @brief 检查是否包含某个点
 * @param point 点坐标
 * @return 是否包含
 */
bool Collider::contains(const glm::vec3& point) const {
    glm::vec3 min = position - size / 2.0f;
    glm::vec3 max = position + size / 2.0f;
    
    return point.x >= min.x && point.x <= max.x &&
           point.y >= min.y && point.y <= max.y &&
           point.z >= min.z && point.z <= max.z;
}

/**
 * @brief RigidBody 构造函数
 * @param position 刚体位置
 * @param mass 刚体质量
 * @param isStatic 是否为静态物体
 */
RigidBody::RigidBody(const glm::vec3& position, float mass, bool isStatic) 
    : position(position), velocity(0), acceleration(0), force(0),
      mass(mass), friction(0.99f), isStatic(isStatic), collider(nullptr) {
}

/**
 * @brief RigidBody 析构函数
 */
RigidBody::~RigidBody() {
    if (collider) {
        delete collider;
    }
}

/**
 * @brief 获取刚体位置
 * @return 位置
 */
const glm::vec3& RigidBody::getPosition() const {
    return position;
}

/**
 * @brief 获取刚体速度
 * @return 速度
 */
const glm::vec3& RigidBody::getVelocity() const {
    return velocity;
}

/**
 * @brief 获取刚体加速度
 * @return 加速度
 */
const glm::vec3& RigidBody::getAcceleration() const {
    return acceleration;
}

/**
 * @brief 获取刚体质量
 * @return 质量
 */
float RigidBody::getMass() const {
    return mass;
}

/**
 * @brief 获取是否为静态物体
 * @return 是否为静态物体
 */
bool RigidBody::getIsStatic() const {
    return isStatic;
}

/**
 * @brief 设置刚体位置
 * @param pos 新位置
 */
void RigidBody::setPosition(const glm::vec3& pos) {
    position = pos;
    if (collider) {
        collider->setPosition(pos);
    }
}

/**
 * @brief 设置刚体速度
 * @param vel 新速度
 */
void RigidBody::setVelocity(const glm::vec3& vel) {
    velocity = vel;
}

/**
 * @brief 设置刚体加速度
 * @param acc 新加速度
 */
void RigidBody::setAcceleration(const glm::vec3& acc) {
    acceleration = acc;
}

/**
 * @brief 设置刚体质量
 * @param m 新质量
 */
void RigidBody::setMass(float m) {
    mass = m;
}

/**
 * @brief 设置是否为静态物体
 * @param static_ 是否为静态物体
 */
void RigidBody::setIsStatic(bool static_) {
    isStatic = static_;
}

/**
 * @brief 向刚体添加力
 * @param f 力向量
 */
void RigidBody::addForce(const glm::vec3& f) {
    force += f;
}

/**
 * @brief 清除刚体上的所有力
 */
void RigidBody::clearForces() {
    force = glm::vec3(0);
}

/**
 * @brief 获取刚体的碰撞器
 * @return 碰撞器指针
 */
Collider* RigidBody::getCollider() const {
    return collider;
}

/**
 * @brief 设置刚体的碰撞器
 * @param col 新碰撞器
 */
void RigidBody::setCollider(Collider* col) {
    if (collider) {
        delete collider;
    }
    collider = col;
    if (collider) {
        collider->setPosition(position);
    }
}

/**
 * @brief 更新刚体状态
 * @param deltaTime 时间步长
 */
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

/**
 * @brief PhysicsEngine 构造函数
 * @param gravity 重力加速度
 * @param airResistance 空气阻力
 */
PhysicsEngine::PhysicsEngine(float gravity, float airResistance) 
    : gravity(gravity), airResistance(airResistance) {
}

/**
 * @brief PhysicsEngine 析构函数
 */
PhysicsEngine::~PhysicsEngine() {
    for (RigidBody* body : rigidBodies) {
        delete body;
    }
}

/**
 * @brief 添加刚体到物理引擎
 * @param body 刚体指针
 */
void PhysicsEngine::addRigidBody(RigidBody* body) {
    rigidBodies.push_back(body);
}

/**
 * @brief 从物理引擎移除刚体
 * @param body 刚体指针
 */
void PhysicsEngine::removeRigidBody(RigidBody* body) {
    auto it = std::find(rigidBodies.begin(), rigidBodies.end(), body);
    if (it != rigidBodies.end()) {
        delete *it;
        rigidBodies.erase(it);
    }
}

/**
 * @brief 解决碰撞
 */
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

/**
 * @brief 宽相碰撞检测
 */
void PhysicsEngine::broadPhaseCollisionDetection() {
    // 简化的宽相碰撞检测
    dirtyBodies.clear();
    for (size_t i = 0; i < rigidBodies.size(); ++i) {
        if (!rigidBodies[i]->getIsStatic()) {
            dirtyBodies.insert(i);
        }
    }
}

/**
 * @brief 窄相碰撞检测
 */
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

/**
 * @brief 更新物理引擎
 * @param deltaTime 时间步长
 */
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

/**
 * @brief 设置重力加速度
 * @param g 重力加速度
 */
void PhysicsEngine::setGravity(float g) {
    gravity = g;
}

/**
 * @brief 获取重力加速度
 * @return 重力加速度
 */
float PhysicsEngine::getGravity() const {
    return gravity;
}

/**
 * @brief 设置空气阻力
 * @param ar 空气阻力
 */
void PhysicsEngine::setAirResistance(float ar) {
    airResistance = ar;
}

/**
 * @brief 获取空气阻力
 * @return 空气阻力
 */
float PhysicsEngine::getAirResistance() const {
    return airResistance;
}

/**
 * @brief 获取所有刚体
 * @return 刚体列表
 */
const std::vector<RigidBody*>& PhysicsEngine::getRigidBodies() const {
    return rigidBodies;
}

} // namespace physics
} // namespace nve