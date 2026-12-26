# The ESP-IDF project, the firmware for the ESP32s: rake esp:build runs
# idf.py on it in espinel's image, which sets SPINEL_DIR.
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(mspinel)
