add_executable(test_disk_manager
    test_disk_manager.cpp
)
target_link_libraries(test_disk_manager storage_lib)

add_executable(test_page
    test_page.cpp
)
target_link_libraries(test_page storage_lib)