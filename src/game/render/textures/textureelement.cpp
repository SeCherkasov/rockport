#include "game/egami/shape_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::egami {
unsigned Measure_7e9bf0(const void* self);
}  // namespace nfs::egami
namespace nfs::sweep53 {
}  // namespace nfs::sweep53



// A single texture element made from a descriptor: the one-element
// sibling of render/realshapecreate.cpp (same allocation and layout calls).

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007E9BF0, cdecl, one word: bytes the image of a descriptor needs.
using Size7eab50Fn = unsigned(const void* info);
// 0x007E9430, cdecl, seven words: tagged allocation (render/realallocate).
// 0x007EA9A0, thiscall, `ret 0x4`: writes the element from the descriptor.
using Write7eab50Fn = void NFS_THISCALL(void* element, const void* info);

// 0x007EAB50, 82 bytes. Allocates "Created Texture Element" (0x008C1938)
// of the descriptor's size, aligned 0x80/0x20, with the caller's tag, the
// file 0x008C18B0 and line 0x1EC; the original pushes the six trailing
// words before sizing and pops only the descriptor. The element is written
// (0x007EA9A0) and bit 0x400 of its first word set. Cdecl, bare `ret`, the
// element in eax.
void* Create_7eab50(const void* info, unsigned tag) {
    const unsigned size = ::nfs::Named<Size7eab50Fn>(&::nfs::egami::Measure_7e9bf0)(info);
    void* const element = ::nfs::egami::ShapeMemory::Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C1938)), size, 0x80u, 0x20u, tag,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C18B0)), 0x1ecu);
    ::nfs::CodeAt<Write7eab50Fn>(0x007ea9a0u)(element, info);
    At<unsigned>(element, 0x0) = (At<unsigned>(element, 0x0) & ~0x400u) |
                                 0x400u;
    return element;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x007EAB50, nfs::render::Create_7eab50);
NFS_DIAGNOSTIC_CODE(0x007EAB50, nfs::render::Create_7eab50);
