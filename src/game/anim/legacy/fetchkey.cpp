#include "game/anim/channels/channel_interfaces.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The common reader behind the typed readers of anim/typedfetch.cpp
// (0x004A0B90 and its siblings). Belongs next to anim/typedfetch.cpp.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Slot 0xC of the source: thiscall, one word (the lookup argument), answers
// the object whose +0x4 holds the records.
using Lookup4a0b10Fn = void* NFS_THISCALL(void* self, unsigned lookup);
// 0x0048EB80 -- finds `key` and stores the record's word at `out`, answer
// in al: thiscall, `ret 8`. Only the low half of the key word is read.
using FetchWord4a0b10Fn = bool NFS_THISCALL(void* self, unsigned key,
                                            void* out);

// 0x004A0B10, 119 bytes. The source in ecx, the lookup argument in edx and
// the output slot in edi, all read unwritten; the key as the one stack
// word. The object from slot 0xC has its kind read (0x0048D4D0); kinds
// 0x0F and 0x17 take the first path and 0x16 the second, the same fetch
// either way: with records at +0x4, 0x0048EB80 answers. Any other kind or
// no records answers 0 (al only). cdecl, bare `ret`.
unsigned char FetchBody_4a0b10(void* source, unsigned lookup, void* out,
                               unsigned key) {
    void* const object =
        (*static_cast<Lookup4a0b10Fn***>(source))[3](source, lookup);
    unsigned short kind;
    static_cast<AnimationChannelRecord*>(object)->CopyKind(&kind);
    switch (kind) {
    case 0x0f:
    case 0x17:
        if (At<void*>(object, 0x4) == nullptr) {
            return 0;
        }
        return ::nfs::CodeAt<FetchWord4a0b10Fn>(0x0048eb80u)(
            At<void*>(object, 0x4), key, out);
    case 0x16:
        if (At<void*>(object, 0x4) == nullptr) {
            return 0;
        }
        return ::nfs::CodeAt<FetchWord4a0b10Fn>(0x0048eb80u)(
            At<void*>(object, 0x4), key, out);
    default:
        return 0;
    }
}

NFS_TAKE_ECX_EDX_EDI_CDECL_R(1, unsigned char, Fetch_4a0b10,
                             ([[maybe_unused]] unsigned key),
                             FetchBody_4a0b10)

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a0b10, nfs::anim::Fetch_4a0b10);
NFS_DIAGNOSTIC_CODE(0x004a0b10, nfs::anim::Fetch_4a0b10);
