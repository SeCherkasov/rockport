# text game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/text/game_language.cpp
    src/game/text/locale_tags.cpp
    src/game/text/charset.cpp
    src/game/text/handletextkey.cpp
    src/game/text/lineeditor.cpp
    src/game/text/localized_text.cpp
)

list(APPEND nfs_data_sources
    src/game/text/original_data/bss.cpp
)
