cmake_minimum_required(VERSION 3.20)
project(PhysicsLab3D VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Type de build" FORCE)
endif()

option(PHYSICSLAB_BUILD_TESTS "Compiler les tests de validation" ON)

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/third_party/glfw/CMakeLists.txt")
    message(FATAL_ERROR "Sous-modules absents. Lancer : git submodule update --init --recursive")
endif()

add_subdirectory(third_party)

# Avertissements stricts pour notre code uniquement (pas pour third_party).
function(physicslab_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# --- Cœur physique : maths, constantes, solveurs, monde (aucune dépendance graphique) ---
add_library(physicslab_core STATIC
    src/core/Solver.cpp
    src/core/Events.cpp
    src/core/World.cpp
    src/core/BlockDiagram.cpp
    src/mechanics/Projectile.cpp
    src/mechanics/Oscillator.cpp
    src/mechanics/Pendulum.cpp
    src/mechanics/DoublePendulum.cpp
    src/mechanics/Kepler.cpp
    src/mechanics/NBody.cpp
    src/mechanics/SceneSystem.cpp
    src/mechanics/Friction.cpp
    src/mechanics/Collision.cpp
    src/mechanics/Bounce.cpp
    src/mechanics/Cradle.cpp
    src/mechanics/RigidBody.cpp
    src/waves/Fft.cpp
    src/waves/Wave.cpp
    src/waves/String.cpp
    src/waves/Dispersion.cpp
    src/waves/Diffraction.cpp
    src/waves/Acoustics.cpp
    src/electro/Lorentz.cpp
    src/electro/Bottle.cpp
    src/electro/Poisson.cpp
    src/electro/Coulomb.cpp
    src/electro/BiotSavart.cpp
    src/electro/Fdtd.cpp
    src/electro/Rlc.cpp)
target_include_directories(physicslab_core PUBLIC include)
physicslab_warnings(physicslab_core)
# Les boucles de grille des ondes (O0 à O5) sont 10 fois trop lentes sans optimisation : même en Debug, ces fichiers sont compilés en -O2
# (les assert restent actifs, NDEBUG n'est pas défini). Sans cela test_waves dépassait la minute.
if(NOT MSVC)
    set_source_files_properties(src/waves/Wave.cpp src/waves/Acoustics.cpp src/waves/Diffraction.cpp src/waves/Fft.cpp src/electro/Poisson.cpp src/electro/Coulomb.cpp src/electro/BiotSavart.cpp src/electro/Fdtd.cpp
        PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Debug>:-O2>")
endif()

# --- Rendu OpenGL (découplé de la physique) ---
add_library(physicslab_render STATIC
    src/render/Camera.cpp
    src/render/Renderer.cpp
    src/render/FieldPlot.cpp
    src/render/GpuProgram.cpp
    src/render/GpuNBody.cpp
    src/render/GpuWave2D.cpp)
target_include_directories(physicslab_render PUBLIC include)
target_link_libraries(physicslab_render PUBLIC glad physicslab_core)
physicslab_warnings(physicslab_render)

# --- Scripts Lua (V5) ---
add_library(physicslab_script STATIC src/script/LuaHost.cpp)
target_link_libraries(physicslab_script PUBLIC physicslab_core lua)
physicslab_warnings(physicslab_script)

# --- Application ---
add_executable(physicslab
    src/app/main.cpp
    src/app/Application.cpp
    src/app/UiCommon.cpp
    src/app/EditorPanels.cpp
    src/app/Theme.cpp
    src/app/Catalog.cpp
    src/app/Browser.cpp
    src/app/ProjectRunner.cpp
    src/app/SceneModule.cpp
    src/app/BlockDiagramModule.cpp
    src/app/GpuTest.cpp
    src/app/GpuNBodyModule.cpp
    src/app/ProjectileModule.cpp
    src/app/OscillatorModule.cpp
    src/app/PendulumModule.cpp
    src/app/DoublePendulumModule.cpp
    src/app/KeplerModule.cpp
    src/app/NBodyModule.cpp
    src/app/FrictionModule.cpp
    src/app/BounceModule.cpp
    src/app/CradleModule.cpp
    src/app/RigidBodyModule.cpp
    src/app/WaveModule.cpp
    src/app/StringModule.cpp
    src/app/DispersionModule.cpp
    src/app/WaveTankModule.cpp
    src/app/YoungModule.cpp
    src/app/AcousticsModule.cpp
    src/app/LorentzModule.cpp
    src/app/BottleModule.cpp
    src/app/PoissonModule.cpp
    src/app/CoulombModule.cpp
    src/app/CoilsModule.cpp
    src/app/FdtdModule.cpp
    src/app/RlcModule.cpp
    src/app/DipoleModule.cpp)
target_link_libraries(physicslab PRIVATE physicslab_core physicslab_render physicslab_script glfw imgui implot)
target_compile_definitions(physicslab PRIVATE
    PHYSICSLAB_SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders"
    PHYSICSLAB_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")
physicslab_warnings(physicslab)

# --- Tests ---
if(PHYSICSLAB_BUILD_TESTS)
    enable_testing()
    add_executable(test_core tests/test_core.cpp)
    target_link_libraries(test_core PRIVATE physicslab_core)
    physicslab_warnings(test_core)
    add_test(NAME core COMMAND test_core)

    # Ondes : un exécutable par domaine (test_core.cpp dépasse déjà 3000 lignes).
    add_executable(test_waves tests/test_waves.cpp)
    target_link_libraries(test_waves PRIVATE physicslab_core)
    physicslab_warnings(test_waves)
    add_test(NAME waves COMMAND test_waves)

    # Électrodynamique : même principe.
    add_executable(test_electro tests/test_electro.cpp)
    target_link_libraries(test_electro PRIVATE physicslab_core)
    physicslab_warnings(test_electro)
    add_test(NAME electro COMMAND test_electro)

    add_executable(test_poisson tests/test_poisson.cpp)
    target_link_libraries(test_poisson PRIVATE physicslab_core)
    physicslab_warnings(test_poisson)
    add_test(NAME poisson COMMAND test_poisson)

    add_executable(test_coulomb tests/test_coulomb.cpp)
    target_link_libraries(test_coulomb PRIVATE physicslab_core)
    physicslab_warnings(test_coulomb)
    add_test(NAME coulomb COMMAND test_coulomb)

    add_executable(test_biot tests/test_biot.cpp)
    target_link_libraries(test_biot PRIVATE physicslab_core)
    physicslab_warnings(test_biot)
    add_test(NAME biot COMMAND test_biot)

    add_executable(test_fdtd tests/test_fdtd.cpp)
    target_link_libraries(test_fdtd PRIVATE physicslab_core)
    physicslab_warnings(test_fdtd)
    add_test(NAME fdtd COMMAND test_fdtd)

    add_executable(test_rlc tests/test_rlc.cpp)
    target_link_libraries(test_rlc PRIVATE physicslab_core)
    physicslab_warnings(test_rlc)
    add_test(NAME rlc COMMAND test_rlc)

    add_executable(test_dipole tests/test_dipole.cpp)
    target_link_libraries(test_dipole PRIVATE physicslab_core)
    physicslab_warnings(test_dipole)
    add_test(NAME dipole COMMAND test_dipole)

    add_executable(test_registry tests/test_registry.cpp)
    target_link_libraries(test_registry PRIVATE physicslab_core)
    physicslab_warnings(test_registry)
    add_test(NAME registry COMMAND test_registry)

    add_executable(test_project tests/test_project.cpp)
    target_link_libraries(test_project PRIVATE physicslab_core)
    physicslab_warnings(test_project)
    add_test(NAME project COMMAND test_project)

    add_executable(test_scene tests/test_scene.cpp)
    target_link_libraries(test_scene PRIVATE physicslab_core)
    physicslab_warnings(test_scene)
    add_test(NAME scene COMMAND test_scene)

    add_executable(test_catalog tests/test_catalog.cpp src/app/Catalog.cpp)
    target_include_directories(test_catalog PRIVATE src/app)
    physicslab_warnings(test_catalog)
    add_test(NAME catalog COMMAND test_catalog)

    add_executable(test_png tests/test_png.cpp)
    target_link_libraries(test_png PRIVATE physicslab_core)
    physicslab_warnings(test_png)
    add_test(NAME png COMMAND test_png)

    add_executable(test_lua tests/test_lua.cpp)
    target_link_libraries(test_lua PRIVATE physicslab_script)
    physicslab_warnings(test_lua)
    add_test(NAME lua COMMAND test_lua)

    add_executable(test_blocks tests/test_blocks.cpp)
    target_link_libraries(test_blocks PRIVATE physicslab_core)
    physicslab_warnings(test_blocks)
    add_test(NAME blocks COMMAND test_blocks)

    add_executable(test_camera tests/test_camera.cpp)
    target_link_libraries(test_camera PRIVATE physicslab_render)
    physicslab_warnings(test_camera)
    add_test(NAME camera COMMAND test_camera)

    add_executable(test_sceneview tests/test_sceneview.cpp src/app/SceneModule.cpp src/app/UiCommon.cpp)
    target_include_directories(test_sceneview PRIVATE src/app)
    target_link_libraries(test_sceneview PRIVATE physicslab_core physicslab_render imgui implot)
    add_test(NAME sceneview COMMAND test_sceneview)
    add_test(NAME run_rlc COMMAND physicslab --run ${CMAKE_SOURCE_DIR}/tests/projects/rlc_libre.json --export ${CMAKE_BINARY_DIR}/run_rlc)
    add_test(NAME run_dipole COMMAND physicslab --run ${CMAKE_SOURCE_DIR}/tests/projects/dipole.json --export ${CMAKE_BINARY_DIR}/run_dipole)
    set_tests_properties(run_dipole PROPERTIES PASS_REGULAR_EXPRESSION "1 courbe\\(s\\), 1 mesure\\(s\\), 0 tableau")
    add_test(NAME run_ordre COMMAND physicslab --run ${CMAKE_SOURCE_DIR}/tests/projects/oscillateur_ordre.json --export ${CMAKE_BINARY_DIR}/run_ordre)
    set_tests_properties(run_ordre PROPERTIES PASS_REGULAR_EXPRESSION "3 mesure\\(s\\), 2 tableau")
    add_test(NAME run_huit COMMAND physicslab --run ${CMAKE_SOURCE_DIR}/tests/projects/scene_huit.json --export ${CMAKE_BINARY_DIR}/run_huit)
    set_tests_properties(run_huit PROPERTIES PASS_REGULAR_EXPRESSION "5 mesure\\(s\\), 1 tableau")
    add_test(NAME run_blocs COMMAND physicslab --run ${CMAKE_SOURCE_DIR}/tests/projects/blocs_ressort.json --export ${CMAKE_BINARY_DIR}/run_blocs)
    set_tests_properties(run_blocs PROPERTIES PASS_REGULAR_EXPRESSION "3 mesure\\(s\\), 0 tableau")
    add_test(NAME script_lua COMMAND physicslab --script ${CMAKE_SOURCE_DIR}/tests/scripts/rlc_resonance.lua)
    set_tests_properties(script_lua PROPERTIES PASS_REGULAR_EXPRESSION "R = 40 ohm  ->  Q = 7.906")
    set_tests_properties(run_rlc PROPERTIES PASS_REGULAR_EXPRESSION "2 courbe\\(s\\), 5 mesure\\(s\\), 0 tableau")

    # Test GPU (M7) : exige un pilote OpenGL 4.5 avec compute shaders, donc désactivé par défaut (machines sans écran, intégration continue).
    option(PHYSICSLAB_GPU_TESTS "Ajouter le test GPU (--gpu-test) à ctest" OFF)
    if(PHYSICSLAB_GPU_TESTS)
        add_test(NAME gpu COMMAND physicslab --gpu-test)
    endif()
endif()
