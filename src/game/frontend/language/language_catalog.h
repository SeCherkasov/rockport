#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::frontend::language {

// The five physical words in the existing ten-record language catalog.
struct __attribute__((may_alias)) LanguageRecord {
    unsigned key;
    const void* name;
    const void* chunkPath;
    void* resourceSet;
    const void* encoding;
};
static_assert(sizeof(LanguageRecord) == 0x14);
static_assert(offsetof(LanguageRecord, name) == 4);
static_assert(offsetof(LanguageRecord, chunkPath) == 8);
static_assert(offsetof(LanguageRecord, resourceSet) == 0xc);
static_assert(offsetof(LanguageRecord, encoding) == 0x10);

namespace detail {
struct LanguageChunkSize {
    std::uint32_t key;
    std::int32_t bytes;
};

struct LanguageTextureChunkGroups {
    std::uint32_t keys[3][8];
    std::uint32_t loaded[3];
};
static_assert(offsetof(LanguageTextureChunkGroups, loaded) == 0x60);
static_assert(sizeof(LanguageTextureChunkGroups) == 0x6c);

struct LanguageCatalogStorage {
    LanguageChunkSize chunkSizes[11];
    LanguageTextureChunkGroups textureChunks;
    std::uint32_t encodingWords[10];
    std::uint32_t reserved;
    LanguageRecord records[10];
};
static_assert(offsetof(LanguageCatalogStorage, textureChunks) == 0x58);
static_assert(offsetof(LanguageCatalogStorage, encodingWords) == 0xc4);
static_assert(offsetof(LanguageCatalogStorage, records) == 0xf0);
static_assert(sizeof(LanguageCatalogStorage) == 0x1b8);

LanguageCatalogStorage& CatalogStorage();
}  // namespace detail

class LanguageCatalog {
public:
    static LanguageRecord* Find(unsigned key);
    static const char* NameForKey(unsigned key);
    static void Select(unsigned key);

private:
    static void ReleaseCurrent(unsigned previous);
    static unsigned SelectChanged(unsigned wanted, unsigned previous)
        __attribute__((noipa, force_align_arg_pointer));
    static void SynchronizeSelection();
    static void RefreshActiveText();
};

}  // namespace nfs::frontend::language
