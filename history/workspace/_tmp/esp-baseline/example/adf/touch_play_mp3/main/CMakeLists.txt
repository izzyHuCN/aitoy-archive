idf_component_register(SRCS "touch_play_mp3.c"
                       INCLUDE_DIRS "."
                       REQUIRES audio_flash_tone audio_stream audio_pipeline audio_hal esp_peripherals touch_button led_driver)