include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/release-1.12.1.zip
)
# For Windows: prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

find_package(Eigen3 REQUIRED NO_MODULE)

set(TEST_LIBRARIES PySysLinkBase::PySysLinkBase Eigen3::Eigen ${CMAKE_DL_LIBS})

# A block library, its name is the one that the loader looks for
add_library(BlockLibrariesTestBasicCpp SHARED TestBlockLibrary.cpp)
target_include_directories(BlockLibrariesTestBasicCpp PRIVATE ${PROJECT_SOURCE_DIR}/src ${PySysLinkBase_INCLUDE_DIRS})
target_link_libraries(BlockLibrariesTestBasicCpp PRIVATE ${TEST_LIBRARIES})
pysyslink_link_yaml_cpp(BlockLibrariesTestBasicCpp)
pysyslink_link_logging(BlockLibrariesTestBasicCpp)
set_target_properties(BlockLibrariesTestBasicCpp PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/plugins/library
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/plugins/library)

add_executable(BasicCppTests
    BasicCpp_test.cpp
    ${PROJECT_SOURCE_DIR}/src/BlockFactoryCpp.cpp
)
target_include_directories(BasicCppTests PRIVATE ${PROJECT_SOURCE_DIR}/src ${PySysLinkBase_INCLUDE_DIRS})
target_compile_definitions(BasicCppTests PRIVATE TEST_PLUGINS_DIR="${CMAKE_CURRENT_BINARY_DIR}/plugins")
target_link_libraries(BasicCppTests PRIVATE ${TEST_LIBRARIES} gtest_main)
pysyslink_link_yaml_cpp(BasicCppTests)
pysyslink_link_logging(BasicCppTests)
add_dependencies(BasicCppTests BlockLibrariesTestBasicCpp)

include(GoogleTest)
gtest_discover_tests(BasicCppTests PROPERTIES TIMEOUT 60)
