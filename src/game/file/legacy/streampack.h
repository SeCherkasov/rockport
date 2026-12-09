#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::file {

// 0x00506930 clears 0x44 bytes, initializes the links/name/request and
// reference count. 0x00506A60 reloads links and resource pointers after
// callbacks. This prefix does not limit callback-owned objects or lists.
struct StreamPackPrefix {
    void* next;
    void* previous;
    const char* name;
    uint16_t field_0C;
    uint8_t loading;
    uint8_t unk_0F;
    void* request;
    uint32_t ready;
    uint32_t field_18;
    void* buffer;
    void* resource;
    void* records;
    int32_t record_count;
    int32_t pending;
    uint32_t entry_count;
    uint32_t byte_count;
    uint32_t references;
    uint8_t unk_3C[4];
    void* texture_header;
};
// 0x00501050 advances records by 0x18; 0x00500F40 decrements the WORD
// reference count and reloads flags after waiting for rendering.
struct __attribute__((may_alias)) StreamEntryPrefix {
    uint32_t key;
    uint32_t order;
    uint32_t byte_count;
    uint32_t field_0C;
    uint8_t unk_10;
    uint8_t flags;
    uint16_t references;
    void* data;
};
// 0x00506930 allocates this request; 0x004FB5A0 saves context and callback
// before freeing it, clears the pack's pointer and calls the saved function.
using StreamRequestDoneFn = void(void* context);
struct StreamRequestPrefix {
    int32_t size;
    uint32_t unk_04;
    StreamRequestDoneFn* done;
    void* context;
};
static_assert(sizeof(void*) == 4);
static_assert(sizeof(StreamPackPrefix) == 0x44);
static_assert(sizeof(StreamEntryPrefix) == 0x18);
static_assert(sizeof(StreamRequestPrefix) == 0x10);
static_assert(offsetof(StreamPackPrefix, next) == 0x0);
static_assert(offsetof(StreamPackPrefix, previous) == 0x4);
static_assert(offsetof(StreamPackPrefix, name) == 0x8);
static_assert(offsetof(StreamPackPrefix, field_0C) == 0xC);
static_assert(offsetof(StreamPackPrefix, loading) == 0xE);
static_assert(offsetof(StreamPackPrefix, request) == 0x10);
static_assert(offsetof(StreamPackPrefix, ready) == 0x14);
static_assert(offsetof(StreamPackPrefix, field_18) == 0x18);
static_assert(offsetof(StreamPackPrefix, buffer) == 0x1C);
static_assert(offsetof(StreamPackPrefix, resource) == 0x20);
static_assert(offsetof(StreamPackPrefix, records) == 0x24);
static_assert(offsetof(StreamPackPrefix, record_count) == 0x28);
static_assert(offsetof(StreamPackPrefix, pending) == 0x2C);
static_assert(offsetof(StreamPackPrefix, entry_count) == 0x30);
static_assert(offsetof(StreamPackPrefix, byte_count) == 0x34);
static_assert(offsetof(StreamPackPrefix, references) == 0x38);
static_assert(offsetof(StreamPackPrefix, texture_header) == 0x40);
static_assert(offsetof(StreamEntryPrefix, key) == 0x0);
static_assert(offsetof(StreamEntryPrefix, order) == 0x4);
static_assert(offsetof(StreamEntryPrefix, byte_count) == 0x8);
static_assert(offsetof(StreamEntryPrefix, field_0C) == 0xC);
static_assert(offsetof(StreamEntryPrefix, flags) == 0x11);
static_assert(offsetof(StreamEntryPrefix, references) == 0x12);
static_assert(offsetof(StreamEntryPrefix, data) == 0x14);
static_assert(offsetof(StreamRequestPrefix, size) == 0x0);
static_assert(offsetof(StreamRequestPrefix, done) == 0x8);
static_assert(offsetof(StreamRequestPrefix, context) == 0xC);

}  // namespace nfs::file
