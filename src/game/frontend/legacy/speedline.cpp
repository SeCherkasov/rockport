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
long double NFS_THISCALL Clock_5e3060(void* self);
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race



// SpeedLine, zFe2.obj.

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

// 0x00596E80, 167 bytes. Speed line: the word +0x120 of the record as is
// with unit 0x8569A25F when byte +0x3B of [[0x91cf90]+0x10] is non-zero,
// else times 0x8A0294 and 2.23699 (0x8967E0) wide and rounded by fstp
// (0x00596ECB) with unit 0x8569AB44. While the race time (0x5e3060, wide)
// is above 0.0 (mask 0x41 with jne, 0x00596EE2) the value goes to the line
// with 0xD57E02AB and "%$0.0f" (0x5962b0); otherwise the line gets
// 0xD57E02AB and 0xFC1BF40 (0x5961d0). Thiscall, no stack words, bare ret.
void NFS_THISCALL SpeedLine_596e80(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using TimeFn = long double NFS_THISCALL(void*);
    using AppendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                       unsigned);
    using EmptyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    volatile FloatSlot value;
    value.word = At<unsigned>(record, 0x120);
    unsigned unit = 0x8569a25fu;
    if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                          0x3b) == 0) {
        unit = 0x8569ab44u;
        value.value = static_cast<long double>(value.value) *
                      NFS_OBJ(rdata_008A0294) *
                      NFS_OBJ(sharedMilesPerHourPerMetrePerSecond);
    }
    const bool running =
        ::nfs::Named<TimeFn>(&::nfs::race::Clock_5e3060)(Global<void*>(::nfs::race::PublishedRaceStatus::Address())) >
        NFS_OBJ(sharedFloatZero);
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    if (running) {
        ::nfs::Named<AppendFn>(&::nfs::frontend::AppendLineEntry_5962b0)(line, value.word, 0xd57e02abu, unit,
                                      NFS_AT(rdata_0089D89C));
        return;
    }
    ::nfs::Named<EmptyFn>(&::nfs::frontend::AddLine_5961d0)(line, 0xd57e02abu, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00596e80, nfs::frontend::SpeedLine_596e80);
NFS_DIAGNOSTIC_CODE(0x00596e80, nfs::frontend::SpeedLine_596e80);
