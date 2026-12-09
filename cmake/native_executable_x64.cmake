# The native application uses GCC's CRT and the game's native resource owners.
# It does not link the i686 layout scripts, imports or address-data objects.
if(WIN32)
    add_executable(rockport WIN32 src/platform/win32/launch_x64.cpp)
    add_library(rockport_game SHARED)
    add_dependencies(rockport rockport_game)
    target_link_options(rockport PRIVATE -static)
    target_link_libraries(rockport PRIVATE user32)
    target_compile_definitions(rockport_game PRIVATE NFS_GAME_DLL)
    set_target_properties(rockport_game PROPERTIES PREFIX "" OUTPUT_NAME rockport-game-x64)
    install(TARGETS rockport_game RUNTIME DESTINATION lib)
    set(nfs_game_target rockport_game)
else()
    add_executable(rockport)
    set_target_properties(rockport PROPERTIES INSTALL_RPATH "$ORIGIN/lib")
    set(nfs_game_target rockport)
endif()
target_sources(${nfs_game_target} PRIVATE
    src/app/main.cpp
    src/platform/startup_x64.cpp
    src/game/frontend/engine/native_frontend_session.cpp)
set_target_properties(rockport PROPERTIES OUTPUT_NAME rockport-x64)
target_include_directories(${nfs_game_target} PRIVATE src)
target_compile_options(${nfs_game_target} PRIVATE -Wall -Wextra -Werror=return-type)
target_link_libraries(${nfs_game_target} PRIVATE rockport_x64)
if(NOT WIN32)
    target_include_directories(rockport SYSTEM PRIVATE "${NFSMW_X64_SDL2_INCLUDE_DIR}")
endif()
install(TARGETS rockport RUNTIME DESTINATION .)
install(FILES
    "${CMAKE_SOURCE_DIR}/assets/race/quick-race-catalog.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/catchup-curves.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/career-intro.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/activity-resources.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/arrest-scenes.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/pursuit-cost-roles.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/roadblock-props.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/vehicle-light-flares.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/nis-start-audio.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/police-speech.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/cell-call-audio.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/player-sound.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/player-shift.txt"
    "${CMAKE_SOURCE_DIR}/assets/race/player-skid.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/boot-bundles.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/loading-tips.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/startup-movies.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/frontend-sounds.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/garage-scene.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/impound-stamps.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/post-pursuit-textures.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/race-world.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/safehouse-world-icon.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/skid-marks.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/race-environment.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/rear-view-mirror.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/sun-flare.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/pc-visual-treatment.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/visual-treatment-bindings.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/race-vehicle-bundles.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/driving-tuning.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/race-bundles.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/initial-cars.txt"
    "${CMAKE_SOURCE_DIR}/assets/frontend/random-ride-parts.txt"
    DESTINATION assets/manifests)
include("${CMAKE_SOURCE_DIR}/cmake/vulkan_recipe_seeds.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/gamepad_icons.cmake")
