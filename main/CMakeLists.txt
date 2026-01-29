# See the build system documentation in IDF programming guide
# for more information about component CMakeLists.txt files.

idf_component_register(
    SRCS main.c espnow_utility.c pwm_read.c        # list the source files of this component
    INCLUDE_DIRS   "."     # optional, add here public include directories
    PRIV_INCLUDE_DIRS   # optional, add here private include directories
    REQUIRES            # optional, list the public requirements (component names)
    PRIV_REQUIRES  nvs_flash esp_event esp_netif esp_wifi esp_driver_mcpwm esp_driver_gpio     # optional, list the private requirements
)
