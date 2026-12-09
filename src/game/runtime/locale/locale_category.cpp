#include "game/runtime/locale/text_classification.h"
#include "game/runtime/locale/locale_category_registry.h"
#include "game/runtime/locale/locale_category.h"
#include "game/runtime/locale/locale_category_identity.h"
#include "game/runtime/locale/locale_name.h"
#include "game/runtime/locale/state.h"
#include "game/memory/byte_memory.h"
#include "game/memory/runtime_memory.h"
#include "game/string/byte_string.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/file/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <array>
#include <cstddef>


namespace nfs::runtime {
struct __attribute__((may_alias)) LocaleCategoryArguments {
    int category;
    const char* requested;
};
static_assert(sizeof(LocaleCategoryArguments) == 8);
static_assert(offsetof(LocaleCategoryArguments, requested) == 4);

// These three parser outputs and the type array share the native frame.
// The unchecked name ends at the cookie; no extra validation is introduced.
struct __attribute__((may_alias)) LocaleCategoryScratch {
    unsigned char unk_000[0x0c];
    LocaleIdentity savedIdentity;
    unsigned char unk_012[2];
    unsigned short characterTypes[0x7f];
    unsigned char unk_112[0x0a];
    unsigned codePage;
    LocaleIdentity identity;
    unsigned char unk_126[0x16];
    char expanded[0x8c];
    unsigned cookie;
};
static_assert(sizeof(LocaleCategoryScratch) == 0x1cc);
static_assert(offsetof(LocaleCategoryScratch, savedIdentity) == 0x0c);
static_assert(offsetof(LocaleCategoryScratch, characterTypes) == 0x14);
static_assert(offsetof(LocaleCategoryScratch, codePage) == 0x11c);
static_assert(offsetof(LocaleCategoryScratch, identity) == 0x120);
static_assert(offsetof(LocaleCategoryScratch, expanded) == 0x13c);
static_assert(offsetof(LocaleCategoryScratch, cookie) == 0x1c8);
namespace {
constexpr unsigned kCharacterPageCacheSize = 5;

// The locale category installer caches its character table comparison by code page.
struct CharacterPageCache {
    struct Entry {
        unsigned codePage;
        unsigned characterTypesMatch;
    };
    Entry entries[kCharacterPageCacheSize];
};
static_assert(sizeof(CharacterPageCache::Entry) == 8);
static_assert(offsetof(CharacterPageCache::Entry, characterTypesMatch) == 4);
static_assert(sizeof(CharacterPageCache) == 0x28);
static_assert(alignof(CharacterPageCache) == 4);

constexpr unsigned kProbeByteCount = 0x7f;
constinit CharacterPageCache pageCache = {{{0, 1}, {}, {}, {}, {}}};

alignas(4) constexpr auto kProbeBytes = [] {
    std::array<char, kProbeByteCount + 1> bytes{};
    for (unsigned index = 0; index < kProbeByteCount; ++index)
        bytes[index] = static_cast<char>(index + 1);
    return bytes;
}();

alignas(4) constexpr unsigned short kExpectedCharacterTypes[kProbeByteCount + 1] = {
    0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020,
    0x0068, 0x0028, 0x0028, 0x0028, 0x0028, 0x0020, 0x0020, 0x0020,
    0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020,
    0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0048,
    0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010,
    0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0084,
    0x0084, 0x0084, 0x0084, 0x0084, 0x0084, 0x0084, 0x0084, 0x0084,
    0x0084, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010,
    0x0181, 0x0181, 0x0181, 0x0181, 0x0181, 0x0181, 0x0101, 0x0101,
    0x0101, 0x0101, 0x0101, 0x0101, 0x0101, 0x0101, 0x0101, 0x0101,
    0x0101, 0x0101, 0x0101, 0x0101, 0x0101, 0x0101, 0x0101, 0x0101,
    0x0101, 0x0101, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010,
    0x0182, 0x0182, 0x0182, 0x0182, 0x0182, 0x0182, 0x0102, 0x0102,
    0x0102, 0x0102, 0x0102, 0x0102, 0x0102, 0x0102, 0x0102, 0x0102,
    0x0102, 0x0102, 0x0102, 0x0102, 0x0102, 0x0102, 0x0102, 0x0102,
    0x0102, 0x0102, 0x0010, 0x0010, 0x0010, 0x0010, 0x0020, 0x0000,
};

const char* ProbeBytes() {
    return kProbeBytes.data();
}
const unsigned short* ExpectedCharacterTypes() {
    return kExpectedCharacterTypes;
}

using Installer = int();
volatile LocaleCategorySlot& At(int category) {
    return LocaleCategorySlotAt(static_cast<unsigned>(category));
}
volatile unsigned& CategoryWord(int category) {
    return LocaleCategoryHandleAt(static_cast<unsigned>(category));
}
volatile CharacterPageCache& PageCache() {
    return pageCache;
}
volatile CharacterPageCache::Entry& CachedPage(unsigned index) {
    return Opaque(&PageCache().entries[0])[index];
}
volatile unsigned& CharacterPage() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BADB0));
}
volatile unsigned& CollationPage() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BADB4));
}
volatile unsigned& HeadPage() {
    return PageCache().entries[0].codePage;
}
volatile unsigned& HeadTypesMatch() {
    return PageCache().entries[0].characterTypesMatch;
}
} // namespace

// 0x007D3E50 and 0x007E2450 accept the category without installing extra resources.
int LocaleCategory::AcceptWithoutExtraResources() {
    return 0;
}

bool LocaleCategory::PromoteCachedPage() {
    const volatile auto& last = PageCache().entries[kCharacterPageCacheSize - 1];
    unsigned carriedPage = last.codePage;
    unsigned carriedMatch = last.characterTypesMatch;
    for (unsigned index = 0; index < kCharacterPageCacheSize; ++index) {
        // The native page read precedes the entry read on every comparison.
        const unsigned page = CharacterPage();
        if (page == CachedPage(index).codePage) {
            if (index != 0) {
                const unsigned foundPage = CachedPage(index).codePage;
                const unsigned foundMatch = CachedPage(index).characterTypesMatch;
                HeadPage() = foundPage;
                HeadTypesMatch() = foundMatch;
                CachedPage(index).codePage = carriedPage;
                CachedPage(index).characterTypesMatch = carriedMatch;
            }
            return true;
        }
        const unsigned displacedPage = CachedPage(index).codePage;
        const unsigned displacedMatch = CachedPage(index).characterTypesMatch;
        CachedPage(index).codePage = carriedPage;
        CachedPage(index).characterTypesMatch = carriedMatch;
        carriedPage = displacedPage;
        carriedMatch = displacedMatch;
    }
    return false;
}

void LocaleCategory::ClassifyCharacterPage(LocaleCategoryScratch& scratch) {
    // Native 7D39FD reads the character locale before the current code page.
    const unsigned locale = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009BADA0));
    const unsigned page = CharacterPage();
    if (LocaleTextClassification::Classify(1, ProbeBytes(), kProbeByteCount,
            scratch.characterTypes, page, locale, 1) != 0) {
        for (unsigned index = 0; index < kProbeByteCount; ++index)
            scratch.characterTypes[index] = static_cast<unsigned short>(
                scratch.characterTypes[index] & 0x1ffu);
        const int comparison = memory::Compare(scratch.characterTypes,
            ExpectedCharacterTypes(), kProbeByteCount * sizeof(unsigned short));
        HeadTypesMatch() = comparison == 0 ? 1u : 0u;
    } else {
        HeadTypesMatch() = 0;
    }
    HeadPage() = CharacterPage();
}

void LocaleCategory::ConfigureCharacterPage(LocaleCategoryScratch& scratch) {
    CharacterPage() = static_cast<volatile LocaleCategoryScratch&>(scratch).codePage;
    if (!PromoteCachedPage())
        ClassifyCharacterPage(scratch);
    const unsigned match = HeadTypesMatch();
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_00906FF0)) = match;
}

char* LocaleCategory::Publish(const volatile LocaleCategoryArguments& input,
                              LocaleCategoryScratch& scratch, char* allocation) {
    char* const savedName = At(input.category).locale;
    const unsigned savedWord = CategoryWord(input.category);
    // This observable copy is retained even though native never restores it.
    memory::Copy(&scratch.savedIdentity, LocaleIdentityAt(static_cast<unsigned>(input.category)),
                 sizeof(LocaleIdentity));
    const unsigned savedPage = CharacterPage();
    char* const published = str::bytes::Copy(allocation, scratch.expanded);
    At(input.category).locale = published;
    const unsigned word = static_cast<volatile LocaleCategoryScratch&>(scratch).identity.language;
    CategoryWord(input.category) = word;
    memory::Copy(LocaleIdentityAt(static_cast<unsigned>(input.category)), &scratch.identity,
                 sizeof(LocaleIdentity));

    if (input.category == 2)
        ConfigureCharacterPage(scratch);
    if (input.category == 1)
        CollationPage() = static_cast<volatile LocaleCategoryScratch&>(scratch).codePage;

    // Category and installer are loaded after all preceding callbacks.
    Installer* const install = At(input.category).install;
    if (install() != 0) {
        At(input.category).locale = savedName;
        memory::runtime::Release(allocation);
        CategoryWord(input.category) = savedWord;
        CharacterPage() = savedPage;
        return nullptr;
    }
    if (savedName != LocaleState::InvariantName())
        memory::runtime::Release(savedName);
    return At(input.category).locale;
}

char* LocaleCategory::ApplyIncoming(const volatile LocaleCategoryArguments& input,
                                    LocaleCategoryScratch& scratch) {
    // Keep the unused fifth category load before requested, but call the
    // accepted Expand provider through its actual four-word signature.
    const int category = input.category;
    (void)category;
    const char* const requested = input.requested;
    if (LocaleName::Expand(requested, scratch.expanded,
            &scratch.identity, &scratch.codePage) == nullptr)
        return nullptr;
    const char* const current = At(input.category).locale;
    if (str::bytes::Compare(scratch.expanded, current) == 0)
        return At(input.category).locale;
    const unsigned length = str::bytes::Length(scratch.expanded);
    char* const allocation = static_cast<char*>(::nfs::memory::runtime::Allocate(length + 1u));
    if (allocation == nullptr)
        return nullptr;
    return Publish(input, scratch, allocation);
}
} // namespace nfs::runtime
