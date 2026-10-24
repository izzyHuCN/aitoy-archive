# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.5)

include($ENV{ADF_PATH}/CMakeLists.txt)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(touch_play_mp3)

# The MP3 tones live in the "flash_tone" data partition, not inside the app
# binary, so make "idf.py flash" also write tools/audio_tone.bin there.
esptool_py_flash_to_partition(flash "flash_tone" "${CMAKE_CURRENT_LIST_DIR}/tools/audio_tone.bin")
