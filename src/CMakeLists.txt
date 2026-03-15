add_library(storage_lib
    storage/disk_manager.cpp
    storage/page.cpp
)

target_include_directories(storage_lib PUBLIC ${PROJECT_SOURCE_DIR}/src)
