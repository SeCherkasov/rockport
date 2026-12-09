#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/memory/runtime_memory.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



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

// 0x00794CF0, 338 bytes. Drains a local list (sentinel {next, prev} on the
// aligned frame, filled by 0x00794180, cdecl (7, arg, &head)). For every
// node, first to last: its byte count (int at +0x40C) times [0x00890F14]
// is kept wide for the first _ftol (0x007C4B80) and rounded by the `fst`
// at 0x00794D6F for the compare; the truncated value gains [0x0089096C]
// only when it is below the rounded one (`test ah,0x5` / `jp` skips the
// add for greater, equal and NaN), and a second _ftol gives the length.
// The node's data (+0xC) is copied into a 0x218-byte packet (word length,
// byte 5, data at +0x4; dword then byte `rep movs`) and handed to
// 0x0083F5D0 (cdecl, [[0x009B4218]+0x9C] read before the copy, packet, 1)
// under the mutex 0x009B42B8 (0x007EC1BD / 0x007EC1C8, thiscall) and the
// counter 0x009B42D4 (import slots 0x0089009C / 0x008900A0, stdcall). The
// node is unlinked and freed by 0x00652B00 (cdecl). The frame only covers
// the list. Cdecl, bare `ret`.
struct Packet794cf0 {
    unsigned short length;
    unsigned char kind;
    unsigned char spare;
    unsigned char data[0x214];
};

struct Link794cf0 {
    Link794cf0* next;
    Link794cf0* prev;
};

using Drain794cf0FillFn = void(int kind, unsigned arg, Link794cf0* head);
using Drain794cf0LockFn = void NFS_THISCALL(void* guard);
using Drain794cf0CountFn = long NFS_STDCALL(long* cell);
using Drain794cf0SendFn = void(void* target, Packet794cf0* packet,
                               int count);
using Drain794cf0FreeFn = void* (void* block);

void Drain_794cf0(unsigned arg) {
    Link794cf0 head;
    head.next = &head;
    head.prev = &head;
    ::nfs::CodeAt<Drain794cf0FillFn>(0x00794180u)(7, arg, &head);
    for (Link794cf0* node = head.next; node != &head; node = head.next) {
        unsigned char* const at = reinterpret_cast<unsigned char*>(node);
        const long double wide =
            static_cast<long double>(At<int>(at, 0x40c)) *
            NFS_OBJ(earlySharedFloatOneEighth);
        volatile float slot = wide;
        const float rounded = slot;
        const int truncated = ::nfs::math::IntegerConversion::ToInt32(wide);
        long double value = truncated;
        if (value < rounded)
            value += NFS_OBJ(sharedUnitAndBaseInterface, .unity);
        const int length = ::nfs::math::IntegerConversion::ToInt32(value);
        void* const target = At<void*>(NFS_OBJ(bss_009B4218), 0x9c);
        Packet794cf0 packet;
        packet.kind = 5;
        ::nfs::CopyBlock(packet.data, at + 0xc,
                         static_cast<unsigned>(length));
        packet.length = static_cast<unsigned short>(length);
        void* const guard = reinterpret_cast<void*>(NFS_AT(bss_009B42B8));
        long* const cell = reinterpret_cast<long*>(NFS_AT(bss_009B42D4));
        ::nfs::thread::SystemMutex::Lock(guard);
        ::nfs::platform::InterlockedIncrement(cell);
        ::nfs::CodeAt<Drain794cf0SendFn>(0x0083f5d0u)(target, &packet, 1);
        ::nfs::platform::InterlockedDecrement(cell);
        ::nfs::thread::SystemMutex::Unlock(guard);
        Link794cf0* const first = head.next;
        Link794cf0* const next = first->next;
        Link794cf0* const prev = first->prev;
        prev->next = next;
        next->prev = prev;
        if (node != nullptr)
            ::nfs::memory::runtime::Release(node);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00794cf0, nfs::net::Drain_794cf0);
NFS_DIAGNOSTIC_CODE(0x00794cf0, nfs::net::Drain_794cf0);
