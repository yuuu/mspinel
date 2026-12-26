# The ESP-IDF project, the firmware for the ESP32s: rake build runs
# idf.py on it in espinel's image, which sets SPINEL_DIR, for a
# board of this port.
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(mspinel)
