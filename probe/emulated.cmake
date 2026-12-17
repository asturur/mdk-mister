# Same emulated device and GL implementation as Pinedra's host checks.
file(STRINGS "${driver}/Makefile" driver_src REGEX "^SRC := ")
string(REPLACE "SRC := " "" driver_src "${driver_src}")
separate_arguments(driver_src UNIX_COMMAND "${driver_src}")
list(TRANSFORM driver_src PREPEND "${driver}/")
# Clang implements vst2_u8 as a macro. Group the compound literal so its
# initializer comma is not parsed as a third macro argument.
set(tex "${driver}/src/gl_tex.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${tex}")
file(READ "${tex}" source)
string(REPLACE "(uint8x8x2_t){ { p.val[0], p.val[3] } }"
               "((uint8x8x2_t){ { p.val[0], p.val[3] } })" source "${source}")
file(CONFIGURE OUTPUT gl_tex.c CONTENT "${source}" @ONLY)
list(REMOVE_ITEM driver_src "${tex}")
list(APPEND driver_src "${CMAKE_CURRENT_BINARY_DIR}/gl_tex.c")
file(STRINGS "${driver}/VERSION" version)
add_library(pinedra-emulated STATIC ${driver_src})
target_include_directories(pinedra-emulated PUBLIC "${driver}/include" "${driver}/src")
target_compile_definitions(pinedra-emulated PRIVATE PND_VERSION="${version}")
target_compile_options(pinedra-emulated PRIVATE -ffp-contract=off -fno-fast-math -fwrapv -fno-strict-aliasing)
