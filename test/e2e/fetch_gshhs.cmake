# Downloads an OpenCPN GSHHG coastline file (poly-<quality>-1.dat), used by
# the e2e scenarios that detect land:
#
#   cmake -DDEST=<dir> -DQUALITY=<c|l|i|h|f> -P fetch_gshhs.cmake
#
# The archives are GSHHG v2.3.7 in OpenCPN's format, as offered by OpenCPN's
# chart downloader (https://github.com/chartcatalogs/gshhg), checked by
# SHA-256. Sizes (download / unpacked): c 0.3/3.5 MB, l 0.9/4.9 MB,
# i 2.9/11 MB, h 9.4/33 MB, f 40/172 MB. Nothing is downloaded if the file
# is already there.

if(NOT DEST OR NOT QUALITY)
  message(FATAL_ERROR
      "usage: cmake -DDEST=<dir> -DQUALITY=<c|l|i|h|f> -P fetch_gshhs.cmake")
endif()

set(SHA256_c 7b1bb1092ca2a11877311c0c68a2de9ca331097e370beb7445cc6fb78a851bdf)
set(SHA256_l 23dbb5768024666f521bcb2c1c800d46dd4a7e11e3a0714182fe67b4a256a8dc)
set(SHA256_i fac05e6fef5ae5a1d298dbaada9affeb212d087119ad433cf72bf35f4e85af6b)
set(SHA256_h 9ca446e7170bb4b810c7d8bf6b03b99f44a94bf97146a60bf689e5c15e306e47)
set(SHA256_f c1862c4bcb2fdbf8f4568d386fe9f196927ee21bde358f4a301e4b4d23076479)
if(NOT SHA256_${QUALITY})
  message(FATAL_ERROR "QUALITY must be one of c, l, i, h, f")
endif()

set(file "${DEST}/poly-${QUALITY}-1.dat")
if(EXISTS "${file}")
  message(STATUS "GSHHG coastlines: ${file}")
  return()
endif()

set(archive poly-${QUALITY}-2.3.7.tar.xz)
set(url https://github.com/chartcatalogs/gshhg/releases/download/v2.3.7/${archive})
file(MAKE_DIRECTORY "${DEST}")
message(STATUS "Downloading ${url}")
file(DOWNLOAD "${url}" "${DEST}/${archive}"
    EXPECTED_HASH SHA256=${SHA256_${QUALITY}}
    TLS_VERIFY ON
    STATUS status)
list(GET status 0 code)
if(NOT code EQUAL 0)
  file(REMOVE "${DEST}/${archive}")
  message(FATAL_ERROR "Downloading ${archive} failed: ${status}")
endif()
# The archive also holds a macOS ._ metadata file; extract only the data.
file(MAKE_DIRECTORY "${DEST}/extract")
file(ARCHIVE_EXTRACT INPUT "${DEST}/${archive}" DESTINATION "${DEST}/extract"
    PATTERNS poly-${QUALITY}-1.dat)
file(RENAME "${DEST}/extract/poly-${QUALITY}-1.dat" "${file}")
file(REMOVE_RECURSE "${DEST}/extract")
file(REMOVE "${DEST}/${archive}")
message(STATUS "GSHHG coastlines: ${file}")
