cmake_minimum_required(VERSION 3.16)
project(Patata VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # pour l'autocomplétion de VS Code

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Type de build" FORCE)
endif()

option(PATATA_BUILD_GAME "Compiler le jeu (demande SFML 2.6). OFF : seulement le modèle et les tests" ON)
option(PATATA_BUILD_TESTS "Compiler les tests du modèle" ON)
option(PATATA_FETCH_SFML "Toujours télécharger SFML 2.6.2, même si une SFML est installée" OFF)

# Avertissements identiques pour toutes nos cibles
function(patata_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# Les fichiers .cpp sont trouvés tout seuls : un nouveau fichier dans src/model, src/screens... est compilé
# sans toucher à ce fichier (CONFIGURE_DEPENDS : CMake revérifie la liste à chaque compilation).

# ------------------------------------------------------------------------------------------------
# Le modèle et la sauvegarde : du C++ pur, sans SFML (utilisés par le jeu ET par les tests)
# ------------------------------------------------------------------------------------------------
file(GLOB model_sources CONFIGURE_DEPENDS src/model/*.cpp src/save/*.cpp)
add_library(patata_model STATIC ${model_sources})
target_include_directories(patata_model PUBLIC src)
patata_warnings(patata_model)

# ------------------------------------------------------------------------------------------------
# Le jeu (SFML 2.6 : celle du système si elle existe, sinon téléchargée et compilée une fois)
# ------------------------------------------------------------------------------------------------
if(PATATA_BUILD_GAME)
    set(sfml_components graphics window system)
    if(WIN32)
        list(APPEND sfml_components main)   # WinMain : pas de console noire au lancement
    endif()
    if(NOT PATATA_FETCH_SFML)
        find_package(SFML 2.6 COMPONENTS ${sfml_components} QUIET)
    endif()
    if(NOT SFML_FOUND)
        message(STATUS "SFML 2.6 introuvable : téléchargement de SFML 2.6.2 (1 à 2 minutes la première fois)")
        include(FetchContent)
        set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)   # liaison statique : pas de DLL à copier
        set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
        set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(SFML
            GIT_REPOSITORY https://github.com/SFML/SFML.git
            GIT_TAG 2.6.2
            GIT_SHALLOW ON)
        FetchContent_MakeAvailable(SFML)
    endif()

    file(GLOB game_sources CONFIGURE_DEPENDS src/app/*.cpp src/view/*.cpp src/screens/*.cpp)
    add_executable(patata WIN32 src/main.cpp ${game_sources})
    target_link_libraries(patata PRIVATE patata_model sfml-graphics sfml-window sfml-system)
    if(WIN32)
        target_link_libraries(patata PRIVATE sfml-main)
    endif()
    if(MINGW)
        target_link_options(patata PRIVATE -static-libgcc -static-libstdc++)
    endif()
    # Dernier endroit où chercher les images si le jeu est lancé depuis un autre dossier
    target_compile_definitions(patata PRIVATE PATATA_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    patata_warnings(patata)

    # Copie assets/ à côté de l'exécutable (on peut alors le lancer d'un double-clic). La copie est refaite à
    # chaque compilation : une image ajoutée ou modifiée est prise en compte même si aucun code n'a changé.
    add_custom_target(copy_assets ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:patata>/assets
        COMMENT "Copie du dossier assets à côté du jeu")
    add_dependencies(copy_assets patata)   # dans le dossier du jeu, une fois celui-ci compilé

    # « cmake --build build --target run » : compile puis lance le jeu (tâche « Lancer » de VS Code)
    add_custom_target(run
        COMMAND $<TARGET_FILE:patata>
        WORKING_DIRECTORY $<TARGET_FILE_DIR:patata>
        USES_TERMINAL)
    add_dependencies(run copy_assets)   # donc aussi patata
endif()

# ------------------------------------------------------------------------------------------------
# Tests du modèle : aucune fenêtre, aucune SFML
# ------------------------------------------------------------------------------------------------
if(PATATA_BUILD_TESTS)
    enable_testing()
    file(GLOB test_sources CONFIGURE_DEPENDS tests/*.cpp)
    add_executable(patata_tests ${test_sources})
    target_link_libraries(patata_tests PRIVATE patata_model)
    patata_warnings(patata_tests)
    add_test(NAME modele COMMAND patata_tests)

    # Le test présenté à la soutenance : un programme à part, qui se lit d'un seul bloc
    add_executable(test_nourrir tests/soutenance/test_nourrir.cpp)
    target_link_libraries(test_nourrir PRIVATE patata_model)
    patata_warnings(test_nourrir)
    add_test(NAME nourrir COMMAND test_nourrir)
endif()
