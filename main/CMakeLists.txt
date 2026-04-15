idf_component_register(
    SRCS
        "main.c"
        "sh1106.c"
        "font_custom.c"
        "karaoke.c"
    INCLUDE_DIRS "."
    REQUIRES driver freertos esp_timer
)
