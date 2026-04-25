# CMakeList.txt: Nexus Voxel Engine 的 CMake 项目
cmake_minimum_required (VERSION 3.28)

set(CMAKE_MSVC_EXTERNAL_HEADERS OFF)

project(NexusVoxelEngine VERSION 1.0.0 LANGUAGES CXX)

# 设置 C++ 标准为 C++23
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_INCLUDE_DIRECTORIES_PROJECT_BEFORE_EXTERN ON)

# 如果支持，请为 MSVC 编译器启用热重载
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

# 配置 vcpkg 工具链（如果使用 vcpkg）
# 工具链文件路径应该通过 CMAKE_TOOLCHAIN_FILE 环境变量或命令行参数传入
# 例如: cmake -DCMAKE_TOOLCHAIN_FILE=[path/to/vcpkg]/scripts/buildsystems/vcpkg.cmake
if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
    message(STATUS "Using vcpkg from VCPKG_ROOT: ${CMAKE_TOOLCHAIN_FILE}")
elseif(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    # 尝试自动检测 vcpkg 工具链文件
    if(WIN32)
        set(DEFAULT_VCPKG_ROOT "C:/vcpkg")
    elseif(UNIX AND NOT APPLE)
        set(DEFAULT_VCPKG_ROOT "${HOME}/vcpkg")
    elseif(APPLE)
        set(DEFAULT_VCPKG_ROOT "${HOME}/vcpkg")
    endif()
    
    if(EXISTS "${DEFAULT_VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
        set(CMAKE_TOOLCHAIN_FILE "${DEFAULT_VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
        message(STATUS "Using vcpkg from default location: ${CMAKE_TOOLCHAIN_FILE}")
    else()
        message(WARNING "vcpkg toolchain file not found. Please set CMAKE_TOOLCHAIN_FILE or VCPKG_ROOT environment variable.")
    endif()
endif()

# 设置 vcpkg 目标三元组（如果未设置）
if(NOT DEFINED VCPKG_TARGET_TRIPLET)
    if(WIN32)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(VCPKG_TARGET_TRIPLET "x64-windows")
        else()
            set(VCPKG_TARGET_TRIPLET "x86-windows")
        endif()
    elseif(UNIX AND NOT APPLE)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(VCPKG_TARGET_TRIPLET "x64-linux")
        else()
            set(VCPKG_TARGET_TRIPLET "x86-linux")
        endif()
    elseif(APPLE)
        set(VCPKG_TARGET_TRIPLET "x64-osx")
    endif()
    message(STATUS "Using vcpkg target triplet: ${VCPKG_TARGET_TRIPLET}")
endif()

# 查找所有依赖库
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(toml11 CONFIG REQUIRED)
find_package(cereal CONFIG REQUIRED)
find_package(msgpack-cxx CONFIG REQUIRED)
# find_package(Vulkan REQUIRED)
# find_package(vk-bootstrap CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_path(MINIAUDIO_INCLUDE_DIRS "miniaudio.h")

# 设置 vcpkg 包含目录
set(VCPKG_INCLUDE_DIR "${CMAKE_BINARY_DIR}/vcpkg_installed/${VCPKG_TARGET_TRIPLET}/include")
message(STATUS "Using vcpkg include directory: ${VCPKG_INCLUDE_DIR}")

# 启用 GLM 实验特性
add_compile_definitions(GLM_ENABLE_EXPERIMENTAL)

set(FASTNOISE2_ROOT "${CMAKE_SOURCE_DIR}/third_party/FastNoise2/FastNoise2")
set(FASTNOISE2_INCLUDE_DIR "${FASTNOISE2_ROOT}/include")

# 源文件列表
set(SOURCES
    "src/main.cpp"
    "src/core/LogManager.cpp"
    "src/core/TaskSystem.cpp"
    "src/core/ConfigManager.cpp"
    "src/core/ChunkPool.cpp"
    "src/core/MemoryOptimizer.cpp"
    "src/core/Platform.cpp"
    "src/core/SWMRNibbleArray.cpp"
    "src/rhi/OpenGLRHI.cpp"
    "src/world/ChunkSection.cpp"
    "src/world/Chunk.cpp"
    "src/world/World.cpp"
    "src/world/WorldGenerator.cpp"
    "src/world/ChunkManager.cpp"
    "src/world/ChunkPregenerator.cpp"
    "src/world/StarLightEngine.cpp"
    "src/ecs/Entity.cpp"
    "src/input/InputManager.cpp"
    "src/game/CameraSystem.cpp"
    "src/game/BlockInteraction.cpp"
    "src/renderer/ChunkMeshBuilder.cpp"
    "src/renderer/FrustumCulling.cpp"
    "src/renderer/RenderManager.cpp"
    "src/renderer/EntityCulling.cpp"
    "src/renderer/HiZBuffer.cpp"
    "src/renderer/LODSystem.cpp"
    "src/renderer/OcclusionCulling.cpp"
    "src/physics/AABB.cpp"
    "src/physics/DiscreteVoxelShape.cpp"
    "src/physics/VoxelShape.cpp"
    "src/physics/BlockShapeRegistry.cpp"
    "src/physics/PhysicsEngine.cpp"
)

# 头文件列表
set(HEADERS
    "include/core/LogManager.hpp"
    "include/core/Types.hpp"
    "include/core/TaskSystem.hpp"
    "include/core/Registry.hpp"
    "include/core/Utilities.hpp"
    "include/core/ConfigManager.hpp"
    "include/core/IntrusivePtr.hpp"
    "include/core/ChunkPool.hpp"
    "include/core/FastMap.hpp"
    "include/core/FastMap.inl"
    "include/core/MemoryOptimizer.hpp"
    "include/core/MemoryPool.hpp"
    "include/core/Platform.hpp"
    "include/core/SWMRNibbleArray.hpp"
    "include/rhi/IRHI.hpp"
    "include/rhi/OpenGLRHI.hpp"
    "include/world/ChunkSection.hpp"
    "include/world/Chunk.hpp"
    "include/world/World.hpp"
    "include/world/WorldGenerator.hpp"
    "include/world/ChunkManager.hpp"
    "include/world/ChunkPregenerator.hpp"
    "include/world/StarLightEngine.hpp"
    "include/ecs/Entity.hpp"
    "include/ecs/Component.hpp"
    "include/ecs/System.hpp"
    "include/ecs/Components.hpp"
    "include/input/InputManager.hpp"
    "include/game/CameraSystem.hpp"
    "include/game/BlockInteraction.hpp"
    "include/renderer/ChunkMeshBuilder.hpp"
    "include/renderer/FrustumCulling.hpp"
    "include/renderer/RenderManager.hpp"
    "include/renderer/EntityCulling.hpp"
    "include/renderer/HiZBuffer.hpp"
    "include/renderer/LODSystem.hpp"
    "include/renderer/OcclusionCulling.hpp"
    "include/physics/AABB.hpp"
    "include/physics/DiscreteVoxelShape.hpp"
    "include/physics/VoxelShape.hpp"
    "include/physics/BlockShapeRegistry.hpp"
    "include/physics/PhysicsEngine.hpp"
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 设置包含目录
target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        # ${Vulkan_INCLUDE_DIRS}
        ${MINIAUDIO_INCLUDE_DIRS}
        ${FASTNOISE2_INCLUDE_DIR}
)

target_include_directories(${PROJECT_NAME}
    SYSTEM PRIVATE
        ${VCPKG_INCLUDE_DIR}
)

# 链接依赖库
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        glfw
        glm::glm
        imgui::imgui
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        toml11::toml11
        cereal::cereal
        msgpack-cxx
        # Vulkan::Vulkan
        # vk-bootstrap::vk-bootstrap
        glad::glad
        debug "${FASTNOISE2_ROOT}/lib/FastNoiseD.lib"
        optimized "${FASTNOISE2_ROOT}/lib/FastNoise.lib"
)

# 平台特定配置
if(WIN32)
    target_compile_definitions(${PROJECT_NAME} PRIVATE NVE_PLATFORM_WINDOWS)
    if(MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE /W4 /WX- /utf-8 /MP)
        target_compile_options(${PROJECT_NAME} PRIVATE "/I${VCPKG_INCLUDE_DIR}")
    endif()
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE NVE_PLATFORM_LINUX)
    # Linux 特定的优化选项
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
elseif(APPLE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE NVE_PLATFORM_MACOS)
    # macOS 特定的优化选项
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 配置优化选项
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE /O2 /GL)
        target_link_options(${PROJECT_NAME} PRIVATE /LTCG)
    else()
        target_compile_options(${PROJECT_NAME} PRIVATE -O3 -march=native)
    endif()
endif()

# 自动复制 FastNoise2 DLL 文件到输出目录
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "Copying FastNoise2 DLL..."
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FASTNOISE2_ROOT}/bin/$<IF:$<CONFIG:Debug>,FastNoiseD.dll,FastNoise.dll>"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
    COMMENT "Copying FastNoise2 DLL to output directory"
    VERBATIM
)

# 自动复制 FastNoise2 库文件到输出目录
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "Copying FastNoise2 library files..."
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FASTNOISE2_ROOT}/lib/$<IF:$<CONFIG:Debug>,FastNoiseD.lib,FastNoise.lib>"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
    COMMENT "Copying FastNoise2 library files to output directory"
    VERBATIM
)

# 自动复制 assets 目录到输出目录（更健壮的版本）
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "Copying assets directory..."
    COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets" 2>nul || true
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    COMMENT "Copying assets directory to output directory"
    VERBATIM
)

# 打印调试信息
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "Build complete! Output directory: $<TARGET_FILE_DIR:${PROJECT_NAME}>"
    VERBATIM
)

# 将项目设置为启动项目（Visual Studio）
if(MSVC)
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
endif()
