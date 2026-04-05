#include "renderer/ChunkMeshBuilder.hpp"
#include "core/LogManager.hpp"

namespace nve::renderer {

/**
 * @brief 构建区块网格
 * @param section 区块
 * @return 区块网格
 */
ChunkMesh ChunkMeshBuilder::buildMesh(const world::ChunkSection& section) {
    ChunkMesh mesh;
    
    u32 blockCounts[256] = {0};
    
    // 预分配内存，减少内存分配次数
    mesh.vertices.reserve(1024); // 预分配足够的顶点空间
    mesh.indices.reserve(1536);  // 预分配足够的索引空间
    
    for (u8 y = 0; y < world::ChunkSection::SIZE_Y; y++) {
        for (u8 z = 0; z < world::ChunkSection::SIZE_Z; z++) {
            for (u8 x = 0; x < world::ChunkSection::SIZE_X; x++) {
                u8 blockId = section.getBlockId(x, y, z);
                blockCounts[blockId]++;
                
                if (blockId == 0) {
                    continue;
                }
                
                glm::vec3 color = glm::vec3(0.0f);
                switch (blockId) {
                    case 1: color = glm::vec3(0.5f, 0.35f, 0.2f); break;  // dirt
                    case 2: color = glm::vec3(0.2f, 0.7f, 0.2f); break;  // grass
                    case 3: color = glm::vec3(0.6f, 0.6f, 0.6f); break;  // stone
                    case 4: color = glm::vec3(0.9f, 0.85f, 0.6f); break;  // sand
                    default: 
                        color = glm::vec3(1.0f, 0.0f, 1.0f); 
                        NVE_RENDER_WARN("Unknown block ID: {}", blockId);
                        break;  // unknown (magenta)
                }
                
                if (x == world::ChunkSection::SIZE_X - 1 || section.getBlockId(x + 1, y, z) == 0) {
                    addFace(mesh, x, y, z, BlockFace::PositiveX, color);
                }
                if (x == 0 || section.getBlockId(x - 1, y, z) == 0) {
                    addFace(mesh, x, y, z, BlockFace::NegativeX, color);
                }
                if (y == world::ChunkSection::SIZE_Y - 1 || section.getBlockId(x, y + 1, z) == 0) {
                    addFace(mesh, x, y, z, BlockFace::PositiveY, color);
                }
                if (y == 0 || section.getBlockId(x, y - 1, z) == 0) {
                    addFace(mesh, x, y, z, BlockFace::NegativeY, color);
                }
                if (z == world::ChunkSection::SIZE_Z - 1 || section.getBlockId(x, y, z + 1) == 0) {
                    addFace(mesh, x, y, z, BlockFace::PositiveZ, color);
                }
                if (z == 0 || section.getBlockId(x, y, z - 1) == 0) {
                    addFace(mesh, x, y, z, BlockFace::NegativeZ, color);
                }
            }
        }
    }
    
    // 只在非空网格时输出日志，减少日志量
    if (!mesh.vertices.empty()) {
        NVE_RENDER_DEBUG("Block counts: air={}, dirt={}, grass={}, stone={}, sand={}", 
            blockCounts[0], blockCounts[1], blockCounts[2], blockCounts[3], blockCounts[4]);
    }
    
    mesh.isEmpty = mesh.vertices.empty();
    return mesh;
}

/**
 * @brief 添加面到网格
 * @param mesh 网格
 * @param x X 坐标
 * @param y Y 坐标
 * @param z Z 坐标
 * @param face 面
 * @param color 颜色
 */
void ChunkMeshBuilder::addFace(ChunkMesh& mesh, u8 x, u8 y, u8 z, BlockFace face, const glm::vec3& color) {
    u32 startIndex = static_cast<u32>(mesh.vertices.size());
    
    glm::vec3 basePos(x, y, z);
    glm::vec3 normal = FACE_NORMALS[static_cast<u32>(face)];
    glm::vec3 offset = FACE_OFFSETS[static_cast<u32>(face)];
    
    glm::vec3 positions[4];
    glm::vec2 uvs[4];
    
    switch (face) {
        case BlockFace::PositiveX:
            positions[0] = basePos + glm::vec3(1.0f, 0.0f, 0.0f);
            positions[1] = basePos + glm::vec3(1.0f, 0.0f, 1.0f);
            positions[2] = basePos + glm::vec3(1.0f, 1.0f, 1.0f);
            positions[3] = basePos + glm::vec3(1.0f, 1.0f, 0.0f);
            uvs[0] = glm::vec2(0.0f, 0.0f);
            uvs[1] = glm::vec2(1.0f, 0.0f);
            uvs[2] = glm::vec2(1.0f, 1.0f);
            uvs[3] = glm::vec2(0.0f, 1.0f);
            break;
        case BlockFace::NegativeX:
            positions[0] = basePos + glm::vec3(0.0f, 0.0f, 1.0f);
            positions[1] = basePos + glm::vec3(0.0f, 0.0f, 0.0f);
            positions[2] = basePos + glm::vec3(0.0f, 1.0f, 0.0f);
            positions[3] = basePos + glm::vec3(0.0f, 1.0f, 1.0f);
            uvs[0] = glm::vec2(0.0f, 0.0f);
            uvs[1] = glm::vec2(1.0f, 0.0f);
            uvs[2] = glm::vec2(1.0f, 1.0f);
            uvs[3] = glm::vec2(0.0f, 1.0f);
            break;
        case BlockFace::PositiveY:
            positions[0] = basePos + glm::vec3(0.0f, 1.0f, 0.0f);
            positions[1] = basePos + glm::vec3(1.0f, 1.0f, 0.0f);
            positions[2] = basePos + glm::vec3(1.0f, 1.0f, 1.0f);
            positions[3] = basePos + glm::vec3(0.0f, 1.0f, 1.0f);
            uvs[0] = glm::vec2(0.0f, 0.0f);
            uvs[1] = glm::vec2(1.0f, 0.0f);
            uvs[2] = glm::vec2(1.0f, 1.0f);
            uvs[3] = glm::vec2(0.0f, 1.0f);
            break;
        case BlockFace::NegativeY:
            positions[0] = basePos + glm::vec3(0.0f, 0.0f, 1.0f);
            positions[1] = basePos + glm::vec3(1.0f, 0.0f, 1.0f);
            positions[2] = basePos + glm::vec3(1.0f, 0.0f, 0.0f);
            positions[3] = basePos + glm::vec3(0.0f, 0.0f, 0.0f);
            uvs[0] = glm::vec2(0.0f, 0.0f);
            uvs[1] = glm::vec2(1.0f, 0.0f);
            uvs[2] = glm::vec2(1.0f, 1.0f);
            uvs[3] = glm::vec2(0.0f, 1.0f);
            break;
        case BlockFace::PositiveZ:
            positions[0] = basePos + glm::vec3(1.0f, 0.0f, 1.0f);
            positions[1] = basePos + glm::vec3(0.0f, 0.0f, 1.0f);
            positions[2] = basePos + glm::vec3(0.0f, 1.0f, 1.0f);
            positions[3] = basePos + glm::vec3(1.0f, 1.0f, 1.0f);
            uvs[0] = glm::vec2(0.0f, 0.0f);
            uvs[1] = glm::vec2(1.0f, 0.0f);
            uvs[2] = glm::vec2(1.0f, 1.0f);
            uvs[3] = glm::vec2(0.0f, 1.0f);
            break;
        case BlockFace::NegativeZ:
            positions[0] = basePos + glm::vec3(0.0f, 0.0f, 0.0f);
            positions[1] = basePos + glm::vec3(1.0f, 0.0f, 0.0f);
            positions[2] = basePos + glm::vec3(1.0f, 1.0f, 0.0f);
            positions[3] = basePos + glm::vec3(0.0f, 1.0f, 0.0f);
            uvs[0] = glm::vec2(0.0f, 0.0f);
            uvs[1] = glm::vec2(1.0f, 0.0f);
            uvs[2] = glm::vec2(1.0f, 1.0f);
            uvs[3] = glm::vec2(0.0f, 1.0f);
            break;
    }
    
    for (int i = 0; i < 4; i++) {
        mesh.vertices.emplace_back(positions[i], normal, uvs[i], color);
    }
    
    mesh.indices.push_back(startIndex);
    mesh.indices.push_back(startIndex + 1);
    mesh.indices.push_back(startIndex + 2);
    mesh.indices.push_back(startIndex);
    mesh.indices.push_back(startIndex + 2);
    mesh.indices.push_back(startIndex + 3);
}

} // namespace nve::renderer
