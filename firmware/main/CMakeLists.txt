# Each display app keeps its files in apps/<name>/; a new folder there needs no change here, only
# a fresh configure (scripts/new-app.py touches this file so the next build re-reads the folders).
file(GLOB BUDDY_APP_SOURCES "${CMAKE_CURRENT_LIST_DIR}/apps/*/*.c")
file(GLOB BUDDY_APP_FOLDERS LIST_DIRECTORIES true "${CMAKE_CURRENT_LIST_DIR}/apps/*")
set(BUDDY_APP_INCLUDES)
foreach(folder ${BUDDY_APP_FOLDERS})
    if(IS_DIRECTORY "${folder}")
        list(APPEND BUDDY_APP_INCLUDES "${folder}")
    endif()
endforeach()

idf_component_register(
    SRCS ${BUDDY_APP_SOURCES} "language/buddy_language_font_14.c" "language/buddy_language_font_16.c" "language/buddy_language_font_20.c" "language/buddy_language_font_24.c" "language/buddy_language_font_32.c" "language/buddy_language_font_48.c" "main.c" "language/buddy_language.c" "language/buddy_language_data.c" "settings/buddy_settings.c" "settings/buddy_cats_store.c" "ui/buddy_ui.c" "ui/buddy_ui_state.c" "ui/buddy_apps.c" "ui/buddy_ui_kit.c" "ui/buddy_ui_motion.c" "network/buddy_network.c" "network/buddy_telemetry_parse.c" "network/buddy_telemetry_sections.c" "network/buddy_shortcuts_parse.c" "network/buddy_lyrics_parse.c" "network/buddy_pin_jpeg.c" "assets/buddy_mascot.c" "assets/buddy_clock_font.c"
         "assets/buddy_music_font_20.c" "assets/buddy_music_font_32.c"
         "assets/buddy_numeral_font_96.c" "assets/buddy_numeral_font_48.c" "assets/buddy_numeral_font_32.c" "assets/buddy_numeral_font_24.c" "assets/buddy_numeral_font_128.c"
         "assets/buddy_display_font_20.c" "assets/buddy_display_font_24.c" "assets/buddy_display_font_32.c" "assets/buddy_display_font_48.c" "assets/buddy_display_font_96.c" "assets/buddy_display_font_128.c"
         "weather/buddy_weather.c" "weather/buddy_weather_parse.c" "weather/buddy_sun.c" "lunch/buddy_lunch_fetch.c" "lunch/buddy_lunch_parse.c" "network/buddy_usb_frame.c" "network/buddy_usb_link.c" "network/buddy_wifi.c"
         "plugins/buddy_plugin_pkg.c" "plugins/buddy_plugin_manifest.c" "plugins/buddy_plugin_sig.c" "plugins/buddy_plugin_host.c" "plugins/buddy_plugin_json.c" "plugins/buddy_plugin_esp.c"
         "ui/buddy_theme.c" "ui/buddy_theme_data.c" "ui/buddy_app_icons.c" "ui/buddy_shortcut_data.c" "assets/buddy_home_logos.c" "ui/buddy_alert_scene.c"
         "../tests/display_power_policy.c" "../tests/weather_animation_policy.c" "../tests/weather_units.cpp"
    INCLUDE_DIRS "language" "include" "ui" "network" "assets" "weather" "lunch" "settings" "plugins" "../../plugins/sdk/include" "../../plugins/sdk" ${BUDDY_APP_INCLUDES}
    REQUIRES board esp_wifi esp_netif esp_event esp_http_server esp_http_client nvs_flash json mbedtls lwip esp_timer esp_hw_support
    PRIV_REQUIRES esp_driver_usb_serial_jtag esp_app_format espcoredump esp_partition espressif__elf_loader
)

# The mascot, cat, greycat (the same cat in grey) or crab: its pictures and its captions. scripts/build-firmware.py --mascot sets it.
if(NOT CLAWPAL_MASCOT)
    set(CLAWPAL_MASCOT "cat")
endif()
if(CLAWPAL_MASCOT STREQUAL "crab")
    set_property(SOURCE "assets/buddy_mascot.c" "language/buddy_language_data.c" APPEND PROPERTY COMPILE_DEFINITIONS CLAWPAL_MASCOT_CRAB)
elseif(CLAWPAL_MASCOT STREQUAL "greycat")
    set_property(SOURCE "assets/buddy_mascot.c" APPEND PROPERTY COMPILE_DEFINITIONS CLAWPAL_MASCOT_GREYCAT)
elseif(NOT CLAWPAL_MASCOT STREQUAL "cat")
    message(FATAL_ERROR "CLAWPAL_MASCOT is cat, greycat or crab, not ${CLAWPAL_MASCOT}")
endif()
message(STATUS "ClawPal's mascot: ${CLAWPAL_MASCOT}")
