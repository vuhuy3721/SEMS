set(api_call_trigger_STAT_SRCS
    ApiCallTrigger.cpp
    IVRHandler.cpp
)

add_library(libapi_call_trigger STATIC EXCLUDE_FROM_ALL ${api_call_trigger_STAT_SRCS})
add_definitions(${STABLE_PLUGIN_CFLAGS})
target_link_libraries(libapi_call_trigger ${CORE_LIBS})

install(TARGETS libapi_call_trigger
	LIBRARY DESTINATION ${SEMS_LIBDIR}
	ARCHIVE DESTINATION ${SEMS_LIBDIR})