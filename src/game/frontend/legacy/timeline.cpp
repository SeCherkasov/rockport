#include "game/race/status/race_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AddLine_5961d0(void* self, unsigned first, unsigned second);
void NFS_THISCALL AddLine_5963a0(void* self, unsigned first, unsigned second);
}  // namespace nfs::frontend
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race



// TimeLine, zFe2.obj.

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

}  // namespace

// 0x00596CD0, 138 bytes. Time line of the racer +0x1D4: unit 0xB8CF16FC
// when byte +0x3B of [[0x91cf90]+0x10] is 1, else 0xCCBC22B3. With the
// float +0x124 of the record (0x5dbed0 on [0x91e000]) above 0.0 (mask 0x41
// with jne, 0x00596D10) and the record not idle (0x5dc7d0, low byte), the
// word goes to the line with the unit (0x5963a0); otherwise the line gets
// the unit and 0xFC1BF40 (0x5961d0). Thiscall, no stack words, bare ret.
void NFS_THISCALL TimeLine_596cd0(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using IdleFn = unsigned char NFS_THISCALL(void*);
    using AddFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    unsigned unit = 0xccbc22b3u;
    if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                          0x3b) == 1) {
        unit = 0xb8cf16fcu;
    }
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    if (At<float>(record, 0x124) > NFS_OBJ(sharedFloatZero) &&
        ::nfs::CodeAt<IdleFn>(0x005dc7d0u)(record) != 0) {
        ::nfs::Named<AddFn>(&::nfs::frontend::AddLine_5963a0)(line, At<unsigned>(record, 0x124), unit);
        return;
    }
    ::nfs::Named<AddFn>(&::nfs::frontend::AddLine_5961d0)(line, unit, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00596D60, 138 bytes. The same as 0x596CD0 for the float +0x128 of the
// record, units 0x1C6F2A82 (byte +0x3B is 1) and 0x49FD5DCB.
// Thiscall, no stack words, bare ret.
void NFS_THISCALL TimeLine_596d60(void* self) {
    using RecordFn = void* NFS_THISCALL(void*, unsigned);
    using IdleFn = unsigned char NFS_THISCALL(void*);
    using AddFn = void NFS_THISCALL(void*, unsigned, unsigned);
    void* const record = ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), At<unsigned>(self, 0x1d4));
    unsigned unit = 0x49fd5dcbu;
    if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10),
                          0x3b) == 1) {
        unit = 0x1c6f2a82u;
    }
    unsigned char* const line = static_cast<unsigned char*>(self) + 0x2c +
                                At<unsigned>(self, 0x1d4) * 0x18;
    if (At<float>(record, 0x128) > NFS_OBJ(sharedFloatZero) &&
        ::nfs::CodeAt<IdleFn>(0x005dc7d0u)(record) != 0) {
        ::nfs::Named<AddFn>(&::nfs::frontend::AddLine_5963a0)(line, At<unsigned>(record, 0x128), unit);
        return;
    }
    ::nfs::Named<AddFn>(&::nfs::frontend::AddLine_5961d0)(line, unit, 0x0fc1bf40u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00596cd0, nfs::frontend::TimeLine_596cd0);
NFS_DIAGNOSTIC_CODE(0x00596cd0, nfs::frontend::TimeLine_596cd0);
NFS_BIND_CODE(0x00596d60, nfs::frontend::TimeLine_596d60);
NFS_DIAGNOSTIC_CODE(0x00596d60, nfs::frontend::TimeLine_596d60);
