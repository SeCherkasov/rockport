#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/state/listener_car_vectors.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::message {
void* NFS_THISCALL MAudioReflection_MAudioReflection(void* self, unsigned first, unsigned second, unsigned char third);
}  // namespace nfs::message
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world



// Destruct with a barrier sweep, zMain.obj; the deleting destructor is
// 0x0062A950 (msvc/deletecount.cpp).

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x004048C0 WorldCollisionInfo::WorldCollisionInfo: thiscall, `ret`.
using Info6206a0Fn = void* NFS_THISCALL(void* self);
// 0x007854B0 WCollisionMgr::CheckHitWorld: thiscall on the manager, the
// segment (two four-float points), the info and the flags, `ret 0xC`.
using Hit6206a0Fn = int NFS_THISCALL(void* self, const float* segment,
                                     void* info, unsigned flags);
// 0x005CC240 stringhash32: cdecl, one word.
using Hash6206a0Fn = unsigned(const char* name);
// 0x004D2830 MAudioReflection::MAudioReflection (0x1C bytes): thiscall,
// `ret 0xC`, the last argument a byte.
using Reflection6206a0Fn = void* NFS_THISCALL(void* message, unsigned first,
                                              unsigned second,
                                              unsigned char third);
// 0x0065FAF0 Hermes::Message::Deliver: thiscall, `ret`.
using Deliver6206a0Fn = void NFS_THISCALL(void* message);

inline float WordAsFloat(unsigned word) {
    float value;
    __builtin_memcpy(&value, &word, 4);
    return value;
}

// The body proper. `startW` and `endW` are the fourth components of the
// two segment points and `normalW` the fourth component of the vector the
// hit normal is dotted with: the original never writes any of them, it
// reads what its frame held at 0xA8, 0x98 and 0x84 bytes below the entry
// stack pointer. The thunk below hands those three words over. `endW`
// is also written back to its slot each turn in the original, so it
// carries from one turn to the next here as well.
void Body6206a0(void* self, unsigned startW, unsigned endW,
                unsigned normalW) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A67FC, __builtin_offsetof(::nfs::copy::Rdata_008A67FC, field_0C));
    if (NFS_OBJ(publishedGameFlow, .state) == 6 && Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 0) {
        const float wNormal = WordAsFloat(normalW);
        float wEnd = WordAsFloat(endW);
        for (int i = 0; i < Global<int>(NFS_AT(data_008EF998)); ++i) {
            alignas(4) unsigned char info[0x58];
            ::nfs::Named<Info6206a0Fn>(&::nfs::world::Construct_4048c0)(info);
            const auto& vectors = ::nfs::audio::ListenerCarVectors();
            const float* const from = vectors.carPoints[i].xyz;
            const float* const to = vectors.carDirections[i].xyz;
            // Each point is (-y, z, x, w): the negation goes through the
            // coprocessor, the other two are word moves.
            float segment[8];
            segment[0] = -from[1];
            __builtin_memcpy(&segment[1], &from[2], 4);
            __builtin_memcpy(&segment[2], &from[0], 4);
            // The start's w is never loaded: it stays the raw word.
            __builtin_memcpy(&segment[3], &startW, 4);
            segment[4] = -to[1];
            __builtin_memcpy(&segment[5], &to[2], 4);
            __builtin_memcpy(&segment[6], &to[0], 4);

            // Reach: |0x009142C8[i]| times 0.4 (0x00891054), wide. Above
            // 20 (0x00894B64) it is 20; below 4 (0x00890E98) the entry is
            // passed over. An unordered reach is kept and not passed over.
            long double reach =
                __builtin_fabsl(static_cast<long double>(
                    reinterpret_cast<const float*>(NFS_AT(bss_009142C8))[i])) *
                static_cast<long double>(Global<const float>(NFS_AT(sharedFloat0p4)));
            if (reach > static_cast<long double>(
                            Global<const float>(NFS_AT(sharedFloat20)))) {
                reach = static_cast<long double>(
                    Global<const float>(NFS_AT(sharedFloat20)));
            } else if (reach < static_cast<long double>(
                                   Global<const float>(NFS_AT(earlySharedFloatFour)))) {
                continue;
            }
            // The end moves to start + end * reach, one component at a
            // time, each stored as a float.
            segment[4] = static_cast<float>(
                static_cast<long double>(segment[4]) * reach +
                static_cast<long double>(segment[0]));
            segment[5] = static_cast<float>(
                static_cast<long double>(segment[5]) * reach +
                static_cast<long double>(segment[1]));
            segment[6] = static_cast<float>(
                static_cast<long double>(segment[6]) * reach +
                static_cast<long double>(segment[2]));
            wEnd = static_cast<float>(static_cast<long double>(wEnd) * reach +
                                      static_cast<long double>(
                                          WordAsFloat(startW)));
            segment[7] = wEnd;

            unsigned manager[2] = {0u, 3u};
            if (::nfs::world::WCollisionMgr::CheckSegment(manager, segment,
                                                        info, 2u) == 0) {
                continue;
            }
            // |normal . (-y, z, x, w)| of the far point, re-read from the
            // table, summed in the original's order and kept wide.
            const long double y = -static_cast<long double>(to[1]);
            const long double z = static_cast<long double>(to[2]);
            const long double x = static_cast<long double>(to[0]);
            long double dot = static_cast<long double>(At<float>(info, 0x1c)) *
                              static_cast<long double>(wNormal);
            dot = dot + static_cast<long double>(At<float>(info, 0x14)) * z;
            dot = dot + static_cast<long double>(At<float>(info, 0x18)) * x;
            dot = dot + static_cast<long double>(At<float>(info, 0x10)) * y;
            if (__builtin_fabsl(dot) <
                static_cast<long double>(Global<const float>(NFS_AT(sharedFloat0p2)))) {
                continue;
            }
            const unsigned name = ::nfs::Named<Hash6206a0Fn>(&::nfs::HashString)(
                reinterpret_cast<const char*>(NFS_AT(frontBarrierPartToken)));
            alignas(4) unsigned char message[0x1c];
            void* const built = ::nfs::Named<Reflection6206a0Fn>(&::nfs::message::MAudioReflection_MAudioReflection)(
                message, static_cast<unsigned>(i), At<unsigned>(info, 0x4c),
                0);
            At<unsigned>(built, 0x4) = name;
            ::nfs::Named<Deliver6206a0Fn>(&::nfs::frontend::Hermes_Message_Deliver)(built);
        }
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace

// 0x006206A0, 560 bytes. Destructor: the vtable 0x008A6808 goes in first.
// In game mode 6 (0x00925E90) with 0x008F86F8 set, every entry i below the
// count at 0x008EF998 casts a segment from the point at 0x00914560 + 16i
// towards the point at 0x00914580 + 16i, scaled by the reach from
// 0x009142C8[i], through CheckHitWorld (manager masks 0 and 3, flags 2);
// a hit whose normal is not near-perpendicular to the far point (the
// absolute dot product at least 0.2, 0x00895074) sends a MAudioReflection
// named "FRONT_BARRIER" with the index and the info's +0x4C. The base
// vtable 0x008A66F8 goes in last. Thiscall, no stack words, bare `ret`;
// the EH frame only unwinds.
//
// Three fourth components are never written by the original and are read
// from its uninitialised frame (see Body6206a0). The thunk takes them at
// the same distances below the entry stack pointer before it pushes
// anything, so the body sees the words the original would have seen.
__attribute__((naked)) void NFS_THISCALL Destruct_6206a0(void* /*self*/) {
    __asm__ volatile(
        "pushl -0x84(%%esp)\n\t"  // entry - 0x84: the normal's w
        "pushl -0x94(%%esp)\n\t"  // entry - 0x98: the end point's w
        "pushl -0xa0(%%esp)\n\t"  // entry - 0xA8: the start point's w
        "pushl %%ecx\n\t"
        "mov %0, %%eax\n\t"
        "call *%%eax\n\t"
        "addl $0x10, %%esp\n\t"
        "ret" ::"i"(&Body6206a0));
    __builtin_unreachable();
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006206a0, nfs::init::Destruct_6206a0);
NFS_DIAGNOSTIC_CODE(0x006206a0, nfs::init::Destruct_6206a0);
