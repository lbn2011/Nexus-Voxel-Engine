#pragma once

#include "core/Types.hpp"
#include "core/MemoryPool.hpp"
#include "world/ChunkSection.hpp"
#include <vector>
#include <glm/glm.hpp>

namespace nve::renderer {

struct BlockVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
    glm::vec3 color;

    BlockVertex() = default;
    BlockVertex(const glm::vec3& pos, const glm::vec3& norm, const glm::vec2& texCoord, const glm::vec3& col)
        : position(pos), normal(norm), uv(texCoord), color(col) {}
};

struct ChunkMesh {
    std::vector<BlockVertex> vertices;
    std::vector<u32> indices;
    bool isEmpty = true;

    void clear() {
        vertices.clear();
        indices.clear();
        isEmpty = true;
    }
};

enum class BlockFace {
    PositiveX = 0,
    NegativeX = 1,
    PositiveY = 2,
    NegativeY = 3,
    PositiveZ = 4,
    NegativeZ = 5
};

class ChunkMeshBuilder {
public:
    ChunkMeshBuilder() = default;
    ~ChunkMeshBuilder() = default;

    ChunkMesh buildMesh(const world::ChunkSection& section);

private:
    void addFace(ChunkMesh& mesh, u8 x, u8 y, u8 z, BlockFace face, const glm::vec3& color);
    
    static constexpr glm::vec3 FACE_NORMALS[6] = {
        glm::vec3(1.0f, 0.0f, 0.0f),
        glm::vec3(-1.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        glm::vec3(0.0f, -1.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, 1.0f),
        glm::vec3(0.0f, 0.0f, -1.0f)
    };

    static constexpr glm::vec3 FACE_OFFSETS[6] = {
        glm::vec3(1.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, 1.0f),
        glm::vec3(0.0f, 0.0f, 0.0f)
    };
};

} // namespace nve::renderer
