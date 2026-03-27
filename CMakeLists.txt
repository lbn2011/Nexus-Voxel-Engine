# CMakeList.txt: Nexus Voxel Engine 的 CMake 项目
cmake_minimum_required (VERSION 3.28)

# 项目名称和版本
project(NexusVoxelEngine VERSION 1.0.0 LANGUAGES CXX)

# 设置 C++ 标准为 C++23
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 如果支持，请为 MSVC 编译器启用热重载
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

# 配置 vcpkg 工具链（如果使用 vcpkg）
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND EXISTS "${CMAKE_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")
endif()

# 查找所有依赖库
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(toml11 CONFIG REQUIRED)
find_package(FastNoise2 CONFIG REQUIRED)
find_package(miniaudio CONFIG REQUIRED)
find_package(cereal CONFIG REQUIRED)
find_package(msgpack CONFIG REQUIRED)
find_package(Vulkan REQUIRED)

# 源文件列表
set(SOURCES
    "src/main.cpp"
    "src/core/LogManager.cpp"
)

# 头文件列表
set(HEADERS
    "include/core/LogManager.hpp"
    "include/core/Types.hpp"
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 设置包含目录
target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${Vulkan_INCLUDE_DIRS}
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
        FastNoise2
        miniaudio
        cereal::cereal
        msgpackc
        Vulkan::Vulkan
)

# 平台特定配置
if(WIN32)
    target_compile_definitions(${PROJECT_NAME} PRIVATE NVE_PLATFORM_WINDOWS)
    # Windows 特定的优化选项
    if(MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE /W4 /WX- /utf-8)
        # 启用多核编译
        target_compile_options(${PROJECT_NAME} PRIVATE /MP)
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

# 将项目设置为启动项目（Visual Studio）
if(MSVC)
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
endif()
