cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(blinky)

target_sources(app PRIVATE 
    src/main.cpp
    src/MyMqtt.cpp
    src/gpio.cpp
    src/pwm.cpp
    src/output.cpp
    src/cross.cpp
    src/debounce.cpp
    src/chain.cpp
    src/twice.cpp
    src/onoff.cpp
)

target_link_directories(app PUBLIC src/)

include(${ZEPHYR_BASE}/samples/net/common/common.cmake)