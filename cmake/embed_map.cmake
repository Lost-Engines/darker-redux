# Keep the original JPEG in the repository; generate its embedded form only in the build tree.
file(READ "${INPUT}" bytes HEX)
string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
file(WRITE "${OUTPUT}" "#include \"presentation/reference_map_data.h\"\nnamespace darker::presentation {\nstd::span<uint8_t const> reference_map_data() noexcept {\nstatic uint8_t const data[]{${bytes}};\nreturn data;\n}\n}\n")
