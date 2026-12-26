idf_component_register(SRCS "main.cpp" "listener.cpp" "speaker.cpp" "breach.cpp" "life.cpp" "crossing.cpp" INCLUDE_DIRS "."
  PRIV_REQUIRES esp_lcd esp_driver_i2c esp_driver_spi esp_driver_gpio esp_driver_ledc esp_timer esp_hw_support esp_driver_usb_serial_jtag vfs nvs_flash esp_partition esp_driver_i2s esp_psram espressif__esp_codec_dev espressif__esp-sr espressif__esp-dsp espressif__dl_fft)
