#pragma once

#include <cstddef>
#include <cstdint>

#include "core/original.h"
#include "core/original_data/copy.h"
#include "core/original_data/location.h"

namespace nfs::audio {

// Original lookup bodies 0x0083123C and 0x0083132B read this fixed prefix.
struct __attribute__((packed)) CsisLookupDescriptor {
    const char* name;
    std::uint16_t registry_tag;
    std::uint16_t entry_tag;
};

// The lookup writes the matched entry and its raw +8 DWORD. The value can be
// the constructor sentinel -3, so it is not modeled as a pointer.
struct __attribute__((packed, may_alias)) CsisFunctionHandle {
    NfsPtr entry;
    std::uint32_t value;

    // Keep the startup write through a register: the entry word is untouched.
    __attribute__((noipa)) static CsisFunctionHandle* NFS_THISCALL
    InitializeUnresolved(CsisFunctionHandle* storage);

    template <auto Storage>
    static CsisFunctionHandle* InitializeGlobal() {
        return InitializeUnresolved(reinterpret_cast<CsisFunctionHandle*>(Storage.Address()));
    }
};

// The lookup compares the low word and copies the full DWORD to the handle.
struct __attribute__((packed)) CsisLookupEntryPayload {
    std::uint16_t entry_tag;
    std::uint16_t unk_02;
};

// Twelve-byte rows: name at +4, compared tag and returned DWORD at +8.
struct __attribute__((packed)) CsisLookupEntry12 {
    std::uint32_t unk_00;
    const char* name;
    CsisLookupEntryPayload payload;
};

// Sixteen-byte rows: name at +8, compared tag and returned DWORD at +0xC.
struct __attribute__((packed)) CsisLookupEntry16 {
    std::uint8_t unk_00[8];
    const char* name;
    CsisLookupEntryPayload payload;
};

using CsisListenerNotifyFn = void(void* event, void* context);

// Listener nodes form the chain reached through CsisFunctionHandle::entry.
struct __attribute__((packed)) CsisListener {
    NfsPtr next;
    std::uint32_t unk_04;
    CsisListenerNotifyFn* notify;
    NfsPtr context;
};

static_assert(sizeof(CsisLookupDescriptor) == 8);
static_assert(offsetof(CsisLookupDescriptor, name) == 0);
static_assert(offsetof(CsisLookupDescriptor, registry_tag) == 4);
static_assert(offsetof(CsisLookupDescriptor, entry_tag) == 6);

static_assert(sizeof(CsisFunctionHandle) == 8);
static_assert(offsetof(CsisFunctionHandle, entry) == 0);
static_assert(offsetof(CsisFunctionHandle, value) == 4);

static_assert(sizeof(CsisLookupEntryPayload) == 4);
static_assert(offsetof(CsisLookupEntryPayload, entry_tag) == 0);
static_assert(offsetof(CsisLookupEntryPayload, unk_02) == 2);

static_assert(sizeof(CsisLookupEntry12) == 12);
static_assert(offsetof(CsisLookupEntry12, unk_00) == 0);
static_assert(offsetof(CsisLookupEntry12, name) == 4);
static_assert(offsetof(CsisLookupEntry12, payload) == 8);

static_assert(sizeof(CsisLookupEntry16) == 16);
static_assert(offsetof(CsisLookupEntry16, unk_00) == 0);
static_assert(offsetof(CsisLookupEntry16, name) == 8);
static_assert(offsetof(CsisLookupEntry16, payload) == 12);

static_assert(sizeof(CsisListener) == 0x10);
static_assert(offsetof(CsisListener, next) == 0x00);
static_assert(offsetof(CsisListener, unk_04) == 0x04);
static_assert(offsetof(CsisListener, notify) == 0x08);
static_assert(offsetof(CsisListener, context) == 0x0c);

}  // namespace nfs::audio
