idf_component_register(SRCS "main.c"
                    "../managed_components/espressif__esp_wifi_remote/examples/mqtt/main/wifi_main.c"
                    INCLUDE_DIRS ".")
#target_add_binary_data(${COMPONENT_LIB} "network_adapter.bin" BINARY)                    
add_compile_options("-Wno-error=format")
add_compile_options("-Wno-format")