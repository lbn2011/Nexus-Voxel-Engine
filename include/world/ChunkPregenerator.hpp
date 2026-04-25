#pragma once

#include "core/Types.hpp"
#include "world/World.hpp"
#include "core/TaskSystem.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <queue>
#include <unordered_set>

namespace nve {

namespace world {

class ChunkPregenerator {
private:
    struct ChunkPos {
        int x, z;
        
        ChunkPos() : x(0), z(0) {
        }
        
        ChunkPos(int x, int z) : x(x), z(z) {
        }
        
        bool operator==(const ChunkPos& other) const {
            return x == other.x && z == other.z;
        }
    };
    
    struct ChunkPosHash {
        size_t operator()(const ChunkPos& pos) const {
            size_t hash = 0;
            hash = hash * 31 + pos.x;
            hash = hash * 31 + pos.z;
            return hash;
        }
    };
    
    World* world;
    TaskSystem* taskSystem;
    
    std::queue<ChunkPos> generationQueue;
    std::unordered_set<ChunkPos, ChunkPosHash> generatedChunks;
    
    int radius;
    int currentRadius;
    int currentX, currentZ;
    int direction;
    int steps;
    int stepCount;
    
    bool running;
    std::mutex queueMutex;
    
    // 内部状态结构
    struct InternalState;
    std::unique_ptr<InternalState> state;
    
    void generateSpiralPattern();
    void generateChunk(const ChunkPos& pos);
    
public:
    ChunkPregenerator(World* world, TaskSystem* taskSystem);
    ~ChunkPregenerator();
    
    void start(int radius, const glm::ivec2& center);
    void stop();
    
    bool isRunning() const;
    int getProgress() const;
    int getTotalChunks() const;
    float getProgressPercent() const;
    
    bool waitForCompletion(int timeoutMs = 0);
    
    void update();
};

} // namespace world
} // namespace nve