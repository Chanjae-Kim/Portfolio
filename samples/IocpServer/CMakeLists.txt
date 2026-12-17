cmake_minimum_required(VERSION 3.16)
project(IocpServer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /utf-8)
    add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX _WINSOCK_DEPRECATED_NO_WARNINGS)
endif()

add_executable(server
    server/main.cpp
    server/IocpCore.cpp
    server/Listener.cpp
    server/Session.cpp
    server/SessionManager.cpp
    server/PacketHandler.cpp
    server/Handlers.cpp
    server/CrashDump.cpp
    server/Log.cpp
)
target_link_libraries(server PRIVATE ws2_32 mswsock dbghelp)

add_executable(client client/main.cpp)
target_link_libraries(client PRIVATE ws2_32)
