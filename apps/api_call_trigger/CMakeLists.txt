set(api_call_trigger_SRCS
    ApiCallTrigger.cpp
    IVRHandler.cpp)

set(api_call_trigger_config_files api_call_trigger)
set(sems_module_name api_call_trigger)
include(${CMAKE_SOURCE_DIR}/cmake/module.rules.txt)

if(SEMS_USE_PYTHON)
  message(STATUS "Including api_call_trigger Python runtime files")

  install(
    FILES
      ${CMAKE_CURRENT_SOURCE_DIR}/api_server.py
      ${CMAKE_CURRENT_SOURCE_DIR}/config.py
      ${CMAKE_CURRENT_SOURCE_DIR}/__init__.py
      ${CMAKE_CURRENT_SOURCE_DIR}/models.py
      ${CMAKE_CURRENT_SOURCE_DIR}/queue_manager.py
      ${CMAKE_CURRENT_SOURCE_DIR}/utils.py
      ${CMAKE_CURRENT_SOURCE_DIR}/logging_config.py
    DESTINATION ${SEMS_EXEC_PREFIX}/lib/sems/apps/api_call_trigger
  )
else(SEMS_USE_PYTHON)
  message(STATUS "Excluding api_call_trigger Python runtime files (Python disabled)")
endif(SEMS_USE_PYTHON)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/etc/ivr_system.conf)
  install(
    FILES ${CMAKE_CURRENT_SOURCE_DIR}/etc/ivr_system.conf
    DESTINATION ${SEMS_CFG_PREFIX}/etc/sems/etc/
    RENAME ivr_system.conf.dist)

  install(CODE "
    set(_conf \"\$ENV{DESTDIR}${SEMS_CFG_PREFIX}/etc/sems/etc/ivr_system.conf\")
    if(NOT EXISTS \"\${_conf}\")
      file(INSTALL \"${CMAKE_CURRENT_SOURCE_DIR}/etc/ivr_system.conf\"
           DESTINATION \"${SEMS_CFG_PREFIX}/etc/sems/etc/\")
      message(STATUS \"Installing: \${_conf}\")
    else()
      message(STATUS \"Preserving existing: \${_conf}\")
    endif()
  ")
endif()
