#1
add_library(my_lib STATIC my_lib.c)

target_include_directories(my_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# add this line target_link_libraries(my_lib pruivate zephyr_interfcae)
target_link_libraries(my_lib PRIVATE zephyr_interface)


