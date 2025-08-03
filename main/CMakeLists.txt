
set(SOURCE 
      "main.cpp"
      "app.cpp"
      "background_task.cpp"
      "drivers/setting/settings.cpp"
      "drivers/audio/audio_hal.cpp"
      "drivers/audio/audio_es8311_es7210.cpp"
      "drivers/audio/no_audio_codec.cpp"
      "drivers/audio/wake_word/wake_word_hal.cpp"
      "drivers/audio/wake_word/wake_word_detect.cpp"
      "drivers/audio/wake_word/cmd_word_detect.cpp"
      "drivers/wifi/ssid_manager.cpp"
      "drivers/wifi/wifi_configuration_ap.cpp"
      "drivers/wifi/wifi_station.cpp"
      "board/board.cpp"
      "board/common/wifi_board.cpp"
      "board/uno_dev/uno_dev_board.cpp"
      "protocols/protocol_adapter.cpp"
      "protocols/websocket_protocol.cpp"
)

set(INCLUDE_DIRS "."
            ".resources"
            "drivers/audio"
            "drivers/audio/wake_word"
            "drivers/wifi"
            "drivers/setting"
            "board"
            "board/common"
            "protocols"
)


if (CONFIG_BOARD_TYPE_UNO_DEV)
    set(BOARD_TYPE "uno_dev")
# elseif(CONFIG_BOARD_TYPE_XXX_XXX)
#     set(BOARD_TYPE "xxx_xxx")
endif()
file(GLOB BOARD_TYPE_SOURCES 
    ${CMAKE_CURRENT_SOURCE_DIR}/board/${BOARD_TYPE}/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/board/${BOARD_TYPE}/*.c
)
list(APPEND SOURCE ${BOARD_TYPE_SOURCES})

file(GLOB OPS_SOUNDS ${CMAKE_CURRENT_SOURCE_DIR}/.resources/*.ops)


idf_component_register (
    SRCS ${SOURCE}
    EMBED_FILES ${OPS_SOUNDS}
    INCLUDE_DIRS ${INCLUDE_DIRS}
)
