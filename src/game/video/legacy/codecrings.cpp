#include "core/hook.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/original.h"
#include "game/video/legacy/class_008c27c0.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Small pieces of the movie codecs (0x007F9173..0x007FB0F9, see
// video/codecs.cpp): the two-word rings the frame lists are made of (next
// at +0x00, prev at +0x04; the ring heads are the same two words), the
// allocator object of table 0x008C27B8 (MyAllocator: Alloc 0x007FA2B8,
// then Free, AddRef, Release and the deleting destructor below) and
// relays into the free hook kept at 0x00909E58. None of these has a direct
// caller left in the image; the ones named in a table say so. Belongs next
// to video/codecs.cpp and video/codecs2.cpp.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// The free hook at 0x00909E58: cdecl, one word.
using Free7f9d29Fn = void(void* block);

}  // namespace

// 0x007F9A68, 17 bytes. Constructor: +0x04 and +0x08 cleared, table
// 0x008C27A0 at +0x00; answers the object. Thiscall, `ret`.
void* NFS_THISCALL Construct_7f9a68(void* self) {
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008C279C, __builtin_offsetof(::nfs::copy::Rdata_008C279C, field_04));
    return self;
}

// 0x007F9C49, 24 bytes. Links `this` into a ring right after `where`
// (where->next's prev and where->next become `this`); answers `this`.
// Thiscall, `ret 0x4`.
void* NFS_THISCALL LinkAfter_7f9c49(void* self, void* where) {
    void* const next = At<void*>(where, 0x0);
    At<void*>(where, 0x0) = self;
    At<void*>(next, 0x4) = self;
    At<void*>(self, 0x4) = where;
    At<void*>(self, 0x0) = next;
    return self;
}

// 0x007F9C61, 25 bytes. Links `this` into a ring right before `where`;
// answers `this`. Thiscall, `ret 0x4`.
void* NFS_THISCALL LinkBefore_7f9c61(void* self, void* where) {
    void* const prev = At<void*>(where, 0x4);
    At<void*>(prev, 0x0) = self;
    At<void*>(where, 0x4) = self;
    At<void*>(self, 0x4) = prev;
    At<void*>(self, 0x0) = where;
    return self;
}

// 0x007F9C82, 6 bytes. An empty ring: both words point at `this`; eax is
// not written. Thiscall, `ret`.
void NFS_THISCALL MakeEmpty_7f9c82(void* self) {
    At<void*>(self, 0x0) = self;
    At<void*>(self, 0x4) = self;
}

// 0x007F9C93 (Back 0, 22 bytes), 0x007FA252 and 0x007FA9EE (Back 8, 25
// bytes, byte for byte the same): the link pushed at the front of the
// ring whose head is `this`; answers the link less Back -- the record the
// link sits at +0x08 of. Thiscall, `ret 0x4`.
template <unsigned Back>
void* NFS_THISCALL PushFront_7f9c93(void* self, void* link) {
    void* const next = At<void*>(self, 0x0);
    At<void*>(self, 0x0) = link;
    At<void*>(next, 0x4) = link;
    At<void*>(link, 0x4) = self;
    At<void*>(link, 0x0) = next;
    return static_cast<unsigned char*>(link) - Back;
}

// 0x007F9CA9 (Back 0, 23 bytes) and 0x007FAA07 (Back 8, 26 bytes): the
// link pushed at the back of the ring whose head is `this`; answers the
// link less Back. Thiscall, `ret 0x4`.
template <unsigned Back>
void* NFS_THISCALL PushBack_7f9ca9(void* self, void* link) {
    void* const prev = At<void*>(self, 0x4);
    At<void*>(prev, 0x0) = link;
    At<void*>(self, 0x4) = link;
    At<void*>(link, 0x4) = prev;
    At<void*>(link, 0x0) = self;
    return static_cast<unsigned char*>(link) - Back;
}

// 0x007F9D29 and 0x007FA3F4, 10 bytes each: a frame and a tail jump into
// the free hook. Cdecl, the hook's own `ret`.
void Free_7f9d29(void* block) {
    ::nfs::video::MovieReleaseHook<Free7f9d29Fn>()(block);
}

// 0x007F9E48, 58 bytes. Slot 7 of table 0x008C2850. Drops one use of the
// frame `node` (the count at +0x10, compared signed); while uses remain
// the frame is answered. On the last one the frame's link at +0x08 leaves
// its ring, both its words become the poison 0xB, and it is pushed at the
// back of the ring headed at +0x2C of `this`; the link is answered.
// Thiscall, `ret 0x4`.
void* NFS_THISCALL Retire_7f9e48(void* self, void* node) {
    --At<int>(node, 0x10);
    if (At<int>(node, 0x10) > 0) {
        return node;
    }
    unsigned char* const link = static_cast<unsigned char*>(node) + 0x8;
    void* const next = At<void*>(link, 0x0);
    void* const prev = At<void*>(link, 0x4);
    At<void*>(prev, 0x0) = next;
    At<void*>(next, 0x4) = prev;
    At<void*>(link, 0x0) = reinterpret_cast<void*>(0xbu);
    At<void*>(link, 0x4) = reinterpret_cast<void*>(0xbu);
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x2c;
    void* const tail = At<void*>(self, 0x30);
    At<void*>(tail, 0x0) = link;
    At<void*>(head, 0x4) = link;
    At<void*>(link, 0x4) = tail;
    At<void*>(link, 0x0) = head;
    return link;
}

// 0x007FA220 (3; answers `this`, 11 bytes) and 0x007FAA39 (7; answers the
// value, 9 bytes): both words of `this` set to the poison value.
// Thiscall, `ret`.
void* NFS_THISCALL Poison3_7fa220(void* self) {
    At<unsigned>(self, 0x0) = 3;
    At<unsigned>(self, 0x4) = 3;
    return self;
}

unsigned NFS_THISCALL Poison7_7faa39(void* self) {
    At<unsigned>(self, 0x0) = 7;
    At<unsigned>(self, 0x4) = 7;
    return 7;
}

// 0x007FA2F6, 26 bytes. Slot 3 of the allocator table 0x008C27B8
// (Free): the block's size word sits just below it; the size is taken off
// the running total at +0x0C and the whole block goes to the free hook.
// The second stack word is not read. Thiscall, `ret 0x8`.
void NFS_THISCALL Free_7fa2f6(void* self, void* block, unsigned) {
    unsigned* const head = static_cast<unsigned*>(block) - 1;
    At<unsigned>(self, 0xc) -= *head;
    ::nfs::video::MovieReleaseHook<Free7f9d29Fn>()(head);
}

// 0x007FA310, 7 bytes. Slot 4 of 0x008C27B8 (AddRef): the count at +0x04
// goes up and is answered, read back from the field. Thiscall, `ret`.
unsigned NFS_THISCALL AddRef_7fa310(void* self) {
    auto* const obj = static_cast<::nfs::video::Class_008C27C0*>(self);
    ++obj->field_4;
    return obj->field_4;
}

// The deleting destructor, slot 4 of the object's own table: thiscall,
// one word.
using Delete7fa317Fn = void NFS_THISCALL(void* self, unsigned flags);

// 0x007FA317, 20 bytes. Slot 5 of 0x008C27B8 (Release): the count at
// +0x04 goes down; at zero the object deletes itself (slot 0x10 with 1).
// The count is answered, read back from the field after that call as the
// original does. Thiscall, `ret`.
unsigned NFS_THISCALL Release_7fa317(void* self) {
    auto* const obj = static_cast<::nfs::video::Class_008C27C0*>(self);
    if (--obj->field_4 == 0) {
        Slot<Delete7fa317Fn>(self, 0x10)(self, 1u);
    }
    return obj->field_4;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9a68, nfs::video::Construct_7f9a68);
NFS_DIAGNOSTIC_CODE(0x007f9a68, nfs::video::Construct_7f9a68);
NFS_BIND_CODE(0x007f9c49, nfs::video::LinkAfter_7f9c49);
NFS_DIAGNOSTIC_CODE(0x007f9c49, nfs::video::LinkAfter_7f9c49);
NFS_BIND_CODE(0x007f9c61, nfs::video::LinkBefore_7f9c61);
NFS_DIAGNOSTIC_CODE(0x007f9c61, nfs::video::LinkBefore_7f9c61);
NFS_BIND_CODE(0x007f9c82, nfs::video::MakeEmpty_7f9c82);
NFS_DIAGNOSTIC_CODE(0x007f9c82, nfs::video::MakeEmpty_7f9c82);
NFS_BIND_CODE(0x007f9c93, nfs::video::PushFront_7f9c93<0u>);
NFS_DIAGNOSTIC_CODE(0x007f9c93, nfs::video::PushFront_7f9c93<0u>);
NFS_BIND_CODE(0x007f9ca9, nfs::video::PushBack_7f9ca9<0u>);
NFS_DIAGNOSTIC_CODE(0x007f9ca9, nfs::video::PushBack_7f9ca9<0u>);
NFS_BIND_CODE(0x007f9d29, nfs::video::Free_7f9d29);
NFS_DIAGNOSTIC_CODE(0x007f9d29, nfs::video::Free_7f9d29);
NFS_BIND_CODE(0x007f9e48, nfs::video::Retire_7f9e48);
NFS_DIAGNOSTIC_CODE(0x007f9e48, nfs::video::Retire_7f9e48);
NFS_BIND_CODE(0x007fa220, nfs::video::Poison3_7fa220);
NFS_DIAGNOSTIC_CODE(0x007fa220, nfs::video::Poison3_7fa220);
NFS_BIND_CODE(0x007f9c1d, nfs::video::Poison3_7fa220);
NFS_DIAGNOSTIC_CODE(0x007f9c1d, nfs::video::Poison3_7fa220);
NFS_BIND_CODE(0x007fa9bc, nfs::video::Poison3_7fa220);
NFS_DIAGNOSTIC_CODE(0x007fa9bc, nfs::video::Poison3_7fa220);
NFS_BIND_CODE(0x007fa252, nfs::video::PushFront_7f9c93<8u>);
NFS_DIAGNOSTIC_CODE(0x007fa252, nfs::video::PushFront_7f9c93<8u>);
NFS_BIND_CODE(0x007fa2f6, nfs::video::Free_7fa2f6);
NFS_DIAGNOSTIC_CODE(0x007fa2f6, nfs::video::Free_7fa2f6);
NFS_BIND_CODE(0x007fa310, nfs::video::AddRef_7fa310);
NFS_DIAGNOSTIC_CODE(0x007fa310, nfs::video::AddRef_7fa310);
NFS_BIND_CODE(0x007fa317, nfs::video::Release_7fa317);
NFS_DIAGNOSTIC_CODE(0x007fa317, nfs::video::Release_7fa317);
NFS_BIND_CODE(0x007fa3f4, nfs::video::Free_7f9d29);
NFS_DIAGNOSTIC_CODE(0x007fa3f4, nfs::video::Free_7f9d29);
NFS_BIND_CODE(0x007fa9ee, nfs::video::PushFront_7f9c93<8u>);
NFS_DIAGNOSTIC_CODE(0x007fa9ee, nfs::video::PushFront_7f9c93<8u>);
NFS_BIND_CODE(0x007faa07, nfs::video::PushBack_7f9ca9<8u>);
NFS_DIAGNOSTIC_CODE(0x007faa07, nfs::video::PushBack_7f9ca9<8u>);
NFS_BIND_CODE(0x007faa39, nfs::video::Poison7_7faa39);
NFS_DIAGNOSTIC_CODE(0x007faa39, nfs::video::Poison7_7faa39);
NFS_BIND_CODE(0x007f9c28, nfs::video::Poison7_7faa39);
NFS_DIAGNOSTIC_CODE(0x007f9c28, nfs::video::Poison7_7faa39);
NFS_BIND_CODE(0x007fa9c7, nfs::video::Poison7_7faa39);
NFS_DIAGNOSTIC_CODE(0x007fa9c7, nfs::video::Poison7_7faa39);
