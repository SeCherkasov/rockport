#pragma once

#include "core/original_data/shared/camera_support_tables.h"

#include "game/array/road_array_tables.h"
#include "game/audio/state/sound_dispatch_tables.h"

#include "core/original_data/location.h"
#include "game/array/policy_base_tables.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/camera/original_data/objects.h"
#include "game/car/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original.h"

// The destructor of the array release.cpp gives storage back for.
//
// It is the same four fields and the same three steps — empty the count, hand
// the elements back through the container's deallocate, null the pointers — and
// then two things a destructor does that a release does not. It writes its own
// vtable into the object on the way in, and the base class's on the way out.
// Both are ordinary C++: while a destructor body runs, the object is of that
// class and not of the class it was constructed as, and when the body is done
// the base's destructor takes over and the object becomes the base.
//
// The deallocate is not read out of the object here. MSVC knows the dynamic
// type inside a destructor, so it devirtualised the call and reads the slot
// straight out of the vtable it just wrote — `call ds:[vtable+8]`. That is the
// only reason the vtable address has to be a compile-time constant here, and it
// is why each of the forty-three instantiations carries its own pair rather
// than sharing one implementation.
//
// The primary template omits the original exception frame. Specializations
// retain independently proved physical SEH boundaries; the remaining
// instantiations need their own callback and exception evidence.

namespace nfs::array {
namespace detail {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// Slot two of the vtable: deallocate(elements, capacity).
using DeallocateFn = void NFS_THISCALL(void* self, void* elements,
                                       unsigned capacity);
}  // namespace detail

// The pair of vtables one instantiation destroys between.
template <class T>
void NFS_THISCALL Destroy(void* self) {
    detail::At<unsigned>(self, 0x0) = T::kVtable.Address();

    if (detail::At<int>(self, 0xc) > 0) {
        detail::At<unsigned>(self, 0xc) = 0;
    }

    void* const elements = detail::At<void*>(self, 0x4);
    if (elements != nullptr) {
        (*reinterpret_cast<detail::DeallocateFn**>(T::kVtable.Address() + 8))(
            self, elements, detail::At<unsigned>(self, 0x8));
        detail::At<void*>(self, 0x4) = nullptr;
        detail::At<unsigned>(self, 0x8) = 0;
        detail::At<unsigned>(self, 0xc) = 0;
    }

    detail::At<unsigned>(self, 0x0) = T::kBaseVtable.Address();
}


struct Vtables_42c990 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(array42c990Table);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00890EC8);
};
struct Vtables_42cbf0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(roadCellArrayTable);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00890EC8, 0x18);
};
struct Vtables_42cc70 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008915B8);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00890EC8, 0x30);
};
struct Vtables_480940 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00895028);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(cameraWordArrayPolicyDispatch);
};

// This existing instantiation retains its original physical EH/call boundary.
template <>
void NFS_THISCALL Destroy<Vtables_480940>(void* self);
struct Vtables_4809b0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00895028, 0x18);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(cameraSecondaryArrayPolicyDispatch);
};
struct Vtables_4c6540 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00897588, 0x44);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00896EA0, 0x7c);
};
struct Vtables_4c8f80 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00897588, 0x5c);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00896EA0, 0x34);
};
struct Vtables_4c8ff0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00897588, 0x74);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00896EA0, 0x4c);
};
struct Vtables_4c9240 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00897588, 0x8c);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00896EA0, 0x64);
};
struct Vtables_4c92b0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00897588, 0xa4);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00896EA0, 0x94);
};
struct Vtables_4c9320 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_00897588, 0xbc);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00896EA0, 0xac);
};
struct Vtables_4f43f0 {
    static constexpr auto kVtable = ::nfs::audio::kProximityArrayBaseDispatch;
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00898BBC, 0xc);
};
struct Vtables_4f4460 {
    static constexpr auto kVtable = ::nfs::audio::kMomentStreamArrayDispatch;
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00898BBC, 0x24);
};
struct Vtables_4f44d0 {
    static constexpr auto kVtable = ::nfs::audio::kEngineSoundPairsDispatch;
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00898BBC, 0x3c);
};
struct Vtables_4f4540 {
    static constexpr auto kVtable = ::nfs::audio::kEngineSoundKeysDispatch;
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00890EC8, 0x18);
};
struct Vtables_4f45b0 {
    static constexpr auto kVtable = ::nfs::audio::kAssignedSoundOwnersDispatch;
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_00898BBC, 0x54);
};
struct Vtables_6434f0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A7D48);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A7A6C, 0x18);
};
struct Vtables_643590 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A7D48, 0x18);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A7A6C);
};
struct Vtables_67c8e0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x18);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A7A6C);
};
struct Vtables_67c950 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x30);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504);
};
struct Vtables_67c9c0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x48);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x18);
};
struct Vtables_67ca30 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x60);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A7A6C);
};
struct Vtables_67caa0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x78);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x30);
};
struct Vtables_67cb10 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x90);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x48);
};
struct Vtables_67cb80 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0xa8);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x60);
};
struct Vtables_67cbf0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0xc0);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x78);
};
struct Vtables_67cc60 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0xd8);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x90);
};
struct Vtables_67ccd0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0xf0);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0xa8);
};
struct Vtables_67cd40 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x108);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0xc0);
};
struct Vtables_67cdb0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x120);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A7A6C);
};
struct Vtables_67ce20 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x138);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0xd8);
};
struct Vtables_67ce90 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x150);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0xf0);
};
struct Vtables_67cf00 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x168);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x108);
};
struct Vtables_67cf70 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x180);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x120);
};
struct Vtables_67cfe0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x198);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x138);
};
struct Vtables_67d050 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x1b0);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x150);
};
struct Vtables_67d0c0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x1c8);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x168);
};
struct Vtables_67d150 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x1e0);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x180);
};
template <>
void NFS_THISCALL Destroy<Vtables_67d150>(void* self);
struct Vtables_67d2e0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x198);
};
struct Vtables_67d430 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A9A78, 0x1f8);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008A9504, 0x1b0);
};
struct Vtables_6f5b30 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008B0674);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008B0488);
};
struct Vtables_6f5cf0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008B0674, 0x18);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008B0488, 0x18);
};
struct Vtables_6f6040 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008B0674, 0x30);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008B0488, 0x30);
};
// Simulation lists own these lifetimes, including native unwind cleanup.
template <> void NFS_THISCALL Destroy<Vtables_6f5b30>(void* self);
template <> void NFS_THISCALL Destroy<Vtables_6f5cf0>(void* self);
template <> void NFS_THISCALL Destroy<Vtables_6f6040>(void* self);
struct Vtables_70af00 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008B21B4);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008B1F70);
};
struct Vtables_70b1a0 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008B21B4, 0x18);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008B1F70, 0x18);
};
struct Vtables_758890 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008B5078);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008B4B18);
};
struct Vtables_77c490 {
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008B5CA8);
    static constexpr auto kBaseVtable = NFS_COPY_LOCATION(rdata_008B5C00);
};
}  // namespace nfs::array
