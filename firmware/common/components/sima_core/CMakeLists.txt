if(ESP_PLATFORM)
  idf_component_register(
        SRCS          "estimator.c" "control.c" "safety.c"
        INCLUDE_DIRS  "include"
        REQUIRES      protocol hal_motor hal_imu )
else()
  add_library(sima_core STATIC estimator.c control.c safety.c)
  target_include_directories(sima_core PUBLIC include)
  target_link_libraries(sima_core PUBLIC protocol)
  # in the sim, also link the fake hal_* libraries
endif()
