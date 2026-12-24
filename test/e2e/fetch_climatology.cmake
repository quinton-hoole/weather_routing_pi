# Downloads climatology_pi's monthly wind atlas and surface current data,
# used by the e2e scenarios that route beyond their GRIB forecast:
#
#   cmake -DDEST=<dir> -P fetch_climatology.cmake
#
# The files are pinned to one climatology_pi commit (dataset
# ocpn-climatology-2026.2; see data/DATASET_PROVENANCE.md there for sources
# and licences) and checked by SHA-256, so routing results are reproducible.
# Files already present with the right checksum are not downloaded again.
# About 8 MB.

if(NOT DEST)
  message(FATAL_ERROR "usage: cmake -DDEST=<dir> -P fetch_climatology.cmake")
endif()

set(COMMIT dc8bd1573c927f4d70199d786e0eab8dca0408ed)
set(BASE_URL
    https://raw.githubusercontent.com/rgleason/climatology_pi/${COMMIT}/data)

# <file>=<sha256>
set(FILES
  wind01.gz=0514f218b4b0aef16aefe78dfbe6f1029231c1be09497cfe2b5af5b0a8e41807
  wind-extras01.gz=189f7b91566a77e3539c48ccccb243e336a53256994141ae65f0645fdaaa7a51
  current01.gz=d6cd2f6e01f05490801e619c08dbbb56990009dfbbfec11020782f207a7d4c09
  wind02.gz=71ef7797a98fac5153764f9a5be7add3f7a2e34e796d4cd5c510f27fa1da5e36
  wind-extras02.gz=c682f3abdb4b038ac7480d936089aa9ef0ca7962135099736ecb90236999ec04
  current02.gz=b74e8b3141c66fb3b9717385511b4deb41a6042256901403b0ad5967b688a9f1
  wind03.gz=2ac48ea2b7981ffa32c4b1107f48b79882827c65d41bf1aef568cbbfb9e8dfb2
  wind-extras03.gz=e3c778539aac8cd0eecf0854a0c05cf9fb984cfe0b1b9518ed4bd64731916bb9
  current03.gz=c52a2ceba2ddd13cc4f22d5a7b847ce372f639461db2839e747059127a3380f3
  wind04.gz=a9bc67cf9ef24489dfec37591daae0f5cda427064140acffa56ded93f321b7b7
  wind-extras04.gz=b20cbc911fe1f20d628666c58f7e9780f5912cbe8b7fe5b1b4bb435e49e0b6b5
  current04.gz=12cd851649d96dc18576a50b8f0436733757870a12c7c1e17ba30f1363bd4fd8
  wind05.gz=a7efa9d8953dfbe6ea291c5215719eb8c4720d8634a4fbc55e9c74d8b296f9cb
  wind-extras05.gz=93e2329ec43e6d47ce78d7d326f2da6f1b6931cc24f98767f002f341e1045713
  current05.gz=bd0eaeb75816e806b37e72b28e374fa483003e75712d0f4d4bf4899b103c439b
  wind06.gz=0e129747c688f388e33b0c3eb07ee6a62d330706e920bb1121294f082fd17c47
  wind-extras06.gz=af75c6aa9e5ef26e9ffb81807b953a078f2554aebaadd32779af09ef9b16e843
  current06.gz=b65dca4418489460a7fce164ee34027d1f5bf9f1092dab4f36c131abcab5b1aa
  wind07.gz=83a734c65d83aea64566fe09e9d547f52976f57958d2ffb1d257ad065045d18b
  wind-extras07.gz=414676d66521b6a4e92a4f34ba8e5beb96a36903e435f1425c2256346dc660f2
  current07.gz=c4ab978a28767cc479f157aad5bf704b7a9c9f649bb01ae999a2555118e05b62
  wind08.gz=aef069281e845738a865adcb9a30de7968d3ec618148cead7c585660283d75de
  wind-extras08.gz=0b73570f34f4732538286104d11cac2e902cd86435198305021f82449b01d837
  current08.gz=5326de9d021a6796ccfaf7439eb754358dc69b7c3645aa442a67f51e3a4e897b
  wind09.gz=bf352ddf72df01d8765dc856138f0b8f24cc3c12fd7de3b33a168ed95168b38d
  wind-extras09.gz=4fc92a5e00110ab613acb25bd13bfe702eb91386b1af3f4c79235f73138df745
  current09.gz=c13c0926ed8a48e8fecbe4f2fdacd35f1fe0ac73ebc5d38fceffb9ab26e9c178
  wind10.gz=3dfe7883c12047d6d7eeaa67e6fb11ee498926752a6149120cc104e63eb8e97b
  wind-extras10.gz=da9e08e6f040a9df813405192838156ac801860161319ffdda40f28bf9078ab1
  current10.gz=d6a87f3fa4234e03fe1a134ae4ff03aaf695e2538d03da57157e10929e3d6a5a
  wind11.gz=eec990f110af5679fde62256c25abe94700eedf37e2a6a559e04b29c415939b6
  wind-extras11.gz=20f85ce90c745ef36f5a64d3148d180f608e39ceb49b26bf8009662f7c7e360c
  current11.gz=c97fe0ccffedb6e95ca3e3d3fb9a2b5d2c0b9171e46ac3d68f4668d1554ac23f
  wind12.gz=05a6fdee12ea35846de103a7bc6c5a87483595ae9fefd3d222a3258db59f2306
  wind-extras12.gz=248b93ec8dcc7c182a92ed30a686920fc7eeed576be02c89923110519dc1ec72
  current12.gz=60cea3f125471e7fd981b78fdbfa660c4c2166507598b4ab51ed538a26105408
)

file(MAKE_DIRECTORY "${DEST}")
foreach(entry IN LISTS FILES)
  string(REPLACE "=" ";" parts "${entry}")
  list(GET parts 0 name)
  list(GET parts 1 sha256)
  set(path "${DEST}/${name}")
  if(EXISTS "${path}")
    file(SHA256 "${path}" have)
    if(have STREQUAL sha256)
      continue()
    endif()
  endif()
  message(STATUS "Downloading ${name}")
  file(DOWNLOAD "${BASE_URL}/${name}" "${path}.part"
      EXPECTED_HASH SHA256=${sha256}
      TLS_VERIFY ON
      STATUS status)
  list(GET status 0 code)
  if(NOT code EQUAL 0)
    file(REMOVE "${path}.part")
    message(FATAL_ERROR "Downloading ${name} failed: ${status}")
  endif()
  file(RENAME "${path}.part" "${path}")
endforeach()
message(STATUS "Climatology data is in ${DEST}")
