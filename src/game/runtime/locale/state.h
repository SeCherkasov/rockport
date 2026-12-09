#pragma once

#include <cstddef>
#include "game/runtime/locale/multibyte_state.h"
#include "game/runtime/locale/resources.h"
#include "game/runtime/locale/time_formatting.h"

namespace nfs::runtime {
struct LocaleConversion;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace locale_state_data { extern char invariantName[8]; }
#endif
// Prefixes of independently allocated shared blocks; their full sizes vary.
struct __attribute__((may_alias)) LocaleSharedReference {
    unsigned referenceCount;
};

struct __attribute__((may_alias)) LocaleRecord {
    unsigned referenceCount;
    unsigned unk_04;
    unsigned unk_08;
    unsigned char unk_0c[8];
    unsigned caseMapping;
    unsigned char unk_18[0x14];
    LocaleSharedReference* sharedDataReferences;
    LocaleSharedReference* sharedStringsReferences;
    LocaleSharedReference* sharedSlotsReferences;
    LocaleConversion* conversion;
    void* sharedData;
    LocaleSharedReference* characterReferences;
    char* characterAllocationInterior;
    const unsigned short* characterClasses;
    TimeLocale* tableReferences;
    LocaleTableReference* tableStorage;
};
static_assert(sizeof(LocaleRecord) == 0x54);
static_assert(offsetof(LocaleRecord, unk_04) == 4);
static_assert(offsetof(LocaleRecord, unk_08) == 8);
static_assert(offsetof(LocaleRecord, caseMapping) == 0x14);
static_assert(offsetof(LocaleRecord, sharedDataReferences) == 0x2c);
static_assert(offsetof(LocaleRecord, sharedStringsReferences) == 0x30);
static_assert(offsetof(LocaleRecord, sharedSlotsReferences) == 0x34);
static_assert(offsetof(LocaleRecord, conversion) == 0x38);
static_assert(offsetof(LocaleRecord, sharedData) == 0x3c);
static_assert(offsetof(LocaleRecord, characterReferences) == 0x40);
static_assert(offsetof(LocaleRecord, characterAllocationInterior) == 0x44);
static_assert(offsetof(LocaleRecord, characterClasses) == 0x48);
static_assert(offsetof(LocaleRecord, tableReferences) == 0x4c);
static_assert(offsetof(LocaleRecord, tableStorage) == 0x50);
static_assert(offsetof(LocaleTableReference, referenceCount) == offsetof(TimeLocale, reserved));

// Borrowed view at thread-runtime +0x60; neither pointer owns its allocation.
struct __attribute__((may_alias)) ThreadLocaleSnapshot {
    CodePageRecord* codePage;
    LocaleRecord* locale;
};
static_assert(sizeof(ThreadLocaleSnapshot) == 8);
static_assert(offsetof(ThreadLocaleSnapshot, locale) == 4);

struct LocaleSelectionArguments;

class LocaleState {
public:
    static volatile ThreadLocaleSnapshot& ThreadSnapshot();
    // Borrow the current locale, refreshing the thread snapshot when needed.
    static LocaleRecord* Current();
    static LocaleRecord* Invariant();
    static char* InvariantName();
    // Most native consumers reread publication around callbacks. The two
    // simple snapshot comparisons use the original nonvolatile access.
    static LocaleRecord* Published();
    static LocaleRecord* PublishedSnapshot();
    // The caller owns runtime lock 12.
    static void PublishUnlocked(LocaleRecord* record);
    static LocaleRecord* Refresh();
    // The caller already owns runtime lock 12.
    static LocaleRecord* ResetThreadSnapshotUnlocked();
    static CodePageRecord* RefreshCodePage();
    static void Release(LocaleRecord* locale);
    static char* SetLocale(int category, const char* wanted);
private:
    static char* SelectIncoming(const volatile LocaleSelectionArguments& arguments);
};
}  // namespace nfs::runtime
