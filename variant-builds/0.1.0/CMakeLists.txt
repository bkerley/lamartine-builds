cmake_minimum_required(VERSION 3.28)
project(lamartine VERSION 0.1.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find required packages
find_package(Crow CONFIG REQUIRED)
find_package(unofficial-sodium CONFIG REQUIRED)
find_package(pegtl CONFIG REQUIRED)
find_package(LibXml2 REQUIRED)

file(GLOB lamartine_main_srcs
    ${PROJECT_SOURCE_DIR}/src/*.cpp)
file(GLOB lamartine_sub_srcs
    ${PROJECT_SOURCE_DIR}/src/**/*.cpp)

set(lamartine_srcs
    ${lamartine_main_srcs}
    ${lamartine_sub_srcs}
)

set(lamartine_srcs_sans_mains ${lamartine_srcs})
list(REMOVE_ITEM lamartine_srcs_sans_mains ${PROJECT_SOURCE_DIR}/src/main.cpp)
list(REMOVE_ITEM lamartine_srcs_sans_mains ${PROJECT_SOURCE_DIR}/src/cli.cpp)

# Main executable
add_executable(${PROJECT_NAME} 
    src/main.cpp
    ${lamartine_srcs_sans_mains}
)
target_link_libraries(${PROJECT_NAME} PRIVATE 
    Crow::Crow
    unofficial-sodium::sodium
    taocpp::pegtl
    LibXml2::LibXml2
)

# CLI executable
set(lamartine_srcs_sans_mains ${lamartine_srcs})
list(REMOVE_ITEM lamartine_srcs_sans_mains ${PROJECT_SOURCE_DIR}/src/main.cpp)
list(REMOVE_ITEM lamartine_srcs_sans_mains ${PROJECT_SOURCE_DIR}/src/cli.cpp)

add_executable(${PROJECT_NAME}_cli 
    src/cli.cpp
    ${lamartine_srcs_sans_mains}
)
target_link_libraries(${PROJECT_NAME}_cli PRIVATE 
    Crow::Crow
    unofficial-sodium::sodium
    taocpp::pegtl
    LibXml2::LibXml2
)

install(TARGETS ${PROJECT_NAME} ${PROJECT_NAME}_cli
    RUNTIME DESTINATION bin
)
install(
    DIRECTORY ${PROJECT_SOURCE_DIR}/share/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/lamartine
)

# Testing
option(BUILD_TESTING "Build tests" OFF)
if(BUILD_TESTING)
    find_package(Catch2 3 REQUIRED)
    enable_testing()

    file(GLOB lamartine_test_srcs
        ${PROJECT_SOURCE_DIR}/tests/*.cpp)

    add_executable(${PROJECT_NAME}_test ${lamartine_test_srcs}
        ${lamartine_srcs_sans_mains}
    )
    target_link_libraries(${PROJECT_NAME}_test PRIVATE 
        Catch2::Catch2
        Catch2::Catch2WithMain

        Crow::Crow
        taocpp::pegtl
        unofficial-sodium::sodium
        LibXml2::LibXml2
    )
    target_compile_options(${PROJECT_NAME}_test PRIVATE 
        $<$<CONFIG:Debug>:-g>
    )
    add_test(NAME ${PROJECT_NAME}_test COMMAND ${PROJECT_NAME}_test)
endif()