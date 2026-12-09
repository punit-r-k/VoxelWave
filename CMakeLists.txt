cmake_minimum_required(VERSION 3.20)
project(VoxelWave VERSION 0.1.0 LANGUAGES CXX)

option(VOXELWAVE_ENABLE_OPENMP "Build the OpenMP backend" OFF)
option(VOXELWAVE_ENABLE_CUDA "Build the CUDA backend" OFF)
option(VOXELWAVE_ENABLE_GUI "Build the Raylib editor" OFF)
option(VOXELWAVE_ENABLE_JSON "Enable optional JSON scene I/O" OFF)
option(VOXELWAVE_BUILD_TESTS "Build and register tests" ON)

function(voxelwave_warnings target)
    target_compile_options(${target} PRIVATE
        $<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>:-Wall;-Wextra;-Wpedantic>
        $<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/W4>)
endfunction()

add_library(voxelwave_core
    src/core/Version.cpp
    src/core/SimulationConfig.cpp
    src/core/Scene.cpp
    src/core/WaveSource.cpp
    src/io/FieldImage.cpp
    src/io/CsvWriter.cpp
    src/io/SceneLoader.cpp
    src/simulation/BackendFactory.cpp
    src/simulation/SerialBackend.cpp
    src/simulation/Simulation.cpp)
target_include_directories(voxelwave_core PUBLIC src)
target_compile_features(voxelwave_core PUBLIC cxx_std_17)
target_compile_definitions(voxelwave_core PRIVATE VOXELWAVE_VERSION="${PROJECT_VERSION}")
voxelwave_warnings(voxelwave_core)
if(VOXELWAVE_ENABLE_CUDA)
    include(CheckLanguage)
    check_language(CUDA)
    if(NOT CMAKE_CUDA_COMPILER)
        message(FATAL_ERROR "VOXELWAVE_ENABLE_CUDA requires a CUDA compiler. Set CMAKE_CUDA_COMPILER to nvcc.")
    endif()
    enable_language(CUDA)
    find_package(CUDAToolkit REQUIRED)
    target_sources(voxelwave_core PRIVATE src/simulation/CudaBackend.cu)
    target_link_libraries(voxelwave_core PRIVATE CUDA::cudart)
    target_compile_definitions(voxelwave_core PRIVATE VOXELWAVE_HAS_CUDA)
    set_target_properties(voxelwave_core PROPERTIES CUDA_STANDARD 17 CUDA_STANDARD_REQUIRED YES)
endif()

if(VOXELWAVE_ENABLE_OPENMP)
    find_package(OpenMP REQUIRED COMPONENTS CXX)
    target_sources(voxelwave_core PRIVATE src/simulation/OpenMPBackend.cpp)
    target_link_libraries(voxelwave_core PRIVATE OpenMP::OpenMP_CXX)
    target_compile_definitions(voxelwave_core PRIVATE VOXELWAVE_HAS_OPENMP)
endif()

if(VOXELWAVE_ENABLE_JSON)
    find_path(VOXELWAVE_JSON_INCLUDE nlohmann/json.hpp REQUIRED)
    target_include_directories(voxelwave_core SYSTEM PRIVATE "${VOXELWAVE_JSON_INCLUDE}")
    target_compile_definitions(voxelwave_core PRIVATE VOXELWAVE_HAS_JSON)
endif()

add_executable(voxelwave_cli src/cli/main.cpp)
target_link_libraries(voxelwave_cli PRIVATE voxelwave_core)
voxelwave_warnings(voxelwave_cli)

add_library(voxelwave_benchmark src/benchmark/Benchmark.cpp)
target_link_libraries(voxelwave_benchmark PUBLIC voxelwave_core)
voxelwave_warnings(voxelwave_benchmark)
add_executable(voxelwave_bench src/benchmark/main.cpp)
target_link_libraries(voxelwave_bench PRIVATE voxelwave_benchmark)
voxelwave_warnings(voxelwave_bench)

if(VOXELWAVE_ENABLE_GUI)
    set(VOXELWAVE_RAYLIB_ROOT "" CACHE PATH "Path to an unpacked Raylib binary distribution")
    if(VOXELWAVE_RAYLIB_ROOT)
        find_path(VOXELWAVE_RAYLIB_INCLUDE raylib.h
            PATHS "${VOXELWAVE_RAYLIB_ROOT}/include" NO_DEFAULT_PATH REQUIRED)
        find_library(VOXELWAVE_RAYLIB_LIBRARY raylib
            PATHS "${VOXELWAVE_RAYLIB_ROOT}/lib" NO_DEFAULT_PATH REQUIRED)
        add_library(voxelwave_raylib UNKNOWN IMPORTED)
        set_target_properties(voxelwave_raylib PROPERTIES
            IMPORTED_LOCATION "${VOXELWAVE_RAYLIB_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${VOXELWAVE_RAYLIB_INCLUDE}")
        set(raylib_target voxelwave_raylib)
    else()
        find_package(raylib 5.5 CONFIG REQUIRED)
        set(raylib_target raylib)
    endif()
    add_executable(voxelwave_app
        src/app/main.cpp src/app/AppControls.cpp src/app/Renderer.cpp src/app/WorldEditor.cpp)
    target_link_libraries(voxelwave_app PRIVATE voxelwave_core ${raylib_target})
    voxelwave_warnings(voxelwave_app)
    add_custom_command(TARGET voxelwave_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/DejaVuSans.ttf"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/DejaVuSans-LICENSE.txt"
            "$<TARGET_FILE_DIR:voxelwave_app>"
        VERBATIM)
endif()

if(VOXELWAVE_BUILD_TESTS)
    enable_testing()
    function(voxelwave_test name)
        add_executable(${name} tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE voxelwave_core)
        voxelwave_warnings(${name})
        add_test(NAME ${name} COMMAND ${name})
    endfunction()
    voxelwave_test(test_foundation)
    voxelwave_test(test_grid)
    voxelwave_test(test_serial)
    voxelwave_test(test_physics)
    voxelwave_test(test_scene)
    voxelwave_test(test_tuning)
    voxelwave_test(test_benchmark)
    target_link_libraries(test_benchmark PRIVATE voxelwave_benchmark)
    if(VOXELWAVE_ENABLE_OPENMP)
        voxelwave_test(test_openmp)
        set_tests_properties(test_openmp PROPERTIES ENVIRONMENT "OMP_DYNAMIC=FALSE")
    endif()
    if(VOXELWAVE_ENABLE_CUDA)
        voxelwave_test(test_cuda)
        target_link_libraries(test_cuda PRIVATE CUDA::cudart)
        set_tests_properties(test_cuda PROPERTIES SKIP_RETURN_CODE 77)
    endif()
    voxelwave_test(test_editor)
    target_sources(test_editor PRIVATE src/app/WorldEditor.cpp)
endif()
