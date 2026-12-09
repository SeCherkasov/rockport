#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089caa0.h"
#include "game/frontend/original_data/objects.h"

// 0x00523E40, 0x00523F40 and 0x00524040: three slots of the widget table at
// 0x0089CAA0 that announce a row. It is the same announcement
// frontend/options.cpp spells out for the rows at 0x0050F1F0 and upwards, one
// family over and just past the run frontend/records.cpp covers.
//
// A row owns two labels: the value at +0x30 and the row's own name at +0x2C.
// Announcing one raises bit 0x400000 in the flags at +0x1C, writes the name
// hash to +0x60, tells the listener at 0x0091DD08 through slot 0 of its own
// table, and then rewrites the flags with bit 2 cleared and 0x400000 raised
// again. The flags are read afresh after the call because the listener is free
// to have changed them, which is how the original reads them. A null label is
// not an error and is simply skipped -- both tests are in the bytes.
//
// These three announce the value label FIRST and the name label second, which
// is the other way round from the announcers in options.cpp. The order is the
// original's and is kept.
//
// The value label's hash is picked by a global holding 0, 1 or 2. Anything
// else announces the hash zero -- that zero is the `xor ecx,ecx` the compiler
// puts in front of the jump table and not an invention of ours.
//
// Nothing is given back. The original leaves in eax whatever fell out of the
// last flag word it wrote, or the global it read when both labels are null,
// and none of the three has a direct caller: all three are reached through the
// table. There is no answer to reproduce.
//
// What separates the three copies is the global that picks the value, the
// three hashes it picks between, and the name of the row itself.
//
//   0x00523E40   0x0091CBE8   66CF56AE / 0E1F1271 / 7105FB23   FD85BCB4
//   0x00523F40   0x0091CBEC   417B2604 / 70DFE5C2 / 7105FB23   7712E575
//   0x00524040   0x0091CBF0   417B2604 / 70DFE5C2 / 7105FB23   711179F7
//
// 0x417B2604 and 0x70DFE5C2 are the pair options.cpp already reads as the on
// and off names of a setting. The rest have no string anywhere in the game and
// stay numbers.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

using ListenFn = void NFS_THISCALL(void* listener, void* label);

// The label as the announcers leave it: marked stale, named, published, and
// marked stale again with the second bit taken away.
void AnnounceLabel(void* label, unsigned name) {
    if (label == nullptr) {
        return;
    }
    At<unsigned>(label, 0x1c) |= 0x400000u;
    At<unsigned>(label, 0x60) = name;

    void* const listener = NFS_OBJ(bss_0091DD08);
    if (listener != nullptr) {
        reinterpret_cast<ListenFn*>(VtableOf(listener)[0])(listener, label);
    }
    At<unsigned>(label, 0x1c) = (At<unsigned>(label, 0x1c) & ~2u) | 0x400000u;
}

}  // namespace

template <auto Choice, unsigned Name0, unsigned Name1, unsigned Name2,
          unsigned RowName>
void NFS_THISCALL AnnounceValueThenName(void* self) {
    auto* const obj = static_cast<Class_0089CAA0*>(self);
    unsigned value = 0u;
    switch (Global<unsigned>(Choice.Address())) {
        case 0u:
            value = Name0;
            break;
        case 1u:
            value = Name1;
            break;
        case 2u:
            value = Name2;
            break;
        default:
            break;
    }
    AnnounceLabel(At<void*>(self, 0x30), value);
    AnnounceLabel(obj->field_2c, RowName);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00523e40,
            nfs::frontend::AnnounceValueThenName<NFS_COPY_LOCATION(bss_0091CBE0, 0x8), 0x66cf56aeu,
                                                 0x0e1f1271u, 0x7105fb23u,
                                                 0xfd85bcb4u>);
NFS_DIAGNOSTIC_CODE(0x00523e40,
            nfs::frontend::AnnounceValueThenName<NFS_COPY_LOCATION(bss_0091CBE0, 0x8), 0x66cf56aeu,
                                                 0x0e1f1271u, 0x7105fb23u,
                                                 0xfd85bcb4u>);
NFS_BIND_CODE(0x00523f40,
            nfs::frontend::AnnounceValueThenName<NFS_COPY_LOCATION(bss_0091CBE0, 0xc), 0x417b2604u,
                                                 0x70dfe5c2u, 0x7105fb23u,
                                                 0x7712e575u>);
NFS_DIAGNOSTIC_CODE(0x00523f40,
            nfs::frontend::AnnounceValueThenName<NFS_COPY_LOCATION(bss_0091CBE0, 0xc), 0x417b2604u,
                                                 0x70dfe5c2u, 0x7105fb23u,
                                                 0x7712e575u>);
NFS_BIND_CODE(0x00524040,
            nfs::frontend::AnnounceValueThenName<NFS_COPY_LOCATION(bss_0091CBE0, 0x10), 0x417b2604u,
                                                 0x70dfe5c2u, 0x7105fb23u,
                                                 0x711179f7u>);
NFS_DIAGNOSTIC_CODE(0x00524040,
            nfs::frontend::AnnounceValueThenName<NFS_COPY_LOCATION(bss_0091CBE0, 0x10), 0x417b2604u,
                                                 0x70dfe5c2u, 0x7105fb23u,
                                                 0x711179f7u>);
