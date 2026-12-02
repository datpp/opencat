# OpenCatEsp32 (Arduino sketch in the repository root) packaged as an ESP-IDF component.
get_filename_component(OPENCAT_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)

# Same sources the Arduino IDE compiles: everything under src/, minus the Seeed camera library
# (it needs ArduinoJson and the camera module is not used on the DIY board).
file(GLOB_RECURSE OPENCAT_LIB_SRCS
    "${OPENCAT_ROOT}/src/*.cpp"
    "${OPENCAT_ROOT}/src/*.c"
)
list(FILTER OPENCAT_LIB_SRCS EXCLUDE REGEX ".*/Seeed_Arduino_SSCMA/.*")

idf_component_register(
    SRCS "opencat_main.cpp" ${OPENCAT_LIB_SRCS}
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "${OPENCAT_ROOT}"
    PRIV_REQUIRES arduino-esp32 nvs_flash esp_partition
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE AI_BRIDGE DIY_S3_PCA9685)
# The sketch is written for the Arduino IDE, which compiles with warnings off.
target_compile_options(${COMPONENT_LIB} PRIVATE -w -Wno-error)
set_property(SOURCE "opencat_main.cpp" APPEND PROPERTY OBJECT_DEPENDS "${OPENCAT_ROOT}/OpenCatEsp32.ino")
