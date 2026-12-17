list(APPEND BOARD_ROOT ${APPLICATION_SOURCE_DIR})
list(APPEND DTS_ROOT ${APPLICATION_SOURCE_DIR})

get_property(cached_user_config_value CACHE BIRDSONG_CONFIG PROPERTY VALUE)

set(user_config_cli_argument ${cached_user_config_value}) # Either new or old
if(user_config_cli_argument STREQUAL CACHED_BIRDSONG_CONFIG)
    # We already have a CACHED_BIRDSONG_CONFIG so there is no new input on the CLI
  unset(user_config_cli_argument)
endif()

set(user_config_app_cmake_lists ${BIRDSONG_CONFIG})
if(cached_user_config_value STREQUAL BIRDSONG_CONFIG)
    # The app build scripts did not set a default, The BIRDSONG_CONFIG we are
  # reading is the cached value from the CLI
  unset(user_config_app_cmake_lists)
endif()

if(CACHED_BIRDSONG_CONFIG)
  # Warn the user if it looks like he is trying to change the user_config
  # without cleaning first
  if(user_config_cli_argument)
      if(NOT (CACHED_BIRDSONG_CONFIG STREQUAL user_config_cli_argument))
      message(WARNING "The build directory must be cleaned pristinely when changing user ZMK config")
    endif()
  endif()

  set(BIRDSONG_CONFIG ${CACHED_BIRDSONG_CONFIG})
elseif(user_config_cli_argument)
    set(BIRDSONG_CONFIG ${user_config_cli_argument})

elseif(DEFINED ENV{BIRDSONG_CONFIG})
    set(BIRDSONG_CONFIG $ENV{BIRDSONG_CONFIG})

elseif(user_config_app_cmake_lists)
    set(BIRDSONG_CONFIG ${user_config_app_cmake_lists})
endif()

# Store the selected user_config in the cache
set(CACHED_BIRDSONG_CONFIG ${BIRDSONG_CONFIG} CACHE STRING "Selected user ZMK config")

if (BIRDSONG_CONFIG)
    set(ENV{BIRDSONG_CONFIG} "${BIRDSONG_CONFIG}")
    if(EXISTS ${BIRDSONG_CONFIG}/boards)
        message(STATUS "Adding ZMK config directory as board root: ${BIRDSONG_CONFIG}")
        message(DEPRECATION "The `config/boards` folder is deprecated. Please use a module instead. See https://zmk.dev/docs/hardware-integration/new-shield and https://zmk.dev/docs/development/module-creation for more information.")
        list(APPEND BOARD_ROOT ${BIRDSONG_CONFIG})
    endif()
    if(EXISTS ${BIRDSONG_CONFIG}/dts)
        message(STATUS "Adding ZMK config directory as DTS root: ${BIRDSONG_CONFIG}")
        message(DEPRECATION "The `config/dts` folder is deprecated. Please use a module instead. See https://zmk.dev/docs/hardware-integration/new-shield and https://zmk.dev/docs/development/module-creation for more information.")
        list(APPEND DTS_ROOT ${BIRDSONG_CONFIG})
    endif()
endif()
