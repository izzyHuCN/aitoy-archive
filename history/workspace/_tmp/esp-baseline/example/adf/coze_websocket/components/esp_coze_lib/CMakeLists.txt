idf_component_register(
    INCLUDE_DIRS "include"
)

add_prebuilt_library(LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/libesp_coze_lib.a"
                    REQUIRES esp_common json mbedtls espressif__esp_websocket_client audio_sal esp_http_client log)

target_link_libraries(${COMPONENT_LIB} INTERFACE LIB_PATH)