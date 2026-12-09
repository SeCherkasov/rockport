#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
int NFS_THISCALL NotifyHeld_585d00(void* self);
using NotifyHeld_585d00Fn = int NFS_THISCALL(void* self);
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* FindKeyed_585b50(unsigned key);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// UnloadFont, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
containers::RingLinks* LoadedFontRing() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(bss_0091D904));
}

void NFS_THISCALL ReleaseLoadedFonts(containers::RingLinks* ring) {
    auto* const head = static_cast<volatile containers::RingLinks*>(ring);
    for (void* font = head->next; font != ring; font = head->next) {
        auto* const links = static_cast<volatile containers::RingLinks*>(font);
        void* const previous = links->previous;
        void* const next = links->next;
        static_cast<volatile containers::RingLinks*>(previous)->next = next;
        static_cast<volatile containers::RingLinks*>(next)->previous = previous;
        Named<NotifyHeld_585d00Fn>(&NotifyHeld_585d00)(font);
        memory::runtime::Release(font);
    }
}

void ReleaseSharedLoadedFonts() { ReleaseLoadedFonts(LoadedFontRing()); }

int InitializeLoadedFontRegistry() {
    containers::RingLinks::InitializeSentinel(LoadedFontRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSharedLoadedFonts);
}

}  // namespace

// 0x0059AC10, 73 bytes. Font unload: a record whose first word is not
// 0x00030201 answers 0. Otherwise the font named at +0x8 (FEHashUpper,
// 0x005AF1C0, cdecl; FindFont, 0x00585B50, cdecl) is, when loaded,
// unlinked from its ring (next +0x0, prev +0x4), torn down (0x00585D00,
// thiscall, bare `ret`) and freed (0x00652B00, cdecl); answers 1 either
// way. cdecl, bare `ret`.
using Hash59ac10Fn = unsigned(const char* name);
using Find59ac10Fn = void*(unsigned hash);
using Free59ac10Fn = void* (void* block);

int UnloadFont_59ac10(void* record) {
    if (At<unsigned>(record, 0x0) != 0x00030201u) {
        return 0;
    }
    const unsigned hash = ::nfs::Named<Hash59ac10Fn>(&::nfs::str::HashUpperUnsigned)(
        static_cast<const char*>(record) + 0x8);
    void* const font = ::nfs::Named<Find59ac10Fn>(&::nfs::frontend::FindKeyed_585b50)(hash);
    if (font != nullptr) {
        void* const next = At<void*>(font, 0x0);
        void* const prev = At<void*>(font, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        ::nfs::Named<::nfs::frontend::NotifyHeld_585d00Fn>(&::nfs::frontend::NotifyHeld_585d00)(font);
        ::nfs::memory::runtime::Release(font);
    }
    return 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059ac10, nfs::frontend::UnloadFont_59ac10);
NFS_DIAGNOSTIC_CODE(0x0059ac10, nfs::frontend::UnloadFont_59ac10);

NFS_BIND_CODE(0x00594390, nfs::frontend::ReleaseLoadedFonts);
NFS_DIAGNOSTIC_CODE(0x00594390, nfs::frontend::ReleaseLoadedFonts);
NFS_BIND_CODE(0x00886690, nfs::frontend::InitializeLoadedFontRegistry);
NFS_DIAGNOSTIC_CODE(0x00886690, nfs::frontend::InitializeLoadedFontRegistry);
