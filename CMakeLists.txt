cmake_minimum_required(VERSION 3.22)
project(harborbook VERSION 1.0.0 DESCRIPTION "Native parser for harbor handoff books" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(harborbook_lib
    src/bytes.cpp
    src/book.cpp
    src/decode.cpp
    src/routes.cpp
    src/review.cpp
    src/writer.cpp
    src/archive.cpp
    src/audit.cpp
    src/ledger.cpp
    src/timetable.cpp
    src/search.cpp
    src/recovery.cpp
    src/planning.cpp
    src/metrics.cpp
    src/reporting.cpp
    src/snapshot.cpp
    src/inventory.cpp
    src/comparison.cpp
    src/manifest.cpp
    src/integrity.cpp
    src/history.cpp
    src/serialization.cpp
    src/forecast.cpp
    src/retention.cpp
)
target_include_directories(harborbook_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(harborbook_lib PRIVATE -Wall -Wextra -Wpedantic)

add_executable(harborbook src/cli.cpp)
target_link_libraries(harborbook PRIVATE harborbook_lib)

enable_testing()
add_executable(harborbook_tests tests/book_tests.cpp)
target_link_libraries(harborbook_tests PRIVATE harborbook_lib)
add_test(NAME harborbook_tests COMMAND harborbook_tests)
