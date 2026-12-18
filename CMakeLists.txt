cmake_minimum_required(VERSION 3.16)
project(unused-classes LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Network)

add_executable(form-data-builder form-data-builder.cpp)
target_link_libraries(form-data-builder PRIVATE Qt6::Network)

add_executable(atomic-scoped-value-rollback atomic-scoped-value-rollback.cpp)
target_link_libraries(atomic-scoped-value-rollback PRIVATE Qt6::Core)
