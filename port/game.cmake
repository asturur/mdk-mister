# Build the original game loop once for the card and the ARM capture runner.
set(tp "${mdk}/third_party")
file(GLOB deflate CONFIGURE_DEPENDS "${tp}/libdeflate/lib/*.c" "${tp}/libdeflate/lib/arm/*.c" "${tp}/libdeflate/lib/x86/*.c")
add_library(codecs STATIC ${deflate} "${tp}/miniz/miniz.c")
target_include_directories(codecs PUBLIC "${tp}/miniz" "${tp}/libdeflate")
set(icon "${mdk}/assets/icon.png")
add_custom_command(OUTPUT Embedded.cpp COMMAND ${CMAKE_COMMAND}
    "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/Embedded.cpp" "-DNAMES=icon.png" "-DFILES=${icon}"
    -P "${mdk}/cmake/Embed.cmake" DEPENDS "${icon}" "${mdk}/cmake/Embed.cmake" VERBATIM)
file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${mdk}/src/core/*.cpp" "${mdk}/src/formats/*.cpp"
    "${mdk}/src/engine/*.cpp" "${mdk}/src/game/*.cpp" "${mdk}/src/app/*.cpp")
# No runtime HTTP backends or desktop HD texture generator on MiSTer.
list(FILTER sources EXCLUDE REGEX "/engine/(platform/(Curl|WinHttp|HttpDownload)[.]cpp|upscale/)")
list(FILTER sources EXCLUDE REGEX "/game/hd_textures/(HdGenerator|HdJob|HdManifest|UpscaleImages)[.]cpp$")
list(FILTER sources EXCLUDE REGEX "/(Renderer[^/]*|AppIcon|Gamepads|HeadTracker|Window|Numerics|DepthPull)\\.cpp$")
list(REMOVE_ITEM sources "${mdk}/src/engine/render/View.cpp")
add_library(game STATIC ${sources} Embedded.cpp)
target_include_directories(game PUBLIC "${tp}/nlohmann" "${sdk}/include")
target_link_libraries(game PUBLIC video codecs "${sdk}/lib/libSDL2.so" m pthread dl)
target_compile_options(game PRIVATE -Wno-unused-parameter -Wno-unused-private-field -Wno-sign-compare -Wno-missing-braces -Wno-reorder-ctor)
target_precompile_headers(game PRIVATE "${mdk}/src/core/DotNet.h" "${mdk}/src/core/Numerics.h")
foreach(app mdk-mister mdk-capture)
    add_executable(${app} Window.Pinedra.cpp)
    target_link_libraries(${app} PRIVATE game)
    target_link_options(${app} PRIVATE -s)
    set_target_properties(${app} PROPERTIES SKIP_BUILD_RPATH TRUE)
endforeach()
target_link_libraries(mdk-mister PRIVATE "${sdk}/lib/libGL.so")
target_link_libraries(mdk-capture PRIVATE pinedra-emulated)
target_compile_definitions(mdk-capture PRIVATE MDK_CAPTURE)
target_sources(mdk-capture PRIVATE arm-capture.c)

# Standalone ARM experiment. Reuse MDK's queue, with no window or GPU device.
add_executable(mdk-cpu-bench EXCLUDE_FROM_ALL Window.Pinedra.cpp Renderer.Pinedra.cpp)
target_link_libraries(mdk-cpu-bench PRIVATE game pinedra-emulated)
target_compile_definitions(mdk-cpu-bench PRIVATE MDK_CAPTURE MDK_CPU_BENCH)
target_link_options(mdk-cpu-bench PRIVATE -s)
set_target_properties(mdk-cpu-bench PROPERTIES SKIP_BUILD_RPATH TRUE)

add_executable(mdk-test-pad EXCLUDE_FROM_ALL test-pad.cpp)
target_link_libraries(mdk-test-pad PRIVATE game)
set_target_properties(mdk-test-pad PROPERTIES SKIP_BUILD_RPATH TRUE)

add_executable(mdk-test-audio EXCLUDE_FROM_ALL test-audio.cpp)
target_link_libraries(mdk-test-audio PRIVATE game)
set_target_properties(mdk-test-audio PROPERTIES SKIP_BUILD_RPATH TRUE)
