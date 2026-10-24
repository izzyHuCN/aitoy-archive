# ESP-NOW Receiver Example - Main Component
#
# This component contains the main application code for the ESP-NOW receiver
# example. It receives ESP-NOW messages and prints logs.
#
# Copyright (c) 2025 Espressif Systems. All rights reserved.

idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES esp_wifi nvs_flash esp_netif esp_event
)
