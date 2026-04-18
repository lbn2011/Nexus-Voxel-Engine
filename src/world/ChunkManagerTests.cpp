#include "world/ChunkManager.hpp"
#include "world/World.hpp"
#include "world/WorldGenerator.hpp"
#include "renderer/ChunkMeshBuilder.hpp"
#include "core/LogManager.hpp"
#include "core/IntrusivePtr.hpp"
#include <gtest/gtest.h>

namespace nve {
namespace world {
namespace tests {

class ChunkManagerTests : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize LogManager for testing
        LogManager::getInstance().initialize("ChunkManagerTests");
        
        // Create test objects
        world_ = std::make_unique<World>();
        worldGenerator_ = std::make_unique<WorldGenerator>();
        meshBuilder_ = std::make_unique<renderer::ChunkMeshBuilder>();
        chunkManager_ = std::make_unique<ChunkManager>(*world_, *worldGenerator_, *meshBuilder_);
    }
    
    void TearDown() override {
        // Cleanup
        chunkManager_.reset();
        meshBuilder_.reset();
        worldGenerator_.reset();
        world_.reset();
        
        LogManager::getInstance().shutdown();
    }
    
    std::unique_ptr<World> world_;
    std::unique_ptr<WorldGenerator> worldGenerator_;
    std::unique_ptr<renderer::ChunkMeshBuilder> meshBuilder_;
    std::unique_ptr<ChunkManager> chunkManager_;
};

TEST_F(ChunkManagerTests, TestChunkLoading) {
    // Test loading a chunk
    auto result = world_->loadChunk(0, 0);
    EXPECT_TRUE(result.has_value());
    EXPECT_TRUE(result.value() != nullptr);
    
    // Test getting the loaded chunk
    auto chunk = world_->getChunk(0, 0);
    EXPECT_TRUE(chunk != nullptr);
}

TEST_F(ChunkManagerTests, TestChunkUnloading) {
    // Load a chunk
    world_->loadChunk(0, 0);
    EXPECT_TRUE(world_->getChunk(0, 0) != nullptr);
    
    // Unload the chunk
    world_->unloadChunk(0, 0);
    EXPECT_TRUE(world_->getChunk(0, 0) == nullptr);
}

TEST_F(ChunkManagerTests, TestOutOfBoundsChunkAccess) {
    // Test getting a non-existent chunk
    auto chunk = world_->getChunk(999999, 999999);
    EXPECT_TRUE(chunk == nullptr);
}

TEST_F(ChunkManagerTests, TestChunkSectionBoundsChecking) {
    // Load a chunk
    auto result = world_->loadChunk(0, 0);
    ASSERT_TRUE(result.has_value());
    auto chunk = result.value();
    
    // Test getting a valid section
    ChunkSection* section = chunk->getSection(0);
    EXPECT_NE(section, nullptr);
    
    // Test getting an invalid section
    section = chunk->getSection(100); // Should be out of bounds
    EXPECT_EQ(section, nullptr);
}

TEST_F(ChunkManagerTests, TestBlockIdAccess) {
    // Load a chunk
    auto result = world_->loadChunk(0, 0);
    ASSERT_TRUE(result.has_value());
    auto chunk = result.value();
    
    // Test setting and getting a block ID
    chunk->setBlockId(0, 0, 0, 1); // Set block ID 1 at (0, 0, 0)
    EXPECT_EQ(chunk->getBlockId(0, 0, 0), 1);
    
    // Test out-of-bounds block access
    EXPECT_EQ(chunk->getBlockId(-1, 0, 0), 0); // Should return air
    EXPECT_EQ(chunk->getBlockId(0, -1, 0), 0); // Should return air
    EXPECT_EQ(chunk->getBlockId(0, 0, -1), 0); // Should return air
    EXPECT_EQ(chunk->getBlockId(16, 0, 0), 0); // Should return air
    EXPECT_EQ(chunk->getBlockId(0, 256, 0), 0); // Should return air
    EXPECT_EQ(chunk->getBlockId(0, 0, 16), 0); // Should return air
}

TEST_F(ChunkManagerTests, TestChunkManagerInitialization) {
    // Test initializing the ChunkManager
    chunkManager_->initialize();
    EXPECT_GE(chunkManager_->getViewDistance(), 0);
}

TEST_F(ChunkManagerTests, TestChunkManagerUpdate) {
    // Initialize the ChunkManager
    chunkManager_->initialize();
    
    // Test updating with a player position
    glm::vec3 playerPosition(0.0f, 0.0f, 0.0f);
    chunkManager_->update(playerPosition);
    
    // Test that chunks are loaded around the player
    EXPECT_GT(chunkManager_->getLoadedChunksCount(), 0);
}

TEST_F(ChunkManagerTests, TestChunkManagerCleanup) {
    // Initialize the ChunkManager
    chunkManager_->initialize();
    
    // Test cleanup (we'll pass a null RHI since we're not actually rendering)
    // Note: In a real test, we would pass a mock RHI
    chunkManager_->cleanup(*reinterpret_cast<nve::rhi::IRHI*>(nullptr));
}

} // namespace tests
} // namespace world
} // namespace nve

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
