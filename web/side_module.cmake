# Included into each library's CMake project by web/build.sh. Emscripten's toolchain file declares
# that the platform has no shared libraries, so an older CMake turns the libraries' SHARED target
# into a static archive Godot cannot load. A Godot GDExtension on the web is a shared library of
# its own kind, a side module (-sSIDE_MODULE=1, in the linker flags web/build.sh passes): say the
# platform has them, and link them as such.
set_property(GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS TRUE)
set(CMAKE_SHARED_LIBRARY_SUFFIX ".wasm")
set(CMAKE_SHARED_LIBRARY_CREATE_C_FLAGS "-shared")
set(CMAKE_SHARED_LIBRARY_CREATE_CXX_FLAGS "-shared")
