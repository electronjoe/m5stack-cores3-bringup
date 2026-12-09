# The portable app sources are shared with the host build (../../src/app/BUILD.bazel).
set(SRC_ROOT ${CMAKE_CURRENT_LIST_DIR}/../../src)

idf_component_register(
  SRCS
    main.cpp
    ${SRC_ROOT}/app/app.cpp
  INCLUDE_DIRS . ${SRC_ROOT}
  REQUIRES M5Unified M5GFX esp_timer esp_app_format esp_driver_gpio)
