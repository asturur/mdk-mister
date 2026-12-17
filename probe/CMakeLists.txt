cmake_minimum_required(VERSION 3.22)
project(MdkPinedraProbe LANGUAGES C CXX)

set(driver "${CMAKE_CURRENT_SOURCE_DIR}/../pinedra-gpu/driver")
set(mdk "${CMAKE_CURRENT_SOURCE_DIR}/../mdk-sdl")
include(emulated.cmake)
add_executable(palette-probe palette.cpp "${mdk}/src/engine/render/ColourMips.cpp"
    "${mdk}/src/formats/Palette.cpp")
target_include_directories(palette-probe PRIVATE "${driver}/include" "${driver}/src" "${mdk}/src" "${mdk}/third_party/SDL/include")
target_compile_features(palette-probe PRIVATE cxx_std_20)
target_compile_options(palette-probe PRIVATE -ffp-contract=off -fno-fast-math -fwrapv -fno-strict-aliasing)
target_link_libraries(palette-probe PRIVATE pinedra-emulated m dl pthread)
