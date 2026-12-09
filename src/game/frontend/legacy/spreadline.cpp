#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/race/status/race_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddLine_5961d0(void* self, unsigned first, unsigned second);
void NFS_THISCALL AppendLineEntry_5962b0(void* self, unsigned third, unsigned fourth, unsigned fifth, unsigned sixth);
}  // namespace nfs::frontend
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race



// SpreadLine, zFe2.obj.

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

// A float slot the original stores with fstp and then reads back as a
// plain word (mov): the rounding happens on the store, the read does not
// pass through the register stack.
union FloatSlot {
    float value;
    unsigned word;
};

}  // namespace

// 0x00596F30, 232 bytes. Spread line of the racer +0x1D4 (its record is
// fetched by 0x5dbed0 and not used): the smallest and largest positive
// values of its row (0x5dc3e0, 0x5dc530 on [0x91e000]), each rounded by
// fstp (0x00596F5A, 0x00596F70). When both are above 0.0 (mask 0x41 with
// jne, 0x00596F80, 0x00596F91) their difference, rounded (0x00596FAC),
// goes to the line with 0x6EEABE8C and "%$0.0f" (0x5962b0) -- as is with
// unit 0x8569A25F when byte +0x3B of [[0x91cf90]+0x10] is set, else times
// 0x8A0294 and 2.23699 (0x8967E0), rounded, with unit 0x8569AB44;
// otherwise the line gets 0x6EEABE8C and 0xFC1BF40 (0x5961d0).
// Thiscall, no stack words, bare ret.
void NFS_THISCALL SpreadLine_596f30(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using RowFn = long double NFS_THISCALL(void*, unsigned);
    using AppendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                       unsigned);
    using EmptyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()),
                                  At<unsigned>(self, 0x1d4));
    volatile float smallest = ::nfs::CodeAt<RowFn>(0x005dc3e0u)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    volatile FloatSlot value;
    value.value = ::nfs::CodeAt<RowFn>(0x005dc530u)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()),
                                             At<unsigned>(self, 0x1d4));
    if (smallest > NFS_OBJ(sharedFloatZero) &&
        value.value > NFS_OBJ(sharedFloatZero)) {
        value.value = static_cast<long double>(value.value) - smallest;
        unsigned unit = 0x8569a25fu;
        if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                              0x3b) == 0) {
            unit = 0x8569ab44u;
            value.value = static_cast<long double>(value.value) *
                          NFS_OBJ(rdata_008A0294) *
                          NFS_OBJ(sharedMilesPerHourPerMetrePerSecond);
        }
        unsigned char* const line = static_cast<unsigned char*>(self) +
                                    0x2c + At<unsigned>(self, 0x1d4) * 0x18;
        ::nfs::Named<AppendFn>(&::nfs::frontend::AppendLineEntry_5962b0)(line, value.word, 0x6eeabe8cu, unit,
                                      NFS_AT(rdata_0089D89C));
        return;
    }
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    ::nfs::Named<EmptyFn>(&::nfs::frontend::AddLine_5961d0)(line, 0x6eeabe8cu, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00596f30, nfs::frontend::SpreadLine_596f30);
NFS_DIAGNOSTIC_CODE(0x00596f30, nfs::frontend::SpreadLine_596f30);
