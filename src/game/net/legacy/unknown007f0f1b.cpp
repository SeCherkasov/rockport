#include "game/audio/banks/message_bank_generator_storage.h"
#include "game/net/transport/session_lock.h"
#include "game/net/transport/peer_lookup_sessions.h"
#include "game/net/transport/peer_lookup_controller.h"
#include "game/net/transport/session_transport.h"
#include "game/string/byte_string.h"
#include "platform/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Bodies that take or hand on arguments in registers outside the convention.

namespace nfs::net {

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

namespace {

// 0x007C97C0 -- find a byte in a string, cdecl, two words (ours:
// ::nfs::str::bytes::Find).
// The import cell 0x008900A4 (GetTickCount), stdcall, no words.
using Tick856fe0Fn = unsigned NFS_STDCALL();
// 0x0084BCC0 / 0x0084BD60 / 0x0084BDF0 -- initialise, enter and leave a
// lock, cdecl, one word each.
using Lock850d40Fn = void(void* lock);

void* Lock850d40() {
    return reinterpret_cast<void*>(NFS_AT(bss_009C3CD8));
}

// 0x008463B0, 55 bytes. Cuts the text in esi (pushed unwritten) at its
// first '@', then its first '/', then its first '.' -- each one found with
// 0x007C97C0 is overwritten with a zero. No caller or reference anywhere in
// the image. cdecl, bare `ret`.
void CutName_8463b0Body(char* text) {
    char* mark = ::nfs::str::bytes::Find(text, 0x40);
    if (mark != nullptr) {
        *mark = 0;
    }
    mark = ::nfs::str::bytes::Find(text, 0x2f);
    if (mark != nullptr) {
        *mark = 0;
    }
    mark = ::nfs::str::bytes::Find(text, 0x2e);
    if (mark != nullptr) {
        *mark = 0;
    }
}

// 0x00850D40, 70 bytes. Pushes the object in esi (its one caller 0x00851839
// has it there and reads it back as the answer) on the list headed at
// 0x009C3CFC, the link at +0x7C, under the lock 0x009C3CD8. An empty list
// first initialises the lock (0x0084BCC0) and clears 0x009C3880. cdecl,
// bare `ret`.
void Link_850d40Body(void* self) {
    if (NFS_OBJ(bss_009C3CFC) == nullptr) {
        ::nfs::net::SessionLock::Initialize(Lock850d40());
        NFS_OBJ(bss_009C3880, .field_00) = 0u;
    }
    ::nfs::net::SessionLock::Acquire(Lock850d40());
    At<void*>(self, 0x7c) = NFS_OBJ(bss_009C3CFC);
    NFS_OBJ(bss_009C3CFC) = self;
    ::nfs::net::SessionLock::Release(Lock850d40());
}

}  // namespace

NFS_TAKE_ESI_CDECL_R(0, void, CutName_8463b0, (), CutName_8463b0Body)
NFS_TAKE_ESI_CDECL_R(0, void, Link_850d40, (), Link_850d40Body)
namespace {

// 0x0084ED00 takes the entry in eax and the owner in edi; it writes ecx
// (`lea ecx,[edi+0x84]`) before any read of it.

// 0x00830DF0, 61 bytes. Seeds six words from 0x0090D234 on by a chain of
// additions to the value in eax: each word is the previous one plus a
// fixed step. No caller or reference anywhere in the image. cdecl, bare
// `ret`.
void Seed_830df0Body(unsigned value) {
    volatile auto& words = ::nfs::audio::MessageBankGeneratorWords();
    value += 0xf22d0e56u;
    words.highWord = value;
    value -= 0x69fbe76du;
    words.upperMiddleWord = value;
    value += 0x3df3b646u;
    words.middleWord = value;
    value += 0x40dde76du;
    words.lowerMiddleWord = value;
    value -= 0x68cd851fu;
    words.lowWord = value;
    value += 0xd1a9fbe7u;
    words.stepCount = value;
}

}  // namespace

NFS_TAKE_EAX_CDECL_R(0, void, Seed_830df0, (), Seed_830df0Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x008463b0, nfs::net::CutName_8463b0);
NFS_DIAGNOSTIC_CODE(0x008463b0, nfs::net::CutName_8463b0);
NFS_BIND_CODE(0x00850d40, nfs::net::Link_850d40);
NFS_DIAGNOSTIC_CODE(0x00850d40, nfs::net::Link_850d40);
NFS_BIND_CODE(0x00830df0, nfs::net::Seed_830df0);
NFS_DIAGNOSTIC_CODE(0x00830df0, nfs::net::Seed_830df0);
