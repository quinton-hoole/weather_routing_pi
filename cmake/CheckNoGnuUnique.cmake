# ~~~
# Summary:      Fail if a library has STB_GNU_UNIQUE symbols
# License:      GPLv3+
#
# Usage: cmake -DREADELF=<readelf> -DLIBRARY=<file> -P CheckNoGnuUnique.cmake
#
# glibc never unloads a library with STB_GNU_UNIQUE symbols, so OpenCPN would
# keep running the old plugin code after a new version is installed. See
# late_init() in Plugin.cmake, which compiles with -fno-gnu-unique.
# ~~~

execute_process(
  COMMAND ${READELF} --dyn-syms --wide ${LIBRARY}
  OUTPUT_VARIABLE _symbols
  RESULT_VARIABLE _result
)
if (NOT _result EQUAL 0)
  message(FATAL_ERROR "${READELF} failed on ${LIBRARY}")
endif ()
string(REGEX MATCHALL "[^\n]* UNIQUE [^\n]*" _unique "${_symbols}")
if (_unique)
  list(JOIN _unique "\n" _lines)
  message(FATAL_ERROR
    "${LIBRARY} has STB_GNU_UNIQUE symbols, so OpenCPN could not unload it; "
    "compile everything linked into it with -fno-gnu-unique:\n${_lines}"
  )
endif ()
