message(STATUS "Conan: Using CMakeDeps conandeps_legacy.cmake aggregator via include()")
message(STATUS "Conan: It is recommended to use explicit find_package() per dependency instead")

find_package(Boost)
find_package(SFML)
find_package(lz4)
find_package(ZLIB)

set(CONANDEPS_LEGACY  boost::boost  sfml::sfml  LZ4::lz4_static  ZLIB::ZLIB )