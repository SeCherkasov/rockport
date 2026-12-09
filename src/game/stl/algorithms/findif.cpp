#include "game/containers/predicate_word_ordering.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::stl {

// ---------------------------------------------------------------------------
// 0x00706A90 and its twin 0x00706B20, 57 bytes each. cdecl, bare `ret`.
// std::find_if over an array of pointers: the first element the predicate
// (cdecl, answering a byte) accepts, or `last`, goes to `*out`, and the
// answer is `out`.
void** FindIf_706a90(void** out, void** first, void** last,
                     bool (*accept)(void* element)) {
    while (first != last && !accept(*first)) {
        ++first;
    }
    *out = first;
    return out;
}

// ---------------------------------------------------------------------------
// 0x007072C0, 86 bytes. cdecl, bare `ret`; called from 0x00709740.
// std::_Push_heap over pointers: `value` climbs from `hole` towards `top`
// while the predicate (cdecl, answering a byte) takes the parent before it,
// each parent moving down into the hole; the parent of n is (n - 1) / 2,
// rounded towards zero.
void PushHeap_7072c0(void** first, int hole, int top, void* value,
                      WordOrderPredicate* before) {
    int parent = (hole - 1) / 2;
    while (top < hole &&
           before(reinterpret_cast<unsigned>(first[parent]),
                  reinterpret_cast<unsigned>(value)) != 0) {
        first[hole] = first[parent];
        hole = parent;
        parent = (hole - 1) / 2;
    }
    first[hole] = value;
}

}  // namespace nfs::stl

namespace nfs::sweep28 {

namespace {

// 0x00706A90, 0x00706B20: find_if over an array of pointers, answering
// through the buffer the first argument points at. 0x00706AD0 and 0x00706B60
// are the remove_if that continues from what it found.
void** FindIf_706a90(void** out, void** first, void** last, void* pred) {
    using Fn = void**(void**, void**, void**, void*);
    return ::nfs::CodeAt<Fn>(0x00706a90u)(out, first, last, pred);
}

void RemoveIf_706ad0(void** out, void** first, void** last, void** hole,
                     void* pred) {
    using Fn = void**(void**, void**, void**, void**, void*);
    ::nfs::CodeAt<Fn>(0x00706ad0u)(out, first, last, hole, pred);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00708E10 and 0x00708E60  70 bytes each. find_if followed by remove_if over
// an array of pointers, differing only in which pair of helpers they reach.
// The buffer the helper answers through is the caller's own second argument
// slot in the original; here it is a local, because nothing reads that
// argument back.
void** RemoveFirst_708e10(void** out, void** first, void** last, void* pred) {
    void* buffer;
    void** const answer =
        FindIf_706a90(reinterpret_cast<void**>(&buffer), first, last, pred);
    void** const found = *reinterpret_cast<void***>(answer);
    if (found == last) {
        *out = reinterpret_cast<void*>(found);
        return out;
    }
    RemoveIf_706ad0(out, found + 1, last, found, pred);
    return out;
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00706a90, nfs::stl::FindIf_706a90);
NFS_DIAGNOSTIC_CODE(0x00706a90, nfs::stl::FindIf_706a90);
NFS_BIND_CODE(0x00706b20, nfs::stl::FindIf_706a90);
NFS_DIAGNOSTIC_CODE(0x00706b20, nfs::stl::FindIf_706a90);
NFS_BIND_CODE(0x007072c0, nfs::stl::PushHeap_7072c0);
NFS_DIAGNOSTIC_CODE(0x007072c0, nfs::stl::PushHeap_7072c0);
NFS_BIND_CODE(0x00708e10, nfs::sweep28::RemoveFirst_708e10);
NFS_DIAGNOSTIC_CODE(0x00708e10, nfs::sweep28::RemoveFirst_708e10);
