# API Layer CMake configuration

# Only build if Python is enabled
if(SEMS_USE_PYTHON)
  message(STATUS "Including api_layer module")

  # Install Python files
  install(
    FILES
      ${CMAKE_CURRENT_SOURCE_DIR}/api_server.py
      ${CMAKE_CURRENT_SOURCE_DIR}/config.py
      ${CMAKE_CURRENT_SOURCE_DIR}/__init__.py
    DESTINATION ${SEMS_EXEC_PREFIX}/lib/sems/apps/api_layer
  )

  # Install configuration file (preserve existing, install .dist as reference)
  install(
    FILES ${CMAKE_CURRENT_SOURCE_DIR}/../../etc/api_layer.conf
    DESTINATION ${SEMS_CFG_PREFIX}/etc/sems/etc/
    RENAME api_layer.conf.dist
  )
  
  install(CODE "
    set(_conf \"\$ENV{DESTDIR}${SEMS_CFG_PREFIX}/etc/sems/etc/api_layer.conf\")
    if(NOT EXISTS \"\${_conf}\")
      file(INSTALL \"${CMAKE_CURRENT_SOURCE_DIR}/../../etc/api_layer.conf\"
           DESTINATION \"${SEMS_CFG_PREFIX}/etc/sems/etc/\")
      message(STATUS \"Installing: \${_conf}\")
    else()
      message(STATUS \"Preserving existing: \${_conf}\")
    endif()
  ")

else(SEMS_USE_PYTHON)
  message(STATUS "Excluding api_layer module (Python disabled)")
endif(SEMS_USE_PYTHON)