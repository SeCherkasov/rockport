#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/option_row_presentation.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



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

using PlainFn = void NFS_THISCALL(void* self);
// 0x0056C9F0 answers in eax; the named seats drop it.
using Plain56c9f0Fn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x005BB370. Thiscall, one stack word, `ret 0x4`; the exception frame is
// not reproduced. Resizes the array of twelve-byte responses at +0x14,
// counted at +0x10, to the new count. Nothing when the count is the same.
// A count of zero destroys the old array (0x007C8F50 with the destructor
// 0x005B6DC0 over the count stored before it) and frees the block from
// four bytes lower (0x00652B10). Otherwise a new block of count * 12 + 4
// takes the count first and its elements are built (0x007C90A0 with the
// constructor 0x005AD650); the lesser of the two counts is assigned across
// (0x005BB260), the old array goes as above, and the new one takes its
// place.
using ResponsesDtorFn = void NFS_STDCALL(void* first, unsigned width,
                                         int count, void* destructor);
using ResponsesAssignFn = void NFS_THISCALL(void* self, const void* from);
namespace {

void DropResponses(unsigned char* array) {
    unsigned char* const block = array - 4;
    ::nfs::array::DestroyElements(
        array, 0xcu, At<int>(block,
            0), reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005b6dc0u)));
    ::nfs::memory::runtime::Release(block);
}

}  // namespace

void NFS_THISCALL SetCount_5bb370(void* self, unsigned count) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (count == At<unsigned>(at, 0x10))
        return;
    if (count == 0) {
        unsigned char* const array = At<unsigned char*>(at, 0x14);
        if (array != nullptr)
            DropResponses(::nfs::Opaque(array));
        At<unsigned>(at, 0x14) = 0;
        At<unsigned>(at, 0x10) = 0;
        return;
    }
    unsigned char* const block = static_cast<unsigned char*>(
        ::nfs::memory::runtime::Allocate(count * 0xcu + 4u));
    unsigned char* fresh = nullptr;
    if (block != nullptr) {
        At<unsigned>(block, 0) = count;
        fresh = block + 4;
        ::nfs::array::ConstructElements(
            fresh, 0xcu, static_cast<int>(count),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005ad650u),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005b6dc0u));
    }
    unsigned kept = At<unsigned>(at, 0x10);
    if (count < kept)
        kept = count;
    for (unsigned offset = 0; kept != 0; --kept, offset += 0xcu)
        ::nfs::CodeAt<ResponsesAssignFn>(0x005bb260u)(
            fresh + offset, At<unsigned char*>(at, 0x14) + offset);
    unsigned char* const array = At<unsigned char*>(at, 0x14);
    if (array != nullptr)
        DropResponses(::nfs::Opaque(array));
    At<unsigned char*>(at, 0x14) = fresh;
    At<unsigned>(at, 0x10) = count;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bb370, nfs::frontend::SetCount_5bb370);
NFS_DIAGNOSTIC_CODE(0x005bb370, nfs::frontend::SetCount_5bb370);
