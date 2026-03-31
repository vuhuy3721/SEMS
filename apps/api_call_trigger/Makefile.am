AM_CPPFLAGS = -I$(top_srcdir)/core -I$(top_srcdir)/core/ampi -I$(top_srcdir)/core/plug-in $(LIBXML2_CFLAGS) $(AMQP_CFLAGS) $(JSON_CFLAGS)

app_LTLIBRARIES = libapi_call_trigger.la

libapi_call_trigger_la_SOURCES = ApiCallTrigger.cpp ApiCallTrigger.h

libapi_call_trigger_la_LDFLAGS = -avoid-version -module $(AMQP_LIBS) $(OPENSSL_LIBS)

# add to the global SEMS library
if BUILD_APPS
modlibs = libapi_call_trigger.la
else
modlibs = 
endif

if BUILD_MODPLUGINS
noinst_LTLIBRARIES = $(modlibs)
endif