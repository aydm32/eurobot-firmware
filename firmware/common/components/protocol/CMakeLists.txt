if(ESP_PLATFORM)
  idf_component_register(
        SRCS          "protocol.c" "crc.c"
        INCLUDE_DIRS  "include" )
else()
  add_library(protocol STATIC protocol.c crc.c)
  target_include_directories(protocol PUBLIC include)
endif()
