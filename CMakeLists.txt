cmake_minimum_required(VERSION 3.20)
project(cpp_pong)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build)


set(SDL3_LIBRARY C:/SDL3/x86_64-w64-mingw32/lib/libSDL3.lib)
set(SDL3_INCLUDE_DIR C:/SDL3/x86_64-w64-mingw32/include/SDL3)
set(SDL3_DLL C:/SDL3/x86_64-w64-mingw32/bin/SDL3.dll)
set(SDL3_DIR C:/SDL3/x86_64-w64-mingw32/lib/cmake/SDL3)
find_package(SDL3 REQUIRED)
set(glm_DIR C:/glm/install/share/glm)
find_package(glm CONFIG REQUIRED)


add_executable(${PROJECT_NAME} src/main.cpp)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_link_libraries(${PROJECT_NAME} PRIVATE SDL3::SDL3 glm::glm SDL3_image::SDL3_image INTERFACE PNG::PNG ZLIB::ZLIB)

file(COPY Content DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})