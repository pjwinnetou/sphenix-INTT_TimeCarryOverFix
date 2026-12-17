AUTOMAKE_OPTIONS = foreign

AM_CPPFLAGS = \
  -I$(includedir) \
  -isystem$(OFFLINE_MAIN)/include \
  -isystem$(ROOTSYS)/include

AM_LDFLAGS = \
  -L$(libdir) \
  -L$(OFFLINE_MAIN)/lib \
  -L$(OFFLINE_MAIN)/lib64

pkginclude_HEADERS = \
  InttRepairReco.h \
  InttStrobeRepair.h \
  InttNextEvent.h \
  InttClusCount.h

lib_LTLIBRARIES = \
  libInttRepairQueue.la

libInttRepairQueue_la_SOURCES = \
  InttRepairReco.cc \
  InttNextEvent.cc \
  InttClusCount.cc

libInttRepairQueue_la_LIBADD = \
  -lphool \
  -lSubsysReco \
  -lfun4all \
  -lffarawobjects \
  -ltrack_io \
  -lintt

BUILT_SOURCES = testexternals.cc

noinst_PROGRAMS = \
  testexternals

testexternals_SOURCES = testexternals.cc
testexternals_LDADD   = libInttRepairQueue.la

testexternals.cc:
	echo "//*** this is a generated file. Do not commit, do not edit" > $@
	echo "int main()" >> $@
	echo "{" >> $@
	echo "  return 0;" >> $@
	echo "}" >> $@

clean-local:
	rm -f $(BUILT_SOURCES)
