add_library(ternary_tree INTERFACE)

target_include_directories(ternary_tree
    INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(ternary_tree INTERFACE cxx_std_17)