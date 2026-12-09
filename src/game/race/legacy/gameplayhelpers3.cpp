#include "game/memory/runtime_memory.h"
#include "game/sim/bound_interface_registry.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::render {
void NFS_THISCALL RaiseFlags_503c30(void* self);
}  // namespace nfs::render
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// Activate, Apply, Attach, Construct and others, zGameplay.obj.

namespace nfs::race {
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

}  // namespace



}  // namespace nfs::race

namespace nfs::race {
namespace {using FindFn_5e3c80 = void* NFS_THISCALL(void* list, unsigned key);

}  // namespace

// 0x005E3C80, 31 bytes. Looks key 0x004040E0 up in the list at +0x04 of
// the argument (0x005D59F0, thiscall `ret 0x4`) and stores a hit at
// +0x44; the answer stays in eax. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Attach_5e3c80(void* self, void* owner) {
    void* const found = ::nfs::Named<FindFn_5e3c80>(&::nfs::stl::SortedFindValue8)(
        At<void*>(owner, 0x4u), CodeAddress(0x004040e0u));
    if (found != nullptr) {
        At<void*>(self, 0x44u) = found;
    }
    return found;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005E3CA0, 67 bytes. Detaches the object at +0x6C: unless bit 0 of
// +0x4D is set, the interface 0x00402830 is looked up in its list at +0x4
// (0x005D59F0, thiscall, `ret 0x4`); the member at +0x28 is told slot +0x8
// with +0x6C (read again); a found interface then gets its slot +0x8 as a
// tail call. Thiscall, bare `ret`.
using Detach5e3ca0FindFn = void* NFS_THISCALL(void* list, unsigned id);
using Detach5e3ca0TellFn = void NFS_THISCALL(void* self, void* object);
using Detach5e3ca0PlainFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Detach_5e3ca0(void* self) {
    void* const object = At<void*>(self, 0x6c);
    if (object == nullptr) {
        return;
    }
    void* found = nullptr;
    if ((At<unsigned char>(self, 0x4d) & 1u) == 0u) {
        found = ::nfs::Named<Detach5e3ca0FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x00402830u));
    }
    void* const member = static_cast<unsigned char*>(self) + 0x28;
    Slot<Detach5e3ca0TellFn>(member, 0x8)(member, At<void*>(self, 0x6c));
    if (found != nullptr) {
        Slot<Detach5e3ca0PlainFn>(found, 0x8)(found);
    }
}

}  // namespace nfs::race


namespace nfs::race {
namespace {// 0x006E8DE0, Sim::GetTime: cdecl, no arguments, answer on the x87 stack.
using Time5ddea0Fn = float();

}  // namespace

// 0x005E4FB0, 21 bytes. Clears the word at +0x4 and stores the simulation
// time (0x006E8DE0) rounded to float at +0x0; answers `this`. Thiscall,
// bare `ret`.
void* NFS_THISCALL Construct_5e4fb0(void* self) {
    At<unsigned>(self, 0x4) = 0u;
    const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
    At<float>(self, 0x0) = static_cast<float>(now);
    return self;
}

}  // namespace nfs::race

namespace nfs::race {
namespace {
// 0x006E8DE0, Sim::GetTime: `fld DWORD PTR ds:0x9885D8; ret`. The value is
// taken from st(0) as it stands.
using SimTimeFn = float();

}  // namespace

// 0x005E4FD0, 55 bytes. Restarts a stopwatch {start +0x0, total +0x4,
// running byte +0x8}: while running, the time since the start is added to
// the total (in the coprocessor, one rounding at the store); stopped, the
// total is still reloaded and stored through the coprocessor (`fld` and
// `fstp` on the same cell, which quiets a signalling NaN). Either way the
// start becomes now and the watch runs. Thiscall, bare `ret`.
void NFS_THISCALL Restart_5e4fd0(void* self) {
    if (At<unsigned char>(self, 0x8u) != 0) {
        const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
        At<float>(self, 0x4u) = static_cast<float>(
            now - At<float>(self, 0x0u) + At<float>(self, 0x4u));
    } else {
        long double total = At<float>(self, 0x4u);
        __asm__("" : "+t"(total));
        At<float>(self, 0x4u) = static_cast<float>(total);
    }
    At<float>(self, 0x0u) =
        static_cast<float>(::nfs::sim::SimulationClock::ElapsedSeconds());
    At<unsigned char>(self, 0x8u) = 1;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x006E8DE0, Sim::GetTime: `fld DWORD PTR ds:0x9885D8; ret`.
using SimTime5e5010Fn = float();

// 0x005E5010, 41 bytes. Stops a stopwatch: when running (byte +0x8), adds
// the time since the start +0x0 to the total +0x4 (one `fstp DWORD`);
// clears the running byte either way. The stopped path's `fld`/`fstp` of
// +0x4 onto itself changes nothing but a signalling NaN and is not
// repeated. Thiscall, bare `ret`.
void NFS_THISCALL Stop_5e5010(void* self) {
    if (At<unsigned char>(self, 0x8u) == 0) {
        At<unsigned char>(self, 0x8u) = 0;
        return;
    }
    const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
    const long double total =
        now - At<float>(self, 0x0u) + At<float>(self, 0x4u);
    At<unsigned char>(self, 0x8u) = 0;
    At<float>(self, 0x4u) = static_cast<float>(total);
}

}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
// 0x005E6BD0, 89 bytes. Makes a 0x24-byte record from gFastMem
// (FastMem_Alloc 0x005D29D0 on 0x00925B30, thiscall, `ret 0x8`: 0x24, 0):
// three words, five words copied from the fourth argument at +0xC, the
// byte argument at +0x20 and zero at +0x21. Answers the block, or null.
// Stdcall, `ret 0x14`.

void* NFS_STDCALL MakeRecord_5e6bd0(unsigned first, unsigned second,
                                    unsigned third, const unsigned* block,
                                    unsigned char flag) {
    unsigned char* const record = static_cast<unsigned char*>(
        ::nfs::memory::FastMemAlloc(
            ::nfs::memory::kFastMem, 0x24u, nullptr));
    if (record == nullptr) {
        return nullptr;
    }
    At<unsigned>(record, 0x0) = first;
    At<unsigned>(record, 0x4) = second;
    At<unsigned>(record, 0x8) = third;
    At<unsigned>(record, 0xc) = block[0];
    At<unsigned>(record, 0x10) = block[1];
    At<unsigned>(record, 0x14) = block[2];
    At<unsigned>(record, 0x18) = block[3];
    At<unsigned>(record, 0x1c) = block[4];
    At<unsigned char>(record, 0x20) = flag;
    At<unsigned char>(record, 0x21) = 0u;
    return record;
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005E74A0, 18 bytes. Stores the pair at `out`; answers `out`. Cdecl,
// three words, bare `ret`.
unsigned* Store_5e74a0(unsigned* out, unsigned first, unsigned second) {
    out[0] = first;
    out[1] = second;
    return out;
}

}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
// 0x005E91A0, 80 bytes. Looks the key at +0x0 up in the keyed table (begin
// at 0x0092FEB4, count of eight-byte nodes at 0x0092FEBC; 0x005D51F0,
// cdecl begin, end, key); a node with an object at +0x4 answers through the
// object's slot +0x68 with the same out argument (tail call). Otherwise --
// no key, no node, no object -- the three words at 0x008A2FB4 go to the out
// argument. Thiscall, `ret 0x4`.
using Get5e91a0SearchFn = void* (void* begin, void* end, unsigned key);

// 0x005E91F0, 79 bytes. The same lookup as 0x005E91A0; a found object's
// interface 0x004040E0 (0x005D59F0 on its list at +0x4, thiscall,
// `ret 0x4`) is told its own slot +0x74 answer through slot +0x70 (the
// vtable is read once). Thiscall, bare `ret`.
using Apply5e91f0FindFn = void* NFS_THISCALL(void* list, unsigned id);
using Apply5e91f0GetFn = unsigned NFS_THISCALL(void* self);
using Apply5e91f0SetFn = void NFS_THISCALL(void* self, unsigned value);

void NFS_THISCALL Apply_5e91f0(void* self) {
    const unsigned key = At<unsigned>(self, 0x0);
    if (key == 0u) {
        return;
    }
    unsigned char* const begin = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        begin, begin + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, key);
    if (node == nullptr) {
        return;
    }
    void* const object = At<void*>(node, 0x4);
    if (object == nullptr) {
        return;
    }
    void* const face = ::nfs::Named<Apply5e91f0FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x004040e0u));
    if (face == nullptr) {
        return;
    }
    void* const table = *static_cast<void**>(face);
    const unsigned value = At<Apply5e91f0GetFn*>(table, 0x74)(face);
    At<Apply5e91f0SetFn*>(table, 0x70)(face, value);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e3c80, nfs::race::Attach_5e3c80);
NFS_DIAGNOSTIC_CODE(0x005e3c80, nfs::race::Attach_5e3c80);
NFS_BIND_CODE(0x005e3ca0, nfs::race::Detach_5e3ca0);
NFS_DIAGNOSTIC_CODE(0x005e3ca0, nfs::race::Detach_5e3ca0);
NFS_BIND_CODE(0x005e4fb0, nfs::race::Construct_5e4fb0);
NFS_DIAGNOSTIC_CODE(0x005e4fb0, nfs::race::Construct_5e4fb0);
NFS_BIND_CODE(0x005e4fd0, nfs::race::Restart_5e4fd0);
NFS_DIAGNOSTIC_CODE(0x005e4fd0, nfs::race::Restart_5e4fd0);
NFS_BIND_CODE(0x005e5010, nfs::race::Stop_5e5010);
NFS_DIAGNOSTIC_CODE(0x005e5010, nfs::race::Stop_5e5010);
NFS_BIND_CODE(0x005e6bd0, nfs::race::MakeRecord_5e6bd0);
NFS_DIAGNOSTIC_CODE(0x005e6bd0, nfs::race::MakeRecord_5e6bd0);
NFS_BIND_CODE(0x005e74a0, nfs::race::Store_5e74a0);
NFS_DIAGNOSTIC_CODE(0x005e74a0, nfs::race::Store_5e74a0);
NFS_BIND_CODE(0x005e91f0, nfs::race::Apply_5e91f0);
NFS_DIAGNOSTIC_CODE(0x005e91f0, nfs::race::Apply_5e91f0);
