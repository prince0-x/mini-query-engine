add_library(storage_lib
    storage/disk_manager.cpp
    storage/page.cpp
    storage/lru_k_replacer.cpp
    storage/buffer_pool_manager.cpp
    storage/heap_file.cpp
)

target_include_directories(storage_lib PUBLIC ${PROJECT_SOURCE_DIR}/src)
