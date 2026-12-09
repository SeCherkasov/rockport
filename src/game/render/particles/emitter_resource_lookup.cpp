#include "game/attrib/collections/collection_handle.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/render/particles/emitterworldprefix.h"
#include "game/render/particles/emitter_curve_data.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/emittersystem.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaledFrom_45d9e0(float scale, unsigned* state);
}  // namespace nfs::math



// Attribute-backed emitter and group resource lookups.

namespace nfs::render {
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

// 0x0050BEF0, 188 bytes. EmitterSystem::GetEmitterData: the collection
// key of `key` (0x004528D0) is looked up in the tree at +0x360 (0x005081F0
// writes the node); a hit answers the node's value at +0x10. A miss
// allocates 0xA0 bytes from gFastMem (0x005D29D0), builds the wrapper for
// the raw `key` (0x00503AF0), stores it (or null when the pool refused)
// in the map slot for the collection key (0x0050BC20) and answers it.
// Thiscall, `ret 0x4`; the EH frame only unwinds.
using Lookup50bef0FindFn = void* NFS_THISCALL(void* tree, void** node,
                                              const unsigned* key);
using Lookup50bef0SlotFn = void** NFS_THISCALL(void* map,
                                               const unsigned* key);

void* EmitterSystem::GetOrCreateEmitterData(unsigned key) {
    unsigned collection =
        attrib::Collection::Key(reinterpret_cast<const attrib::Collection*>(key));
    auto* const tree = &emitterDataTree;
    void* node;
    ::nfs::CodeAt<Lookup50bef0FindFn>(0x005081f0u)(tree, &node, &collection);
    if (node != tree->head) {
        return static_cast<::nfs::render::EmitterLookupValuePrefix*>(node)->value;
    }
    void* data = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0xa0u, nullptr);
    if (data != nullptr) {
        data = static_cast<EmitterCurveData*>(data)->Initialize(key);
    }
    *::nfs::CodeAt<Lookup50bef0SlotFn>(0x0050bc20u)(tree, &collection) =
        data;
    return data;
}

// 0x0050BFB0, 196 bytes. The same lookup for emitter groups: tree at
// +0x36C (0x00508260), end node at +0x370; a miss allocates 0x14 bytes
// from gFastMem and builds Attrib::Gen::emittergroup for the raw `key`
// with 0, 0 (0x004FD630), stored through 0x0050BCE0. Thiscall,
// `ret 0x4`; the EH frame only unwinds.
using Lookup50bfb0GroupFn = void* NFS_THISCALL(void* self, unsigned key,
                                               unsigned second,
                                               unsigned third);

void* EmitterSystem::GetOrCreateGroupData(unsigned key) {
    unsigned collection =
        attrib::Collection::Key(reinterpret_cast<const attrib::Collection*>(key));
    auto* const tree = &groupDataTree;
    void* node;
    ::nfs::CodeAt<Lookup50bef0FindFn>(0x00508260u)(tree, &node, &collection);
    if (node != tree->head) {
        return static_cast<::nfs::render::EmitterLookupValuePrefix*>(node)->value;
    }
    void* group = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x14u, nullptr);
    if (group != nullptr) {
        group = ::nfs::CodeAt<Lookup50bfb0GroupFn>(0x004fd630u)(group, key,
                                                               0u, 0u);
    }
    *::nfs::CodeAt<Lookup50bef0SlotFn>(0x0050bce0u)(tree, &collection) =
        group;
    return group;
}


}  // namespace nfs::render

namespace nfs::attrib {
void* NFS_THISCALL GetEmitterData_50bef0(void* self, unsigned key) {
    return static_cast<::nfs::render::EmitterSystem*>(self)->GetOrCreateEmitterData(key);
}
void* NFS_THISCALL GetEmitterGroup_50bfb0(void* self, unsigned key) {
    return static_cast<::nfs::render::EmitterSystem*>(self)->GetOrCreateGroupData(key);
}
}

NFS_BIND_CODE(0x0050bef0, nfs::attrib::GetEmitterData_50bef0);
NFS_DIAGNOSTIC_CODE(0x0050bef0, nfs::attrib::GetEmitterData_50bef0);
NFS_BIND_CODE(0x0050bfb0, nfs::attrib::GetEmitterGroup_50bfb0);
NFS_DIAGNOSTIC_CODE(0x0050bfb0, nfs::attrib::GetEmitterGroup_50bfb0);
