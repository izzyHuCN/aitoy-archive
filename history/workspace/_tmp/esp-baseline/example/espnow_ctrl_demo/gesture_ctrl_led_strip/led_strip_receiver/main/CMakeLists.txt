idf_component_register(SRCS "led_strip_example_main.c" "led_strip_encoder.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_wifi nvs_flash esp_driver_gpio esp_driver_rmt esp_driver_uart esp_netif esp_event esp_timer)
