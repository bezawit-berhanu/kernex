option(KERNEX_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(KERNEX_BUILD_TESTS "Build KERNEX unit and smoke tests" ON)
option(KERNEX_ENABLE_SANITIZERS "Enable ASan/UBSan on supported compilers" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
