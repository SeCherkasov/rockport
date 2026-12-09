#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/audio/legacy/csis_handle.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>
#include <cstdint>

namespace nfs::audio {

// Both native leaves (0x00830EED and 0x00830EF7) initialize only the value.
CsisFunctionHandle* NFS_THISCALL CsisFunctionHandle::InitializeUnresolved(
    CsisFunctionHandle* storage) {
    storage->value = static_cast<std::uint32_t>(-3);
    return storage;
}

struct __attribute__((may_alias)) MessageBankDirectoryLookup::Incoming {
    unsigned output;
    unsigned descriptor;
    unsigned tableScratch;
    unsigned tableOffset;
    unsigned countOffset;
};
static_assert(sizeof(MessageBankDirectoryLookup::Incoming) == 20);
static_assert(offsetof(MessageBankDirectoryLookup::Incoming, tableScratch) == 8);
static_assert(offsetof(MessageBankDirectoryLookup::Incoming, tableOffset) == 12);
static_assert(offsetof(MessageBankDirectoryLookup::Incoming, countOffset) == 16);

namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short Half __attribute__((may_alias));
static_assert(sizeof(Word) == 4 && sizeof(Half) == 2);

struct __attribute__((packed, may_alias)) DirectoryHeader {
    unsigned char unk_00[10];
    unsigned short functionCount;
    unsigned short recordCount;
    unsigned short extendedCount;
    unsigned short registryTag;
    unsigned short unk_12;
    unsigned functions;
    unsigned records;
    unsigned extendedRecords;
    unsigned next;
};
static_assert(sizeof(DirectoryHeader) == 0x24);
static_assert(offsetof(DirectoryHeader, functionCount) == 0x0a);
static_assert(offsetof(DirectoryHeader, recordCount) == 0x0c);
static_assert(offsetof(DirectoryHeader, extendedCount) == 0x0e);
static_assert(offsetof(DirectoryHeader, registryTag) == 0x10);
static_assert(offsetof(DirectoryHeader, functions) == 0x14);
static_assert(offsetof(DirectoryHeader, records) == 0x18);
static_assert(offsetof(DirectoryHeader, extendedRecords) == 0x1c);
static_assert(offsetof(DirectoryHeader, next) == 0x20);

struct __attribute__((packed, may_alias)) LookupKey {
    unsigned name;
    unsigned short registryTag;
    unsigned short entryTag;
};
static_assert(sizeof(LookupKey) == sizeof(CsisLookupDescriptor));
static_assert(offsetof(LookupKey, registryTag) == offsetof(CsisLookupDescriptor, registry_tag));
static_assert(offsetof(LookupKey, entryTag) == offsetof(CsisLookupDescriptor, entry_tag));

template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const volatile LookupKey& Key(unsigned address) { return At<LookupKey>(address); }
const volatile DirectoryHeader& Directory(unsigned node) {
    return At<DirectoryHeader>(node - 0x20u);
}

// Native compares two unsigned bytes per turn; the first difference decides.
__attribute__((optimize("no-tree-loop-distribute-patterns")))
int CompareNames(unsigned left, unsigned right) {
    for (;;) {
        const unsigned first = At<unsigned char>(left);
        const unsigned otherFirst = At<unsigned char>(right);
        if (first != otherFirst) { return first < otherFirst ? -1 : 1; }
        if (first == 0) { return 0; }
        const unsigned second = At<unsigned char>(left + 1u);
        const unsigned otherSecond = At<unsigned char>(right + 1u);
        if (second != otherSecond) { return second < otherSecond ? -1 : 1; }
        left += 2u;
        right += 2u;
        if (second == 0) { return 0; }
    }
}

unsigned FirstDirectory() { return At<Word>(NFS_AT(bss_009C29E4)); }

// The output store can alias the matched row. Its payload must be read after
// publishing the pointer, using the table scratch reloaded from the real frame.
int PublishMatch(volatile MessageBankDirectoryLookup::Incoming& input,
                 unsigned index, unsigned stride, unsigned payloadOffset) {
    const unsigned entry = input.tableScratch + index * stride;
    const unsigned output = input.output;
    At<Word>(output) = entry;
    const unsigned payload = At<Word>(entry + payloadOffset);
    At<Word>(output + offsetof(CsisFunctionHandle, value)) = payload;
    return 0;
}

template<bool Extended>
int LookupRows(volatile MessageBankDirectoryLookup::Incoming& input) {
    constexpr unsigned stride = Extended ? sizeof(CsisLookupEntry16) : sizeof(CsisLookupEntry12);
    constexpr unsigned nameOffset = Extended ? offsetof(CsisLookupEntry16, name) : offsetof(CsisLookupEntry12, name);
    constexpr unsigned payloadOffset = Extended ? offsetof(CsisLookupEntry16, payload) : offsetof(CsisLookupEntry12, payload);
    unsigned descriptor = input.descriptor;
    bool everyDirectory = false;
    for (;;) {
        unsigned node = FirstDirectory();
        while (node != 0) {
            unsigned table;
            unsigned count;
            unsigned wantedRegistry;
            unsigned registry;
            if constexpr (Extended) {
                table = At<Word>(node + input.tableOffset - 0x20u);
                count = At<Half>(node + input.countOffset - 0x20u);
                wantedRegistry = Key(descriptor).registryTag;
                registry = Directory(node).registryTag;
            } else {
                count = At<Half>(node + input.countOffset - 0x20u);
                const unsigned tableOffset = input.tableOffset;
                wantedRegistry = Key(descriptor).registryTag;
                registry = Directory(node).registryTag;
                table = At<Word>(node + tableOffset - 0x20u);
            }
            // This is a write to native S+12, even for a directory skipped by
            // the tag test. It may change the key or the directory itself.
            input.tableScratch = table;
            if (registry == wantedRegistry || everyDirectory) {
                unsigned entry = table;
                for (unsigned index = 0; index < count; ++index, entry += stride) {
                    const unsigned wantedTag = Key(descriptor).entryTag;
                    const unsigned entryTag = At<Half>(entry + payloadOffset);
                    if (wantedTag != entryTag) { continue; }
                    const unsigned name = At<Word>(entry + nameOffset);
                    const unsigned wantedName = Key(descriptor).name;
                    if (CompareNames(wantedName, name) == 0) {
                        return PublishMatch(input, index, stride, payloadOffset);
                    }
                    descriptor = input.descriptor;
                }
            }
            node = Directory(node).next;
        }
        if (everyDirectory) { return -5; }
        everyDirectory = true;
    }
}
} // namespace

int MessageBankDirectoryLookup::CompactIncoming(volatile Incoming& input) {
    return LookupRows<false>(input);
}
int MessageBankDirectoryLookup::ExtendedIncoming(volatile Incoming& input) {
    return LookupRows<true>(input);
}

int NFS_THISCALL MessageBankDirectoryLookup::FindFunction(void* output, const void* descriptor) {
    Incoming input{reinterpret_cast<unsigned>(output), reinterpret_cast<unsigned>(descriptor),
        0, offsetof(DirectoryHeader, functions), offsetof(DirectoryHeader, functionCount)};
    return CompactIncoming(input);
}
int NFS_THISCALL MessageBankDirectoryLookup::FindRecord(void* output, const void* descriptor) {
    Incoming input{reinterpret_cast<unsigned>(output), reinterpret_cast<unsigned>(descriptor),
        0, offsetof(DirectoryHeader, records), offsetof(DirectoryHeader, recordCount)};
    return CompactIncoming(input);
}
int NFS_THISCALL MessageBankDirectoryLookup::FindExtendedRecord(void* output, const void* descriptor) {
    Incoming input{reinterpret_cast<unsigned>(output), reinterpret_cast<unsigned>(descriptor),
        0, offsetof(DirectoryHeader, extendedRecords), offsetof(DirectoryHeader, extendedCount)};
    return ExtendedIncoming(input);
}
} // namespace nfs::audio
