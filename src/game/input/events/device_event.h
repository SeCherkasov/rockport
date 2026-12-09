#pragma once

#include <cstddef>

namespace nfs::input {

// A device event has a partially initialized payload. The trailing bytes are
// transported without interpreting their representation as C++ values.
struct __attribute__((may_alias)) DeviceEvent {
    union { unsigned vtable; unsigned field_0; };
    union { unsigned device; unsigned field_4; };
    union { unsigned kind; unsigned field_8; };
    union { unsigned controlKind; unsigned field_c; };
    union { unsigned controlIndex; unsigned field_10; };
    union { unsigned tick; unsigned field_14; };
    unsigned char unk_18[0xc];

    void Initialize();
    void Destroy();
    void* Delete(const unsigned& flags);
    DeviceEvent* CopyPayload(const DeviceEvent* source);
};

static_assert(sizeof(DeviceEvent) == 0x24);
static_assert(offsetof(DeviceEvent, vtable) == 0x0);
static_assert(offsetof(DeviceEvent, device) == 0x4);
static_assert(offsetof(DeviceEvent, kind) == 0x8);
static_assert(offsetof(DeviceEvent, controlKind) == 0xc);
static_assert(offsetof(DeviceEvent, controlIndex) == 0x10);
static_assert(offsetof(DeviceEvent, tick) == 0x14);
static_assert(offsetof(DeviceEvent, unk_18) == 0x18);

// The array header is a separate count word immediately before its first
// record. Array iteration and its completed-element cleanup remain external.
struct __attribute__((may_alias)) DeviceEventRecord {
    DeviceEvent event;
    DeviceEventRecord* next;

    void Initialize();
    void* DeleteStorage(const int& flags);
};

static_assert(sizeof(DeviceEventRecord) == 0x28);
static_assert(offsetof(DeviceEventRecord, event) == 0x0);
static_assert(offsetof(DeviceEventRecord, next) == 0x24);

}  // namespace nfs::input
