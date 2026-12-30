cmake_minimum_required(VERSION 3.21)
project(myEngin LANGUAGES CXX)

# Spec: C++20 and /O2 in every configuration
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
	# CMake's Debug default is "/Zi /Ob0 /Od /RTC1": replace /Od with /O2, drop /Ob0,
	# and drop /RTC1 because it can't be combined with /O2 (error D8016).
	string(REPLACE "/Od" "/O2" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
	string(REPLACE "/Ob0" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
	string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
endif()

add_executable(myEngin
	src/main.cpp
	src/board.cpp
	src/helpers.cpp
	src/types.h
	src/move.cpp
	src/move.h
	src/helpers.h
	src/board.h
	src/attacks.cpp
 	src/attacks.h
	src/movegen.cpp
	src/movegen.h
	src/perft.cpp
	src/perft.h)

if (MSVC)
	# Visual Studio project defaults (kept from the former .vcxproj)
	target_compile_options(myEngin PRIVATE /W3 /sdl)
	set_property(TARGET myEngin PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()
