cmake_minimum_required(VERSION 3.20)
project(worm C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(WORM_SRC
  main.c
  modules/discover.c
)

add_executable(worm ${WORM_SRC})
target_include_directories(worm PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(WIN32)
  target_link_libraries(worm PRIVATE ws2_32 iphlpapi advapi32)
else()
  target_link_libraries(worm PRIVATE pthread)
endif()