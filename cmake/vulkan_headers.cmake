# API declarations only. The Vulkan loader remains a runtime dependency.
include(FetchContent)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# Keep the former vendored API version. The complete upstream archive retains
# LICENSE.md and LICENSES beside the downloaded headers in the build tree.
# Fetch only: upstream's project requires a newer CMake and enables C/C++
# module/install machinery that this header-only dependency does not need.
FetchContent_Declare(rockport_vulkan_headers
    URL https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v1.4.341.tar.gz
    URL_HASH SHA256=8876aad926b2e72bdefddc34885472d5332e2d20aa3ed57313466f0bc982cf3f
    SOURCE_SUBDIR include
)
FetchContent_MakeAvailable(rockport_vulkan_headers)

add_library(rockport_vulkan_headers INTERFACE)
add_library(Vulkan::Headers ALIAS rockport_vulkan_headers)
target_include_directories(rockport_vulkan_headers SYSTEM INTERFACE
    "${rockport_vulkan_headers_SOURCE_DIR}/include"
)
