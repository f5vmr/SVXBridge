cmake_minimum_required(VERSION 3.16)

project(SVXBridge LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(SVXBridge SVXBridge.cpp FMBridge.cpp Conf.cpp UDPSocket.cpp)

target_link_libraries(SVXBridge stdc++ liquid)
target_compile_options(SVXBridge PRIVATE -Wall -Wextra -Wpedantic)

include(GNUInstallDirs)
install(TARGETS SVXBridge
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
