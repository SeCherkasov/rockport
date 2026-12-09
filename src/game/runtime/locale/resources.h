#pragma once

#include <cstddef>

namespace nfs::runtime {
// The owned string slots accessed by the numeric and monetary locale loaders.
// The remaining formatting bytes follow this prefix and are not touched here.
struct __attribute__((may_alias)) LocaleSharedData {
    void* numericStrings[3];
    void* monetaryStrings[7];

    static void ReleaseNumericStrings(LocaleSharedData* record);
    static void ReleaseMonetaryStrings(LocaleSharedData* record);
};
static_assert(sizeof(LocaleSharedData) == 0x28);
static_assert(offsetof(LocaleSharedData, monetaryStrings) == 0x0c);

// The table stores 43 independently allocated texts and its shared count.
// Releasing texts does not release the table itself or clear its fields.
struct __attribute__((may_alias)) LocaleTableReference {
    void* texts[43];
    unsigned char unk_ac[8];
    unsigned referenceCount;

    static void ReleaseTexts(LocaleTableReference* table);
};
static_assert(offsetof(LocaleTableReference, unk_ac) == 0xac);
static_assert(offsetof(LocaleTableReference, referenceCount) == 0xb4);
static_assert(sizeof(LocaleTableReference) == 0xb8);
}  // namespace nfs::runtime
