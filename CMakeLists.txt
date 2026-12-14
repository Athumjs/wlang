cmake_minimum_required(VERSION 3.16)
project(wlang VERSION 0.3.0 LANGUAGES C ASM)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED True)

option(ENABLE_ASAN "Enable AddressSanitizer for debugging" OFF)

if (WIN32)
  set(RT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/runtime/wrtw.s")
  set(STD_SRC "${CMAKE_CURRENT_SOURCE_DIR}/std/windows")
else()
  set(RT_SRC "${CMAKE_CURRENT_SOURCE_DIR}/runtime/rtw.s")
  set(STD_SRC "${CMAKE_CURRENT_SOURCE_DIR}/std/linux")
endif()

set(RT_OBJ "${CMAKE_CURRENT_BINARY_DIR}/rtw.o")
set(STD_DST "${CMAKE_CURRENT_BINARY_DIR}/std")

add_custom_command(
  OUTPUT ${RT_OBJ}
  COMMAND ${CMAKE_ASM_COMPILER} ${RT_SRC} -c -o ${RT_OBJ}
  DEPENDS ${RT_SRC}
  COMMENT "compiling runtime..."
)

add_custom_target(wlang_runtime ALL DEPENDS ${RT_OBJ})
add_custom_target(wlang_std ALL
  COMMAND ${CMAKE_COMMAND} -E remove_directory ${STD_DST}
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/std/common" ${STD_DST}
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${STD_SRC} ${STD_DST}
  COMMENT "copying std..."
)

file(GLOB_RECURSE WLANG_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

add_executable(wl ${WLANG_SOURCES})
add_dependencies(wl wlang_runtime)
add_dependencies(wl wlang_std)

set(WLANG_VERSION "W26" CACHE STRING "Wlang language version")

target_compile_definitions(wl PRIVATE
  WCOMPILER_VERSION_STR="${PROJECT_VERSION}"
  WLANG_VERSION_STR="${WLANG_VERSION}"
)

target_compile_options(wl PRIVATE -Wall -Wextra)

if(ENABLE_ASAN)
  target_compile_options(wl PRIVATE -fsanitize=address -g)
  target_link_options(wl PRIVATE -fsanitize=address)
endif()

target_include_directories(wl
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(wl PRIVATE m)

install(TARGETS wl RUNTIME DESTINATION bin)
install(FILES ${RT_OBJ} DESTINATION lib/wlang)
install(DIRECTORY ${STD_DST}/ DESTINATION lib/wlang/std)
