#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/race/status/race_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddLine_5961d0(void* self, unsigned first, unsigned second);
void NFS_THISCALL AppendLineEntry_5962b0(void* self, unsigned third, unsigned fourth, unsigned fifth, unsigned sixth);
}  // namespace nfs::frontend
namespace nfs::race {
}  // namespace nfs::race



// GapLine, zFe2.obj.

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

// 0x00597020, 183 bytes. Gap line: with a rival index +0x1D0 not below
// zero, the absolute difference of the words +0x120 of the rival's record
// and of the racer's (+0x1D4; both 0x5dbed0 on [0x91e000]), rounded by
// fstp (0x00597071), goes to the line with 0x2E54B7ED and "%$0.0f"
// (0x5962b0) -- as is with unit 0x8569A25F when byte +0x3B is set, else
// times 0x8A0294 and 2.23699, rounded (0x0059708C), with unit 0x8569AB44;
// without a rival the line gets 0x2E54B7ED and 0xFC1BF40 (0x5961d0).
// Thiscall, no stack words, bare ret.
void NFS_THISCALL GapLine_597020(void* self) {
    auto* const obj = static_cast<PostRaceResultsScreen*>(self);
    using RecordFn = void* NFS_THISCALL(void*, int);
    using AppendFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                       unsigned);
    using EmptyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::CodeAt<RecordFn>(0x005dbed0u)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<int>(self, 0x1d4));
    const int rival = obj->field_1d0;
    if (rival < 0) {
        unsigned char* const line = static_cast<unsigned char*>(self) +
                                    0x2c + At<unsigned>(self, 0x1d4) * 0x18;
        ::nfs::Named<EmptyFn>(&::nfs::frontend::AddLine_5961d0)(line, 0x2e54b7edu, 0x0fc1bf40u);
        return;
    }
    void* const other =
        ::nfs::CodeAt<RecordFn>(0x005dbed0u)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), rival);
    volatile FloatSlot value;
    value.value = __builtin_fabsl(
        static_cast<long double>(At<float>(other, 0x120)) -
        At<float>(record, 0x120));
    unsigned unit = 0x8569a25fu;
    if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                          0x3b) == 0) {
        unit = 0x8569ab44u;
        value.value = static_cast<long double>(value.value) *
                      NFS_OBJ(rdata_008A0294) *
                      NFS_OBJ(sharedMilesPerHourPerMetrePerSecond);
    }
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    ::nfs::Named<AppendFn>(&::nfs::frontend::AppendLineEntry_5962b0)(line, value.word, 0x2e54b7edu, unit,
                                  NFS_AT(rdata_0089D89C));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00597020, nfs::frontend::GapLine_597020);
NFS_DIAGNOSTIC_CODE(0x00597020, nfs::frontend::GapLine_597020);
