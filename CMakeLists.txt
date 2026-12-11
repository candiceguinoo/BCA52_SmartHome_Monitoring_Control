cmake_minimum_required(VERSION 3.16.0)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(BCA52_SmartHome_Monitoring_Control)

target_add_binary_data(
    ${CMAKE_PROJECT_NAME}.elf
    "src/certs/emqxsl-ca.crt"
    TEXT
)
