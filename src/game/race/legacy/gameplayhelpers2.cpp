#include "game/render/particles/emittergroup.h"
#include "game/memory/runtime_memory.h"
#include "game/sim/clock.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/attribute_allocator.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

namespace nfs::str {
char* CopyBounded(char* dst, const char* src, int size);
using CopyBoundedFn = char* (char* dst, const char* src, int size);
}  // namespace nfs::str

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::render {
}  // namespace nfs::render
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep09 {
}  // namespace nfs::sweep09



// Assign, Clear, Clock, Construct and others, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005DBCE0, 17 bytes. Short `index` of the table at +0x2E4 (in ax; the
// upper half of eax is left as the table's). Thiscall, one stack word,
// `ret 0x4`.
unsigned short NFS_THISCALL Short_5dbce0(void* self, int index) {
    return At<unsigned short*>(self, 0x2e4)[index];
}

}  // namespace nfs::race

namespace nfs::race {


}  // namespace nfs::race

namespace nfs::race {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// Slot +0x4 of the current allocator: free, thiscall (block, size, flags).
using AllocatorFree5dcc30Fn = void NFS_THISCALL(void* allocator,
                                                void* block, unsigned size,
                                                unsigned flags);

// 0x005DCC30, 56 bytes. Destroys the 0x14-byte object at +0x8 when there
// is one, accounts for it and frees it through slot +0x4 of the allocator
// at 0x008F7EA8, then clears +0x8. Thiscall, bare `ret`.
void NFS_THISCALL Release_5dcc30(void* self) {
    void* const object = At<void*>(self, 0x8u);
    if (object == nullptr) {
        return;
    }
    attrib::HandleRelease(static_cast<attrib::CollectionHandle*>(object));
    ::nfs::memory::AttributeAllocation::AdjustAccountedBytes(0x14u, 0);
    void* const allocator = ::nfs::memory::CurrentAttributeAllocatorSlot();
    Slot<AllocatorFree5dcc30Fn>(allocator, 0x4u)(allocator, object, 0x14u,
                                                  0u);
    At<void*>(self, 0x8u) = nullptr;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x00454810, Attrib::Instance::GetAttributePointer: thiscall, `ret 0x8`.
// 0x006269B0, Attrib::DefaultDataArea: cdecl (size).

// 0x005DCFE0, 44 bytes. The string attribute 0xE244F26B[index] of the
// instance in ecx (default data area of 4 bytes on a miss), with a leading
// '*' skipped. The instance is passed straight on to GetAttributePointer.
// Thiscall, `ret 0x4`.


}  // namespace nfs::race

namespace nfs::race {
// 0x005DD1E0, 17 bytes. Copies the word at +0x18 out through `out`;
// answers 4 (its size). Thiscall, one stack word, `ret 0x4`.


}  // namespace nfs::race

namespace nfs::race {
// 0x005DD200, 17 bytes. Copies the word at `*in` into +0x18; answers 4.
// Thiscall, one stack word, `ret 0x4`.


}  // namespace nfs::race



namespace nfs::race {
namespace {// 0x006E8DE0, Sim::GetTime: cdecl, no arguments, answer on the x87 stack.

}  // namespace

// 0x005DDEA0, 21 bytes. Stores the word at +0x4 and the simulation time
// (0x006E8DE0) rounded to float at +0x0. Thiscall, one stack word,
// `ret 0x4`.
void NFS_THISCALL Start_5ddea0(void* self, unsigned value) {
    At<unsigned>(self, 0x4) = value;
    const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
    At<float>(self, 0x0) = static_cast<float>(now);
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005DDF00, 21 bytes. Resets: byte +0x4, words +0x8 and +0xC and byte
// +0x10 to zero, the float at +0x0 to 1. The zero stays in eax. Thiscall,
// bare `ret`.
unsigned NFS_THISCALL Reset_5ddf00(void* self) {
    At<unsigned char>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0u;
    At<float>(self, 0x0) = 1.0f;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned char>(self, 0x10) = 0;
    return 0u;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005DDF40, 16 bytes. Stores the word at +0x0 and clears the one at +0x8.
// Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Set_5ddf40(void* self, unsigned value) {
    At<unsigned>(self, 0x0) = value;
    At<unsigned>(self, 0x8) = 0u;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x00460CD0, bSafeStrCpy: cdecl (dst, src, size).
// 0x00460BF0, bStringHash: cdecl.
using Hash5ddfa0Fn = unsigned(const char* text);

// 0x005DDFA0, 37 bytes. Copies `name` into the 0x13-byte buffer at +0x10
// and stores the hash of the copy at +0xC. Thiscall, `ret 0x4`.
void NFS_THISCALL SetName_5ddfa0(void* self, const char* name) {
    char* const buffer = static_cast<char*>(self) + 0x10;
    ::nfs::Named<::nfs::str::CopyBoundedFn>(&::nfs::str::CopyBounded)(buffer, name, 0x13);
    At<unsigned>(self, 0xcu) =
        ::nfs::Named<Hash5ddfa0Fn>(&::nfs::str::Hash)(buffer);
}

}  // namespace nfs::race

namespace nfs::race {
namespace {// 0x00460BF0, bStringHash: cdecl.
using HashFn = unsigned(const char* text);

}  // namespace

// 0x00460CD0, bSafeStrCpy: cdecl (destination, source, capacity).

// 0x005DE000, 56 bytes. Copies a record: words +0x8 and +0x0 and byte +0x4
// of `source`, then its name (+0xC) into +0x10 at most 0x13 characters,
// whose hash goes to +0xC. Thiscall, `ret 0x4`.
void NFS_THISCALL Assign_5de000(void* self, void* source) {
    At<unsigned>(self, 0x8u) = At<unsigned>(source, 0x8u);
    At<unsigned>(self, 0x0u) = At<unsigned>(source, 0x0u);
    At<unsigned char>(self, 0x4u) = At<unsigned char>(source, 0x4u);
    char* const name = &At<char>(self, 0x10u);
    ::nfs::Named<::nfs::str::CopyBoundedFn>(&::nfs::str::CopyBounded)(name, &At<char>(source, 0xcu),
                                                 0x13);
    At<unsigned>(self, 0xcu) = ::nfs::Named<HashFn>(&::nfs::str::Hash)(name);
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005DE550, 16 bytes. FindShifted (0x005DD930) on the GManager at
// 0x0091E00C for the word at +0x4. Thiscall, bare `ret`.
unsigned NFS_THISCALL Find_5de550(void* self) {
    return ::nfs::attrib::GameplayManager::Current()->LookupEntry(At<unsigned>(self, 0x4));
}

}  // namespace nfs::race

namespace nfs::race {
namespace {using ThisFn_5de740 = void NFS_THISCALL(void* self);

}  // namespace

// 0x005DE740, 32 bytes. Clears byte +0x28 of the object at +0x08 (when
// present), disables the emitter group at +0x0C (0x00503C50, when present)
// and drops bit 3 of byte +0x02. Thiscall, no stack words, `ret`.
void NFS_THISCALL Disable_5de740(void* self) {
    void* const first = At<void*>(self, 0x8u);
    if (first != nullptr) {
        At<unsigned char>(first, 0x28u) = 0;
    }
    void* const group = At<void*>(self, 0xcu);
    if (group != nullptr) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(group)->DisableEmission();
    }
    At<unsigned char>(self, 0x2u) &= 0xf7u;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x00454C30, Attrib_CursorGetValuePtr: thiscall, `ret 0x4` (index).
using ValuePtr5e1d40Fn = void* NFS_THISCALL(void* cursor, int index);

// 0x005E1D40, 47 bytes. Copies the byte at `source` into the value slot:
// the fixed slot at +0xC when there is one (only for index 0 -- any other
// index answers false), otherwise the cursor's slot for `index` (false when
// there is none). Answers true once written. Thiscall, `ret 0x8`, al.
bool NFS_THISCALL SetByte_5e1d40(void* self, int index,
                                 const unsigned char* source) {
    void* target = At<void*>(self, 0xcu);
    if (target != nullptr) {
        if (index != 0) {
            return false;
        }
    } else {
        target = ::nfs::CodeAt<ValuePtr5e1d40Fn>(0x00454c30u)(self, index);
        if (target == nullptr) {
            return false;
        }
    }
    *static_cast<unsigned char*>(target) = *source;
    return true;
}

}  // namespace nfs::race


namespace nfs::race {
// 0x005E2FF0, 22 bytes. 1 when the word at +0x6C is set and bit 0 of the
// byte at +0x4D is set, else 0 (all of eax). Thiscall, bare `ret`.
int NFS_THISCALL IsActive_5e2ff0(void* self) {
    if (At<unsigned>(self, 0x6c) == 0u) {
        return 0;
    }
    return (At<unsigned char>(self, 0x4d) & 1u) != 0u ? 1 : 0;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
// 0x006E8DE0, Sim::GetTime: `fld DWORD PTR ds:0x9885D8; ret`. The value is
// taken from st(0) as it stands.

}  // namespace

// 0x005E3060, 58 bytes. A clock: 0.0 (the image's nought at 0x00890968)
// while +0x1968 is clear; while the byte +0x1978 is set, the time since
// +0x1970 plus the base +0x1974; otherwise the base alone. The running
// branch ends with `fadd` and `ret`, so the answer is wide. Thiscall, bare
// `ret`.
long double NFS_THISCALL Clock_5e3060(void* self) {
    if (At<unsigned>(self, 0x1968u) == 0u) {
        return Global<const float>(NFS_AT(sharedFloatZero));
    }
    if (At<unsigned char>(self, 0x1978u) != 0) {
        const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
        return now - At<float>(self, 0x1970u) + At<float>(self, 0x1974u);
    }
    return At<float>(self, 0x1974u);
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005E33E0, 23 bytes. Stores at +0x0 the word at +0x8 of `record`, or 0
// without one, and answers the stored word. Thiscall, one stack word,
// `ret 0x4`.
unsigned NFS_THISCALL Assign_5e33e0(void* self, void* record) {
    const unsigned value = record != nullptr ? At<unsigned>(record, 0x8) : 0u;
    At<unsigned>(self, 0x0) = value;
    return value;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dbce0, nfs::race::Short_5dbce0);
NFS_DIAGNOSTIC_CODE(0x005dbce0, nfs::race::Short_5dbce0);
NFS_BIND_CODE(0x005dcc30, nfs::race::Release_5dcc30);
NFS_DIAGNOSTIC_CODE(0x005dcc30, nfs::race::Release_5dcc30);
NFS_BIND_CODE(0x005ddea0, nfs::race::Start_5ddea0);
NFS_DIAGNOSTIC_CODE(0x005ddea0, nfs::race::Start_5ddea0);
NFS_BIND_CODE(0x005ddf00, nfs::race::Reset_5ddf00);
NFS_DIAGNOSTIC_CODE(0x005ddf00, nfs::race::Reset_5ddf00);
NFS_BIND_CODE(0x005ddf40, nfs::race::Set_5ddf40);
NFS_DIAGNOSTIC_CODE(0x005ddf40, nfs::race::Set_5ddf40);
NFS_BIND_CODE(0x005ddfa0, nfs::race::SetName_5ddfa0);
NFS_DIAGNOSTIC_CODE(0x005ddfa0, nfs::race::SetName_5ddfa0);
NFS_BIND_CODE(0x005de000, nfs::race::Assign_5de000);
NFS_DIAGNOSTIC_CODE(0x005de000, nfs::race::Assign_5de000);
NFS_BIND_CODE(0x005de550, nfs::race::Find_5de550);
NFS_DIAGNOSTIC_CODE(0x005de550, nfs::race::Find_5de550);
NFS_BIND_CODE(0x005de740, nfs::race::Disable_5de740);
NFS_DIAGNOSTIC_CODE(0x005de740, nfs::race::Disable_5de740);
NFS_BIND_CODE(0x005e1d40, nfs::race::SetByte_5e1d40);
NFS_DIAGNOSTIC_CODE(0x005e1d40, nfs::race::SetByte_5e1d40);
NFS_BIND_CODE(0x005e2ff0, nfs::race::IsActive_5e2ff0);
NFS_DIAGNOSTIC_CODE(0x005e2ff0, nfs::race::IsActive_5e2ff0);
NFS_BIND_CODE(0x005e3060, nfs::race::Clock_5e3060);
NFS_DIAGNOSTIC_CODE(0x005e3060, nfs::race::Clock_5e3060);
NFS_BIND_CODE(0x005e33e0, nfs::race::Assign_5e33e0);
NFS_DIAGNOSTIC_CODE(0x005e33e0, nfs::race::Assign_5e33e0);
