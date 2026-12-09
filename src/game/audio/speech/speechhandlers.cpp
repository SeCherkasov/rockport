#include "core/original_data/shared/text_tokens.h"
#include "game/time/published_clock_ticks.h"
#include "game/containers/linked_list.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::stl {
void NFS_THISCALL ListClear_705390(void* self);
}  // namespace nfs::stl



// Construct, zSpeech.obj.

// 0x0071FEC0 -- the constructor 0x007200C0 runs, and the only body that builds
// this object. It lays out 0x9C bytes of fields and then registers four
// handlers with the object's own dispatcher.
//
// The shape of the field block, straight off the disassembly:
//
//   * +0x0 and +0x10 are the two function tables (0x008B259C, 0x008B2598);
//   * +0x14 is a list head whose node comes from 0x00705820 -- an 0x18-byte
//     block out of gFastMem (`push 0; push 0x18; mov ecx,0x925B30;
//     call FastMem_Alloc`), stored at +0x18 with +0x1C cleared;
//   * +0x20 is a literal 0xC, +0x54 a literal 2, +0x8 and +0x48 are -1, and
//     five separate reads of the word at 0x00925AE8 go into +0x2C, +0x30,
//     +0x34, +0x38, +0x3C and +0x50 (the original re-reads the global for each
//     of them);
//   * three twelve-byte triples are copied out of 0x008A2FB4/B8/BC into +0x6C,
//     +0x78 and +0x84.
//
// The four registrations are the same call written four times: hash a name,
// then hand the object, a handler address and the hash to one of three
// dispatch registrars, and keep the answer.
//
//   +0x90 <- 0x00706260(this, 0x00708050, hash "BlewByCop",   0)
//   +0x94 <- 0x00706260(this, 0x0070ABC0, hash "MomentStrm",  0)
//   +0x98 <- 0x007062F0(this, 0x0071EA00, 0x20D60DBF,         0)
//   +0x9C <- 0x00706380(this, 0x00704950, hash "TunnelUpdate", 0)
//
// The third one is written with the hash already folded into a literal by
// MSVC, which is why it names no string.
//
// The names are passed as the addresses of the game's own .rdata literals
// rather than as copies of the text: the original hands 0x00897474,
// 0x00894B20 and 0x008974E4 over, and a copy of ours would be a different
// pointer for anything that keeps it.
//
// What is deliberately not reproduced is the SEH frame (`push -1;
// push 0x8803C3; mov eax,fs:0x0` at 0x0071FEC0; the counter written into that
// `-1` slot at 0x0071FEF5 and 0x0071FFD3; the `this` copy at [esp+0xC]; and
// the `mov DWORD PTR [esp+0x18],esp` that saves the stack pointer for the
// unwind funclet at each of the four registrations). This module is built with
// -fno-exceptions and the frame's only job is to take the half-built object
// apart again on a throw this build cannot produce.

namespace nfs::message {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* Member(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// Conventions read off the targets.
//
// 0x00705820 opens `push 0; push 0x18; mov ecx,0x925B30` -- it writes ecx
// before reading it and ends on a bare `ret`: cdecl, no arguments. The
// `mov ecx,edi` the original puts in front of it is dead.

// 0x005CC240 ends on a bare `ret` and the caller cleans one word: cdecl.
using HashFn = unsigned(const char* text);

// 0x00706260, 0x007062F0 and 0x00706380 are the same prologue three times --
// `sub esp,0x24; mov ecx,[esp+0x28]; mov edx,[esp+0x2c]`, then [esp+0x34] and
// [esp+0x38] further in -- four stack words, bare `ret`: cdecl.
using RegisterFn = void*(void* self, void* handler, unsigned name, unsigned flags);

// 0x00705390 opens `mov edi,ecx` and ends on a bare `ret`: thiscall with
// nothing on the stack.
using ThisFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0071FEC0, 461 bytes. thiscall with nothing on the stack: the object
// arrives in ecx (`mov esi,ecx` at 0x0071FEDA) and the body ends on a bare
// `ret` at 0x0072008C. It answers with the object itself (`mov eax,esi`).
void* NFS_THISCALL Construct_71fec0(void* self) {
    At<void*>(self, 0x04u) = nullptr;
    At<unsigned>(self, 0x08u) = 0xffffffffu;
    At<void*>(self, 0x0cu) = nullptr;
    At<unsigned>(self, 0x00u) = NFS_AT(rdata_008B2598, 0x4);

    At<void*>(self, 0x18u) = ::nfs::containers::NodeList::CreateSentinel(0x18u);
    At<void*>(self, 0x1cu) = nullptr;

    At<unsigned>(self, 0x10u) = NFS_AT(rdata_008B2598);
    At<unsigned>(self, 0x20u) = 0x0000000cu;
    At<unsigned>(self, 0x24u) = 0u;
    At<unsigned>(self, 0x28u) = 0u;
    At<unsigned>(self, 0x2cu) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    At<unsigned>(self, 0x30u) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    At<unsigned>(self, 0x34u) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    At<unsigned>(self, 0x38u) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    At<unsigned>(self, 0x3cu) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    At<unsigned>(self, 0x40u) = 0u;
    At<unsigned>(self, 0x44u) = 0u;
    At<unsigned>(self, 0x48u) = 0xffffffffu;
    At<unsigned>(self, 0x4cu) = 0u;
    At<unsigned>(self, 0x50u) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    At<unsigned>(self, 0x54u) = 0x00000002u;
    At<unsigned char>(self, 0x58u) = 0u;
    At<unsigned char>(self, 0x59u) = 0u;
    At<unsigned>(self, 0x60u) = 0u;

    At<unsigned>(self, 0x6cu) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(self, 0x70u) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(self, 0x74u) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    At<unsigned>(self, 0x78u) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(self, 0x7cu) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(self, 0x80u) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    At<unsigned>(self, 0x84u) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(self, 0x88u) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(self, 0x8cu) = ::nfs::math::vectorConstants.ZeroVectorBits(2);

    const unsigned blewByCop = ::nfs::Named<HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(rdata_00897474)));
    At<void*>(self, 0x90u) = ::nfs::CodeAt<RegisterFn>(0x00706260u)(
        self, CodeAddress<void*>(0x00708050u), blewByCop, 0u);

    const unsigned momentStrm = ::nfs::Named<HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(momentStreamEventToken)));
    At<void*>(self, 0x94u) = ::nfs::CodeAt<RegisterFn>(0x00706260u)(self,
        CodeAddress<void*>(0x0070abc0u), momentStrm, 0u);

    At<void*>(self, 0x98u) = ::nfs::CodeAt<RegisterFn>(0x007062f0u)(self,
        CodeAddress<void*>(0x0071ea00u), 0x20d60dbfu, 0u);

    const unsigned tunnelUpdate = ::nfs::Named<HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008974E4)));
    At<void*>(self, 0x9cu) = ::nfs::CodeAt<RegisterFn>(0x00706380u)(self,
        CodeAddress<void*>(0x00704950u), tunnelUpdate, 0u);

    ::nfs::Named<ThisFn>(&::nfs::stl::ListClear_705390)(Member(self, 0x14u));
    return self;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0071fec0, nfs::message::Construct_71fec0);
NFS_DIAGNOSTIC_CODE(0x0071fec0, nfs::message::Construct_71fec0);
