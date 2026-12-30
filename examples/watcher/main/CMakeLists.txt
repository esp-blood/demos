# External BSP source composition from the display_color_bars and knob_input
# examples in CodeCraft e9305c7. One expander instance serves both drivers.
set(bsp "$ENV{CODECRAFT_ROOT}/devices/sensecap-watcher/targets/bsp")
idf_component_register(
    SRCS "main.c"
         "${bsp}/src/bsp_display.c" "${bsp}/src/bsp_knob.c"
         "${bsp}/src/bsp_io_expander.c"
    PRIV_INCLUDE_DIRS "${bsp}/include"
    PRIV_REQUIRES esp_driver_i2c esp_driver_ledc esp_driver_pcnt esp_driver_spi
                  esp_lcd esp_lcd_spd2010 esp_psram freertos log
)

if(WATCHER_BASELINE)
    target_sources(${COMPONENT_LIB} PRIVATE "baseline.c")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE WATCHER_BASELINE=1)
else()
    include("${CMAKE_CURRENT_LIST_DIR}/../../../esp-idf/blood.cmake")
    esp_blood_link(${COMPONENT_LIB} watcher "$ENV{ESP_BLOOD_LIB_DIR}")
endif()
