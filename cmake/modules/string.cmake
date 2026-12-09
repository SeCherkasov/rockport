# string game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/string/escaped_fields.cpp
    src/game/string/numbers/float_text.cpp
    src/game/string/numbers/format_callbacks.cpp
    src/game/string/numbers/float_digits.cpp
    src/game/string/numbers/float_binary.cpp
    src/game/string/numbers/extended_arithmetic.cpp
    src/game/string/numbers/extended_power.cpp
    src/game/string/numbers/integer_parser.cpp
    src/game/string/numbers/integer_text.cpp
    src/game/string/game_string.cpp
    src/game/string/game_string_storage.cpp
    src/game/string/locale/text.cpp
    src/game/string/formatting/wide_formatter.cpp
    src/game/string/formatting/wide_writer.cpp
    src/game/string/formatting/wide_destination.cpp
    src/game/string/formatting/arguments.cpp
    src/game/string/formatting/writer.cpp
    src/game/string/formatting/formatter.cpp
    src/game/string/formatting/destinations.cpp
    src/game/string/formatting/entries.cpp
    src/game/string/byte_string.cpp
    src/game/string/byte_substring_search.cpp
    src/game/string/byte_set_search.cpp
    src/game/string/byte_algorithms.cpp
    src/game/string/byte_entries.cpp
    src/game/string/bbufferedputchar.cpp
    src/game/string/shared_string_pool.cpp
    src/game/string/bstrcpydup1.cpp
    src/game/string/charleaves.cpp
    src/game/string/copynameinto.cpp
    src/game/string/digitfield.cpp
    src/game/string/duration.cpp
    src/game/string/search_operations.cpp
    src/game/string/format.cpp
    src/game/string/hexdigit.cpp
    src/game/string/hexdump.cpp
    src/game/string/indexofkey.cpp
    src/game/string/parseint.cpp
    src/game/string/passflags.cpp
    src/game/string/reportdebugtext.cpp
    src/game/string/string.cpp
    src/game/string/stuffstr.cpp
    src/game/string/textsize.cpp
    src/game/string/widen.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/string/numbers/number_list.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/string/numbers/decimal_scanner.cpp
    src/game/string/numbers/binary_narrowing.cpp
)

list(APPEND nfs_data_sources
    src/game/string/original_data/rdata.cpp
)
