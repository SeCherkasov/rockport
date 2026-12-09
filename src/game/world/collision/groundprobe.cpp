#if defined(__i386__)
#include "game/world/legacy/wworldpos.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
bool NFS_THISCALL WWorldPos_Update(void* self, void* point, void* normal, void* third, void* piece, int commit);
}  // namespace nfs::net



// 0x00726F60 -- the one probe every ground query in src/game/world/streaming/streamheap.cpp
// goes through: drop a small sphere at a point and answer how high the world
// is under it.
//
// Two things about it are worth having written down.
//
// The point arrives in the caller's axes and is turned into the world's on the
// way in: what the caller calls x becomes the third word, what it calls y
// becomes the first with its sign flipped, and the height it asked from
// becomes the second. Only that middle word passes through the x87 -- the
// other two are moved as words, which is what leaves a signalling NaN as it
// was found.
//
// The answer is wide. The hit path ends in 0x00768200, whose own last
// instruction is an `fsubr`, so what comes back on the register stack has
// never been through four bytes. Declaring this `float` would ask GCC to round
// a value the original hands over unrounded; the miss path answers the height
// the caller started from, which is narrow already and loses nothing by being
// carried in the wider type.
//
// The `this` the callers put in ecx is not read: the body writes ecx before it
// reads it. It is named in the signature because every call site is thiscall
// and the `ret 0x10` counts four stack arguments after it, but nothing here
// can use it.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& AtConst(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// 0x00449320, ours: build the probe in place around a radius given as a word.
// 0x3CCCCCCD is 0.025 as a word, and the builder stores it without looking at
// it as a number, so it stays a word here as well.
using BuildFn = ::nfs::world::Construct_449320Fn;
// 0x00789CC0, ours: run the probe and leave the normal and the distance in the
// four words of `normal`, the flag in bit 0 of the probe's own +0x30.
using ProbeFn = bool NFS_THISCALL(void* self, void* point, void* normal,
                                  void* third, void* piece, int commit);
// 0x00768200, the original's: the height the probe found, off the register
// stack.
using MeasureFn = long double NFS_THISCALL(void* self, const void* point);

}  // namespace

// 0x00726F60. thiscall with four stack arguments, `ret 0x10`.
//
// The second and third arguments are read by nobody -- the original never
// touches [esp+0x08] or [esp+0x0C] -- and are kept because the `ret 0x10` says
// they are there and every caller pushes them.
//
// The flag the probe leaves is reported to the caller's byte when one was
// asked for, and it is the same flag that picks the answer: a probe that hit
// something is measured, and one that did not answers the height it came from.
long double NFS_THISCALL TopologyCoordinate_GetElevation([[maybe_unused]] void* self,
                                            const float* source,
                                            [[maybe_unused]] void* first,
                                            [[maybe_unused]] void* second,
                                            unsigned char* hit) {
    unsigned point[3];
    const float negated = -source[1];
    __builtin_memcpy(&point[0], &negated, sizeof negated);
    point[1] = AtConst<unsigned>(source, 0x8);
    point[2] = AtConst<unsigned>(source, 0x0);

    unsigned normal[4];
    alignas(4) unsigned char probe[0x3c];
    ::nfs::Named<BuildFn>(&::nfs::world::Construct_449320)(probe, 0x3ccccccdu);
    ::nfs::Named<ProbeFn>(&::nfs::net::WWorldPos_Update)(probe, point, normal,
                                        reinterpret_cast<void*>(1), nullptr, 1);

    const unsigned char flag = At<unsigned char>(probe, 0x30);
    if (hit != nullptr) {
        *hit = static_cast<unsigned char>(flag & 1u);
    }
    if ((flag & 1u) == 0) {
        return source[2];
    }
    return ::nfs::CodeAt<MeasureFn>(0x00768200u)(probe, point);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00726f60, nfs::world::TopologyCoordinate_GetElevation);
NFS_DIAGNOSTIC_CODE(0x00726f60, nfs::world::TopologyCoordinate_GetElevation);

#else
#include "game/world/collision/world_queries.h"
namespace nfs::world {
math::Calculation TopologyCoordinate_GetElevation(const WorldQueryScene& scene,const float* source,unsigned char* hit) {
    return TopologyElevation(scene,source,hit);
}
}
#endif
