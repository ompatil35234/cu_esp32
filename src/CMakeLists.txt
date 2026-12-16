idf_component_register(SRCS "main.cpp" "gpio_driver.cpp"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_driver_gpio esp_timer)



