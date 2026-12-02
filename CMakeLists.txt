cmake_minimum_required(VERSION 3.16)
project(Cesichi VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # utile à VS Code (IntelliSense)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Type de build" FORCE)
endif()

# ----------------------------------------------------------------------------
# SFML 2.6 : on utilise celle du système si elle est installée, sinon CMake la
# télécharge et la compile tout seul (la 1re fois, ça prend 1 à 2 minutes).
# ----------------------------------------------------------------------------
find_package(SFML 2.6 COMPONENTS graphics window system QUIET)
if(NOT SFML_FOUND)
    message(STATUS "SFML 2.6 introuvable sur le système : téléchargement avec FetchContent...")
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)          # liaison statique : pas de DLL à copier
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG        2.6.2
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(SFML)
endif()

# ----------------------------------------------------------------------------
# Bibliothèque "cesichi_core" : tout le code SAUF main.cpp (réutilisée par les tests)
# ----------------------------------------------------------------------------
add_library(cesichi_core STATIC
    src/Game.cpp
    src/model/Need.cpp
    src/model/Creature.cpp
    src/model/StateResolver.cpp
    src/time/GameClock.cpp
    src/time/EvolutionManager.cpp
    src/actions/ActionController.cpp
    src/actions/RockPaperScissors.cpp
    src/actions/CatchGame.cpp
    src/actions/MemoryGame.cpp
    src/actions/EchoGame.cpp
    src/actions/MiniGameUI.cpp
    src/economy/Wallet.cpp
    src/shop/Catalog.cpp
    src/shop/Inventory.cpp
    src/shop/ActiveBoosts.cpp
    src/shop/Shop.cpp
    src/save/Settings.cpp
    src/save/SaveData.cpp
    src/save/SaveManager.cpp
    src/demo/DemoMode.cpp
    src/ui/Resources.cpp
    src/ui/DrawUtils.cpp
    src/ui/Animation.cpp
    src/ui/Button.cpp
    src/ui/NeedBar.cpp
    src/ui/CreatureView.cpp
    src/ui/Accessories.cpp
    src/ui/Menu.cpp
    src/ui/MenuScreens.cpp
    src/ui/ShopScreen.cpp
    src/ui/UI.cpp)
target_include_directories(cesichi_core PUBLIC src)
target_link_libraries(cesichi_core PUBLIC sfml-graphics sfml-window sfml-system)
# Chemin du dossier assets/ (repli si le jeu est lancé depuis un autre dossier)
target_compile_definitions(cesichi_core PUBLIC CESICHI_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")

if(MSVC)
    target_compile_options(cesichi_core PUBLIC /W4 /utf-8)     # /utf-8 : accents corrects dans le code
else()
    target_compile_options(cesichi_core PUBLIC -Wall -Wextra)
endif()

# ----------------------------------------------------------------------------
# Le jeu
# ----------------------------------------------------------------------------
add_executable(cesichi src/main.cpp)
target_link_libraries(cesichi PRIVATE cesichi_core)
if(MINGW)
    target_link_options(cesichi PRIVATE -static-libgcc -static-libstdc++)
endif()

# Copie assets/ à côté de l'exécutable (pour pouvoir le lancer d'un double-clic)
add_custom_command(TARGET cesichi POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:cesichi>/assets
    COMMENT "Copie du dossier assets")

# ----------------------------------------------------------------------------
# Tests de la logique (états, évolutions, mode démo, chifoumi...) : pas de fenêtre ouverte
# ----------------------------------------------------------------------------
enable_testing()
add_executable(cesichi_tests tests/test_logic.cpp)
target_link_libraries(cesichi_tests PRIVATE cesichi_core)
add_test(NAME logique COMMAND cesichi_tests)
