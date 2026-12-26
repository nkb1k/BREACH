cmake_minimum_required(VERSION 3.16)
set(IDF_TARGET esp32s3)
# Use ESP-IDF Component Manager on a clean checkout. An existing offline
# component directory can be selected explicitly with -DMANAGED=...
set(MANAGED "" CACHE PATH "Local ESP-SR and codec components (offline builds)")
if(MANAGED)
    set(ENV{IDF_COMPONENT_MANAGER} 0)
    foreach(component esp-sr esp_codec_dev esp-dsp dl_fft)
        list(APPEND EXTRA_COMPONENT_DIRS "${MANAGED}/espressif__${component}")
    endforeach()
endif()
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(breach)
