add_library(kernex_sqlite3 STATIC
  ${CMAKE_SOURCE_DIR}/third_party/sqlite/sqlite3.c
)

target_include_directories(kernex_sqlite3 PUBLIC
  ${CMAKE_SOURCE_DIR}/third_party/sqlite
)

target_compile_definitions(kernex_sqlite3 PUBLIC
  SQLITE_THREADSAFE=1
  SQLITE_DEFAULT_FOREIGN_KEYS=1
  SQLITE_OMIT_DEPRECATED=1
)

# Suppress third-party C warnings in SQLite amalgamation
if(NOT MSVC)
  target_compile_options(kernex_sqlite3 PRIVATE -w)
else()
  target_compile_options(kernex_sqlite3 PRIVATE /W0)
endif()

if(UNIX AND NOT APPLE)
  target_link_libraries(kernex_sqlite3 PUBLIC dl pthread)
endif()
