#include "game/video/original_data/legacy_av_player_slot.h"
#include "core/field.h"
#include "game/save/requests.h"
#include "game/net/save/realmciface_memcardinterfaceimpl.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_7f3e70(void* self);;
using Construct_7f3e70Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_7f3f10(void* self);;
using Construct_7f3f10Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::frontend
namespace nfs::net {
void* NFS_THISCALL Construct7_7f59f7(void* self);;
using Construct7_7f59f7Fn = void* NFS_THISCALL(void* self);;
void* NFS_THISCALL Construct_7f5a15(void* self);;
using Construct_7f5a15Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void* NFS_THISCALL Construct_7f7654(void* self, void* holder);
}  // namespace nfs::video



// MakeReader, MakeStream, Player, SetRouter, EA library unit 14.



// Sweep 53: the CRT-and-media band, 0x007E0000..0x00800000.
//
// What lives here is the tail of the Microsoft runtime the game was linked
// against (string compares, a CRC, the cpuid probe, the decimal formatter that
// printf leans on), the file-cache layer that sits on top of CreateFileA, and
// the video/audio streaming code. The three kinds do not mix, so the file is
// laid out in that order.
//
// Three rules shaped which bodies could be taken at all:
//
//   * A function whose callee expects an argument in a register no C++ calling
//     convention carries is not takeable. MSVC 7.1 did that here more than
//     anywhere else in the image: 0x007edd78 reads its path in eax, 0x007eed65
//     the same, 0x007f0a70 the same, 0x007ed545 takes its object in esi,
//     0x007ed83c an out-parameter in ebx. Every caller of those was dropped;
//     the list is in the batch report.
//   * Fills and copies are written either as a call into the game's own
//     zeroing helpers (0x007f0df9, 0x007f0fe0, 0x007f0e0f) or as inline
//     `rep stos`. A plain C loop turns into memset at -O3 and the original makes
//     no call there.
//   * Every literal address is the one the original names. Where the loop over
//     a fixed-size table would let the compiler fold the base into a run of
//     absolute addresses, the base goes through ::nfs::Opaque first.

namespace nfs::sweep53 {
namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

template <typename T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline char* Bytes(void* base, unsigned offset) {
    return static_cast<char*>(base) + offset;
}

// `rep movsd` of whole dwords, then the odd tail — the original's own shape.
inline void CopyDwords(void* dst, const void* src, unsigned dwords) {
    __asm__ volatile("rep movsl"
                     : "+D"(dst), "+S"(src), "+c"(dwords)
                     :
                     : "memory");
}

inline void ZeroDwords(void* dst, unsigned dwords) {
    __asm__ volatile("rep stosl"
                     : "+D"(dst), "+c"(dwords)
                     : "a"(0u)
                     : "memory");
}

}  // namespace
}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// The file layer: search paths, the device a path belongs to, the name cache,
// and the two wrappers over FindFirstFile/FindNextFile.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {
namespace {using CopyFn = void(void*, const void*, unsigned);

}  // namespace

}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// The streaming layer's small members: constructors, the fixed table of
// pending requests, the free-list of nodes, and the two-state acknowledgement.
// Everything here is thiscall; the `ret` operand of each is quoted above it.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {

// 0x007f3fa4. The one global the request router hangs off.
void SetRouter_7f3fa4(void* router) {
    NFS_OBJ(bss_009BB428, .field_00) = router;
}

// 0x007f7677. The single global player: built on first use out of an 0x84-byte
// block, and merely poked through vtable slot zero once it exists. The router
// is pointed at the caller's object before either path.
void* Player_7f7677(void* holder) {
    using AllocFn = void*(int);
    using MakeFn = void* NFS_THISCALL(void*, void*);
    using PokeFn = void NFS_THISCALL(void*);

    SetRouter_7f3fa4(At<void*>(holder, 0u));

    void* const existing = NFS_OBJ(legacyAvPlayerSlot, .player);
    if (existing == nullptr) {
        void* const block = ::nfs::CodeAt<AllocFn>(0x007f75ddu)(0x84);
        if (block != nullptr) {
            NFS_OBJ(legacyAvPlayerSlot, .player) =
                ::nfs::Named<MakeFn>(&::nfs::video::Construct_7f7654)(block, holder);
        } else {
            NFS_OBJ(legacyAvPlayerSlot, .player) = nullptr;
        }
    } else {
        At<PokeFn**>(existing, 0u)[0](existing);
    }
    return NFS_OBJ(legacyAvPlayerSlot, .player);
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f3fa4, nfs::sweep53::SetRouter_7f3fa4);
NFS_DIAGNOSTIC_CODE(0x007f3fa4, nfs::sweep53::SetRouter_7f3fa4);
NFS_BIND_CODE(0x007f7677, nfs::sweep53::Player_7f7677);
NFS_DIAGNOSTIC_CODE(0x007f7677, nfs::sweep53::Player_7f7677);
