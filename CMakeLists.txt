cmake_minimum_required(VERSION 3.25)

project(mini_exchange VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(EXCHANGE_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
if (EXCHANGE_SANITIZE)
	add_compile_options(
		-fsanitize=address,undefined
		-fno-sanitize-recover=all
		-fno-omit-frame-pointer
	)
	add_link_options(
		-fsanitize=address,undefined
	)
endif()

add_library(exchange_warnings INTERFACE)
target_compile_options(exchange_warnings INTERFACE
	-Wall
	-Wextra
	-Wpedantic
	-Wshadow
	-Wconversion
	-Wsign-conversion
	-Werror
)

add_library(exchange_core STATIC
	src/core/build_info.cpp
	src/core/order_book.cpp
)
target_include_directories(exchange_core PUBLIC src)
target_link_libraries(exchange_core PRIVATE exchange_warnings)

add_executable(exchange apps/exchange_main.cpp)
target_link_libraries(exchange PRIVATE exchange_core exchange_warnings)

include(FetchContent)
FetchContent_Declare(googletest
	URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz
	URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
	SYSTEM
)
set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(exchange_tests
	tests/build_info_test.cpp
	tests/order_book_test.cpp
	tests/types_test.cpp
)
target_link_libraries(exchange_tests PRIVATE exchange_core exchange_warnings GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(exchange_tests)
