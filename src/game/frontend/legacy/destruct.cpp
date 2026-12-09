#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/storage/owning_list.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/legacy/fengine.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void MultiplyMatrices(void* result, const void* first, const void* second);;
using MultiplyMatricesFn = void(void* result, const void* first, const void* second);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::frontend {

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

// 0x005BB940, 114 bytes. Clears a front-end engine's queues: the first
// byte of each of 16 0x100-byte strings from +0x4148 is zeroed, the count
// +0x4144 cleared, 64 words from +0x514C zeroed (`rep stosd`), the lists
// at +0x4110 and +0x4120 emptied (0x5B3B20), and +0x8C cleared on every
// package from the head at +0xE0 along +0x4. Thiscall, no stack words,
// bare `ret`.
void NFS_THISCALL ClearQueues_5bb940(void* self) {
    unsigned char* text = &At<unsigned char>(self, 0x4148);
    for (unsigned i = 0; i < 0x10; ++i) {
        text[i * 0x100u] = 0;
    }
    At<unsigned>(self, 0x4144) = 0;
    FillWords(&At<unsigned>(self, 0x514c), 0u, 0x40);
    ::nfs::frontend::FEOwningList::Clear(
        reinterpret_cast<::nfs::frontend::FEOwningList*>(&At<unsigned char>(self, 0x4110)));
    ::nfs::frontend::FEOwningList::Clear(
        reinterpret_cast<::nfs::frontend::FEOwningList*>(&At<unsigned char>(self, 0x4120)));
    for (void* package = At<void*>(self, 0xe0); package != nullptr;
         package = At<void*>(package, 0x4)) {
        At<unsigned>(package, 0x8c) = 0;
    }
}

// 0x005BB9C0, 377 bytes. FEngine::RenderGroup: a group whose data
// ([+0x2C]) has a nonzero +0xC, and which is visible (+0x1C not negative)
// or drawn by a forced engine (byte +0x0), gets its local matrix: the
// quaternion at data+0x28 into a matrix (0x5AFF50), the pivot data+0x10..
// +0x18 scaled by [0x890DA8] (each rounded, `fstp`) and carried through it
// (0x5B0080), the translation row summed from that, data+0x1C..+0x24 and
// data+0x10..+0x18; then multiplied by the parent (0x5B6A30) into the
// second matrix, that by the view into the first. The render counter
// +0xD4 is bumped, the depth word stored at group+0x20, the manager at
// +0x108 told through slot +0x28, and each child from +0x64 along +0x4
// rendered: groups (+0x18 == 5) recursively, others as objects (0x5B7690).
// Thiscall, four stack words, `ret 0x10`.
void NFS_THISCALL RenderGroup_5bb9c0(void* self, void* group, void* parent,
                                     void* view, unsigned depth) {
    auto* const fengine = static_cast<FEngine*>(self);
    using MatrixFn = void NFS_THISCALL(void* quaternion, float* out);
    using CarryFn = void(float* out, const float* matrix, const float* in);
    using MultiplyFn = void(float* out, const float* a, const float* b);
    using NotifyFn = void NFS_THISCALL(void*, unsigned, void*);
    using GroupFn = void NFS_THISCALL(void*, void*, float*, void*, unsigned);
    using ObjectFn = void NFS_THISCALL(void*, void*, float*, unsigned);
    void* const data = At<void*>(group, 0x2c);
    float pivot[3] = {0.0f, 0.0f, 0.0f};
    float carried[3] = {0.0f, 0.0f, 0.0f};
    float local[16];
    float placed[16];
    if (At<unsigned>(data, 0xc) == 0) {
        return;
    }
    if (fengine->field_0 == 0 && At<int>(group, 0x1c) < 0) {
        return;
    }
    ::nfs::CodeAt<MatrixFn>(0x005aff50u)(&At<unsigned char>(data, 0x28), local);
    const float scale = NFS_OBJ(earlySharedFloatNegativeOne);
    pivot[0] = At<float>(data, 0x10) * scale;
    pivot[1] = At<float>(data, 0x14) * scale;
    pivot[2] = At<float>(data, 0x18) * scale;
    CodeAt<CarryFn>(0x005b0080u)(carried, local, pivot);
    local[12] = static_cast<float>(static_cast<long double>(carried[0]) +
                                   At<float>(data, 0x1c) +
                                   At<float>(data, 0x10));
    local[13] = static_cast<float>(
        static_cast<long double>(At<float>(data, 0x20)) +
        At<float>(data, 0x14) + carried[1]);
    local[14] = static_cast<float>(
        static_cast<long double>(At<float>(data, 0x24)) +
        At<float>(data, 0x18) + carried[2]);
    ::nfs::Named<::nfs::math::MultiplyMatricesFn>(&::nfs::math::MultiplyMatrices)(placed, local,
                                    static_cast<const float*>(parent));
    ::nfs::Named<::nfs::math::MultiplyMatricesFn>(&::nfs::math::MultiplyMatrices)(local, placed,
                                    static_cast<const float*>(view));
    ++fengine->field_d4;
    const unsigned count = fengine->field_d4;
    At<unsigned short>(group, 0x20) = static_cast<unsigned short>(depth);
    void* const manager = fengine->field_108;
    Slot<NotifyFn>(manager, 0x28)(manager, count, group);
    for (void* child = At<void*>(group, 0x64); child != nullptr;
         child = At<void*>(child, 0x4)) {
        if (At<unsigned>(child, 0x18) == 5) {
            ::nfs::CodeAt<GroupFn>(0x005bb9c0u)(self, child, placed, view, count);
        } else {
            ::nfs::CodeAt<ObjectFn>(0x005b7690u)(self, child, local, count);
        }
    }
}



// 0x005C0C70, 131 bytes. Destructor of a named-entry table: the entries
// at +0x24 (0x1C bytes each, behind a count cookie) are destroyed
// (0x7C8F50 with 0x5BA980) and freed (0x652B10); +0x24, +0x0, +0x1C,
// +0x18 and the byte +0x20 are cleared and the byte +0x14 set; the list at
// +0x4 gets its base vtable 0x8A2C18 and is emptied (0x5B3B20). The EH
// frame is dropped. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Destruct_5c0c70(void* self) {
    using VectorDtorFn = void NFS_STDCALL(void*, unsigned, int, void*);
    unsigned char* const entries = At<unsigned char*>(self, 0x24);
    if (entries != nullptr) {
        ::nfs::array::DestroyElements(
            entries, 0x1c, At<int>(entries, -4u),
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005ba980u)));
        ::nfs::memory::runtime::Release(entries - 4);
    }
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned char>(self, 0x14) = 1;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned char>(self, 0x20) = 0;
    At<unsigned>(self, 0x4) = NFS_AT(rdata_008A2C14, 0x4);
    ::nfs::frontend::FEOwningList::Clear(
        reinterpret_cast<::nfs::frontend::FEOwningList*>(&At<unsigned char>(self, 0x4)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bb940, nfs::frontend::ClearQueues_5bb940);
NFS_DIAGNOSTIC_CODE(0x005bb940, nfs::frontend::ClearQueues_5bb940);
NFS_BIND_CODE(0x005bb9c0, nfs::frontend::RenderGroup_5bb9c0);
NFS_DIAGNOSTIC_CODE(0x005bb9c0, nfs::frontend::RenderGroup_5bb9c0);
NFS_BIND_CODE(0x005c0c70, nfs::frontend::Destruct_5c0c70);
NFS_DIAGNOSTIC_CODE(0x005c0c70, nfs::frontend::Destruct_5c0c70);
