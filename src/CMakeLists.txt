idf_component_register(SRCS "main.cpp" "gpio_driver.cpp"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_driver_gpio esp_timer)

# Let the assembler's .incbin find `rams/empty.ram` at the project root
# (one level up from this component directory).
target_compile_options(${COMPONENT_LIB} PRIVATE
    "-Wa,-I${COMPONENT_DIR}/..")

# Rebuild main.cpp when the embedded RAM image changes.
set_property(SOURCE ${COMPONENT_DIR}/main.cpp APPEND PROPERTY
    OBJECT_DEPENDS ${COMPONENT_DIR}/../rams/empty.ram)


