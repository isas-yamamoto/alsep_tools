dist_check_SCRIPTS = test_cli.sh
TESTS = test_cli.sh
AM_TESTS_ENVIRONMENT = top_builddir=$(top_builddir); export top_builddir;

if HAVE_GTEST
check_PROGRAMS = test_util
TESTS += $(check_PROGRAMS)
endif

test_util_SOURCES = test_util.cc
test_util_CXXFLAGS = -std=c++17 $(GTEST_CFLAGS)
test_util_CPPFLAGS = -I$(top_srcdir)/lib
test_util_LDADD = $(top_builddir)/lib/libalsep.a $(GTEST_LIBS)
