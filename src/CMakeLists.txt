# Define the shared library
add_library(BlockTypeSupportsBasicCppSupport SHARED RegisterBlockFactories.cpp
            BlockFactoryCpp.cpp
            )

include(FetchContent)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# -------------------------------------------------------------------
# Eigen3 (system)
# -------------------------------------------------------------------
find_package(Eigen3 REQUIRED NO_MODULE)


target_link_libraries(BlockTypeSupportsBasicCppSupport
    PRIVATE
        PySysLinkBase::PySysLinkBase
        Eigen3::Eigen
    INTERFACE
        # The libraries of blocks take the functions of the engine from the program that loads them, but a DLL needs its own copy
        $<$<PLATFORM_ID:Windows>:PySysLinkBase::PySysLinkBase>
)

pysyslink_link_yaml_cpp(BlockTypeSupportsBasicCppSupport)

# The log messages
pysyslink_link_logging(BlockTypeSupportsBasicCppSupport)

# -------------------------------------------------------------------
# Filesystem
# -------------------------------------------------------------------

# only if GCC version is 8 or lower, we need to link with stdc++fs for filesystem support

IF (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    EXECUTE_PROCESS(
        COMMAND ${CMAKE_CXX_COMPILER} -dumpversion
        OUTPUT_VARIABLE GCC_VERSION
    )
    if (GCC_VERSION VERSION_LESS 9)
        target_link_libraries(BlockTypeSupportsBasicCppSupport PRIVATE stdc++fs)
    endif()
endif()

# Include directories for header files
target_include_directories(BlockTypeSupportsBasicCppSupport PUBLIC ${PySysLinkBase_INCLUDE_DIRS})


set_target_properties(BlockTypeSupportsBasicCppSupport PROPERTIES 
    POSITION_INDEPENDENT_CODE ON
    VERSION ${PROJECT_VERSION}
    IMPORTED_LOCATION "${CMAKE_INSTALL_PREFIX}${INSTALLED_DYNAMIC_LIB_NAME}.so"
    OUTPUT_NAME "${INSTALLED_DYNAMIC_LIB_NAME}"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

target_include_directories(BlockTypeSupportsBasicCppSupport
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>  # Include path for the build tree
        $<INSTALL_INTERFACE:include>                   # Include path for the installed tree
)

pysyslink_set_link_options(BlockTypeSupportsBasicCppSupport)