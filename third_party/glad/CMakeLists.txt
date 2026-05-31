# GLAD: create glad/glad.h and KHR/khrplatform.h directory layout in build dir
# replaces Bazel's include_prefix + strip_include_prefix

file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include/glad)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include/KHR)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/glad.h
               ${CMAKE_CURRENT_BINARY_DIR}/include/glad/glad.h COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/khrplatform.h
               ${CMAKE_CURRENT_BINARY_DIR}/include/KHR/khrplatform.h COPYONLY)

add_library(glad STATIC glad.c)
target_include_directories(glad PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/include)
target_include_directories(glad PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
