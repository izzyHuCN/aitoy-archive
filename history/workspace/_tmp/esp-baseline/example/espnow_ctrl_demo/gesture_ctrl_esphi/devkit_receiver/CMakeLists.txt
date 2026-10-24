# ESP-NOW Receiver Example
#
# This example demonstrates how to receive ESP-NOW messages and print logs.
# It receives push control commands from BMI270 push sensor.
#
# Copyright (c) 2025 Espressif Systems. All rights reserved.

cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS "$ENV{IDF_PATH}/tools/unit-test-app/components")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(main)
