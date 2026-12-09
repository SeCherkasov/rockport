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



// CountLine, zFe2.obj.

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

// 0x00596C50, 116 bytes. Count line of the racer +0x1D4: while the race
// time (0x5e3060 on [0x91e000], wide) is above 0.0 (mask 0x41 with jne,
// 0x00596C7B), the integer +0x118 of its record (0x5dbed0), rounded to
// float by fild/fstp (0x00596C9C), goes to its line with 0x94BFDFC, unit
// 0 and "%$0.0f" (0x5962b0); otherwise the line gets 0x94BFDFC and
// 0xFC1BF40 (0x5961d0). Thiscall, no stack words, bare ret.
void NFS_THISCALL CountLine_596c50(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using TimeFn = long double NFS_THISCALL(void*);
    using AppendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                       unsigned);
    using EmptyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    const bool running =
        ::nfs::Named<TimeFn>(&::nfs::race::Clock_5e3060)(Global<void*>(::nfs::race::PublishedRaceStatus::Address())) >
        NFS_OBJ(sharedFloatZero);
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    if (running) {
        volatile FloatSlot value;
        value.value = static_cast<float>(At<int>(record, 0x118));
        ::nfs::Named<AppendFn>(&::nfs::frontend::AppendLineEntry_5962b0)(line, value.word, 0x094bfdfcu, 0,
                                      NFS_AT(rdata_0089D89C));
        return;
    }
    ::nfs::Named<EmptyFn>(&::nfs::frontend::AddLine_5961d0)(line, 0x094bfdfcu, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00596DF0, 133 bytes. Count line: while the race time (0x5e3060, wide)
// is above 0.0 and the record is not idle (0x5dc7d0, low byte), the integer
// +0x114 of the record, rounded to float by fild/fstp (0x00596E47), goes to
// the line with 0x680AC597, unit 0 and "%$0.0f" (0x5962b0); otherwise the
// line gets 0x680AC597 and 0xFC1BF40 (0x5961d0).
// Thiscall, no stack words, bare ret.
void NFS_THISCALL CountLine_596df0(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using TimeFn = long double NFS_THISCALL(void*);
    using IdleFn = unsigned char NFS_THISCALL(void*);
    using AppendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                       unsigned);
    using EmptyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    if (::nfs::Named<TimeFn>(&::nfs::race::Clock_5e3060)(Global<void*>(::nfs::race::PublishedRaceStatus::Address())) >
            NFS_OBJ(sharedFloatZero) &&
        ::nfs::CodeAt<IdleFn>(0x005dc7d0u)(record) != 0) {
        unsigned char* const line = static_cast<unsigned char*>(self) +
                                    0x2c + At<unsigned>(self, 0x1d4) * 0x18;
        volatile FloatSlot value;
        value.value = static_cast<float>(At<int>(record, 0x114));
        ::nfs::Named<AppendFn>(&::nfs::frontend::AppendLineEntry_5962b0)(line, value.word, 0x680ac597u, 0,
                                      NFS_AT(rdata_0089D89C));
        return;
    }
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    ::nfs::Named<EmptyFn>(&::nfs::frontend::AddLine_5961d0)(line, 0x680ac597u, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00596c50, nfs::frontend::CountLine_596c50);
NFS_DIAGNOSTIC_CODE(0x00596c50, nfs::frontend::CountLine_596c50);
NFS_BIND_CODE(0x00596df0, nfs::frontend::CountLine_596df0);
NFS_DIAGNOSTIC_CODE(0x00596df0, nfs::frontend::CountLine_596df0);
