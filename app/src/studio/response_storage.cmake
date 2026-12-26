# Copyright (c) 2026 The ZMK Contributors
# SPDX-License-Identifier: MIT

# Read only archives from this build graph. Globbing the build directory
# would also pick up stale modules after a configuration change.
get_property(libs GLOBAL PROPERTY ZEPHYR_LIBS)
set(archives "")
foreach(lib IN LISTS libs)
  if(TARGET ${lib})
    get_target_property(kind ${lib} TYPE)
    if(kind STREQUAL "STATIC_LIBRARY")
      list(APPEND archives "$<TARGET_FILE:${lib}>")
    endif()
  endif()
endforeach()

set(output ${CMAKE_CURRENT_BINARY_DIR}/response_storage.c)
set(script ${CMAKE_CURRENT_LIST_DIR}/generate_response_storage.py)
add_custom_command(OUTPUT ${output}
  COMMAND ${PYTHON_EXECUTABLE} ${script} ${output} ${CMAKE_NM} ${archives}
  DEPENDS ${archives} ${script}
  VERBATIM)

# The generated storage depends on app and the module archives. Build it
# separately so each Zephyr link pass can use it without a dependency cycle.
add_library(studio_response_storage STATIC ${output})
target_link_libraries(studio_response_storage PRIVATE zephyr_interface)
foreach(stage zephyr_pre0 zephyr_pre1 zephyr_final)
  if(TARGET ${stage})
    target_link_libraries(${stage} studio_response_storage)
  endif()
endforeach()
