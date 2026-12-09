#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/race/status/race_publication.h"
#include "game/race/racers/racer_info.h"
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



// StatLine, zFe2.obj.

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

// 0x005968E0, 182 bytes. Stat line of the racer +0x1D4 (0x5dbed0 on
// [0x91e000]): the word +0x108 of its record, times 0.45359 (0x89B058,
// rounded to float by fstp at 0x00596927) with unit 0xC173DE1F when byte
// +0x3B of [[0x91cf90]+0x10] is 1, else as is with unit 0xC173E1BB. While
// the race time (0x5e3060, taken wide) is above 0.0 (mask 0x41 with jne,
// 0x0059693E) and the record is not idle (0x5dc7d0, low byte), the value
// goes to the line of the racer (0x18-byte lines from +0x2C, 0x5962b0 with
// 0x114E759F, the unit and "%$0.0f"); otherwise that line gets 0x114E759F
// and 0xFC1BF40 (0x5961d0). Thiscall, no stack words, bare ret.
void NFS_THISCALL StatLine_5968e0(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using TimeFn = long double NFS_THISCALL(void*);
    using IdleFn = unsigned char NFS_THISCALL(void*);
    using AppendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                       unsigned);
    using EmptyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    volatile FloatSlot value;
    value.word = At<unsigned>(record, 0x108);
    unsigned unit = 0xc173e1bbu;
    if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                          0x3b) == 1) {
        unit = 0xc173de1fu;
        value.value =
            static_cast<long double>(value.value) * NFS_OBJ(rdata_0089B058);
    }
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    if (::nfs::Named<TimeFn>(&::nfs::race::Clock_5e3060)(Global<void*>(::nfs::race::PublishedRaceStatus::Address())) >
            NFS_OBJ(sharedFloatZero) &&
        ::nfs::CodeAt<IdleFn>(0x005dc7d0u)(record) != 0) {
        ::nfs::Named<AppendFn>(&::nfs::frontend::AppendLineEntry_5962b0)(
            line, value.word, 0x114e759fu, unit,
            NFS_AT(rdata_0089D89C));
        return;
    }
    ::nfs::Named<EmptyFn>(&::nfs::frontend::AddLine_5961d0)(line, 0x114e759fu, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005969A0, 189 bytes. The same for the word +0x100 of the record times
// 2.23699 (0x8967E0, rounded by fstp at 0x005969D9), further times 1.60931
// (0x8A0298, rounded at 0x005969EE) with unit 0x8569A25F when byte +0x3B
// is 1, else unit 0x8569AB44; the line hash is 0xEF34382.
// Thiscall, no stack words, bare ret.
void NFS_THISCALL StatLine_5969a0(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using TimeFn = long double NFS_THISCALL(void*);
    using IdleFn = unsigned char NFS_THISCALL(void*);
    using AppendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                       unsigned);
    using EmptyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    volatile FloatSlot value;
    value.value = static_cast<long double>(At<float>(record, 0x100)) *
                  NFS_OBJ(sharedMilesPerHourPerMetrePerSecond);
    unsigned unit = 0x8569ab44u;
    if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                          0x3b) == 1) {
        unit = 0x8569a25fu;
        value.value =
            static_cast<long double>(value.value) * NFS_OBJ(rdata_008A0298);
    }
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    if (::nfs::Named<TimeFn>(&::nfs::race::Clock_5e3060)(Global<void*>(::nfs::race::PublishedRaceStatus::Address())) >
            NFS_OBJ(sharedFloatZero) &&
        ::nfs::CodeAt<IdleFn>(0x005dc7d0u)(record) != 0) {
        ::nfs::Named<AppendFn>(&::nfs::frontend::AppendLineEntry_5962b0)(
            line, value.word, 0x0ef34382u, unit,
            NFS_AT(rdata_0089D89C));
        return;
    }
    ::nfs::Named<EmptyFn>(&::nfs::frontend::AddLine_5961d0)(line, 0x0ef34382u, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00596A60, 189 bytes. The same as 0x5969A0 with the value from
// 0x5e3390 on the record (taken wide) times 2.23699 (0x8967E0, rounded by
// fstp at 0x00596A99); the line hash is 0x57F4140A.
// Thiscall, no stack words, bare ret.
void NFS_THISCALL StatLine_596a60(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using SpeedFn = long double NFS_THISCALL(void*);
    using TimeFn = long double NFS_THISCALL(void*);
    using IdleFn = unsigned char NFS_THISCALL(void*);
    using AppendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                       unsigned);
    using EmptyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    volatile FloatSlot value;
    value.value =
        static_cast<const ::nfs::race::RacerInfo*>(record)->AverageSpeed() * NFS_OBJ(sharedMilesPerHourPerMetrePerSecond);
    unsigned unit = 0x8569ab44u;
    if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                          0x3b) == 1) {
        unit = 0x8569a25fu;
        value.value =
            static_cast<long double>(value.value) * NFS_OBJ(rdata_008A0298);
    }
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    if (::nfs::Named<TimeFn>(&::nfs::race::Clock_5e3060)(Global<void*>(::nfs::race::PublishedRaceStatus::Address())) >
            NFS_OBJ(sharedFloatZero) &&
        ::nfs::CodeAt<IdleFn>(0x005dc7d0u)(record) != 0) {
        ::nfs::Named<AppendFn>(&::nfs::frontend::AppendLineEntry_5962b0)(line, value.word, 0x57f4140au, unit,
                                      NFS_AT(rdata_0089D89C));
        return;
    }
    ::nfs::Named<EmptyFn>(&::nfs::frontend::AddLine_5961d0)(line, 0x57f4140au, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005968e0, nfs::frontend::StatLine_5968e0);
NFS_DIAGNOSTIC_CODE(0x005968e0, nfs::frontend::StatLine_5968e0);
NFS_BIND_CODE(0x005969a0, nfs::frontend::StatLine_5969a0);
NFS_DIAGNOSTIC_CODE(0x005969a0, nfs::frontend::StatLine_5969a0);
NFS_BIND_CODE(0x00596a60, nfs::frontend::StatLine_596a60);
NFS_DIAGNOSTIC_CODE(0x00596a60, nfs::frontend::StatLine_596a60);
