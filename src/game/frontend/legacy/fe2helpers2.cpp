#include "game/time/published_clock_ticks.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/base_screen.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/ingameanytutorialscreen.h"
#include "game/frontend/screens/loading_tip_presentation.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* self);;
using Reset_6c0a30Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL NameMatches_516b90(void* self, const char* name);
void ClearSubtree(void* node);
void MarkSubtree(void* node);
void NFS_THISCALL Clear_526050(void* self);
void PublishTurn_514e20(void* self, float angle);
void SetField24_515b90(void* object, unsigned value);
void SetNamedValue_571f30(const char* name, unsigned value);
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// Append, Check, Construct, Destroy and others, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

// 0x006C0A30 answers in eax; the named seat drops it.
using This6c0a30Fn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x0057A420, 25 bytes. Constructor: the polygon at +0x10 (0x006C0A30)
// and +0xB4 cleared. Thiscall, no stack words, `ret`, answers this.
void* NFS_THISCALL Construct_57a420(void* self) {
    ::nfs::Named<::nfs::render::Reset_6c0a30Fn>(&::nfs::render::Reset_6c0a30)(
        static_cast<unsigned char*>(self) + 0x10);
    At<unsigned>(self, 0xb4u) = 0u;
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0057A450, 36 bytes. Links the item (its node at +0x4, or none for a
// null item) at the tail of the ring whose head sits at +0x4: the old
// last node's next and the head's prev become the node, the node's prev
// the old last, its next the head. No callers in the image. Thiscall,
// one stack word, `ret 0x4`.
void NFS_THISCALL Append_57a450(void* self, void* item) {
    unsigned char* const node =
        item != nullptr ? static_cast<unsigned char*>(item) + 0x4 : nullptr;
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x4;
    void* const last = At<void*>(head, 0x4);
    At<void*>(last, 0x0) = node;
    At<void*>(head, 0x4) = node;
    At<void*>(node, 0x4) = last;
    At<void*>(node, 0x0) = head;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0057DEA0, 98 bytes. Destructor body: back to the class vtable
// 0x008A0F70, the streaming texture whose hash is at +0x2C is unloaded
// through 0x00503360 (cdecl, a pointer to one hash and the count 1), then
// the base is destroyed by 0x00572360. The EH frame only unwinds.
// thiscall, no stack words, `ret`.

void NFS_THISCALL Destroy_57dea0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A0F64, 0xc);
    unsigned hash = At<unsigned>(self, 0x2c);
    ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&hash, 1);
    reinterpret_cast<::nfs::frontend::BaseScreen*>(self)->Destroy();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x0057DFA0, 147 bytes. Load screen setup: a null description +0x34
// defaults to 0x8f3e78; its name is formatted as "%s_DESC" (0x8a0f88) and
// "%s_HEADER" (0x8a0f7c) and hashed (0x573140) into the strings
// 0xC5FBC710 and 0x0D555245 of the package +0x10 (0x525220); the image
// 0xC9D77CB6 (0x5251a0) takes the texture +0x2C (0x515b90), the object
// 0x3248E720 starts 0x5079C8F8 (0x524920) and +0x30 takes the clock at
// 0x925b14. Thiscall, no stack words, bare ret.
void NFS_THISCALL Setup_57dfa0(void* self) {
    using HashFormattedFn = unsigned(const char*, ...);
    using TextureFn = void(void*, unsigned);
    if (At<void*>(self, 0x34) == nullptr) {
        At<void*>(self, 0x34) = ::nfs::Opaque(LoadingTipCatalog::ForNumber(0));
    }
    if (At<void*>(self, 0x34) == nullptr) {
        return;
    }
    const unsigned desc = ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
        ImageText(NFS_AT(rdata_008A0F88)), At<const char*>(At<void*>(self, 0x34), 0));
    ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10), 0xc5fbc710u,
                                    desc);
    const unsigned header = ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
        ImageText(NFS_AT(rdata_008A0F7C)), At<const char*>(At<void*>(self, 0x34), 0));
    ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10), 0x0d555245u,
                                    header);
    const unsigned texture = At<unsigned>(self, 0x2c);
    void* const image =
        FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)), 0xc9d77cb6u, FEObjectKind::Image);
    ::nfs::Named<TextureFn>(&::nfs::frontend::SetField24_515b90)(image, texture);
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x10)), 0x3248e720u, 0x5079c8f8u, 1);
    At<unsigned>(self, 0x30) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
}

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0057E540, 107 bytes. Destructor body: table 0x8A0FD4, the flag
// 0x91cf68 cleared, the byte +0x4C goes to byte +0x1 of the front-end
// manager (0x516e10), the member +0x2C released (0x526050) and the base
// destructor 0x572360 runs. Thiscall, no stack words, bare ret.
void NFS_THISCALL Destroy_57e540(void* self) {
    static_cast<InGameAnyTutorialScreen*>(self)->Destroy();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057a420, nfs::frontend::Construct_57a420);
NFS_DIAGNOSTIC_CODE(0x0057a420, nfs::frontend::Construct_57a420);
NFS_BIND_CODE(0x0057a450, nfs::frontend::Append_57a450);
NFS_DIAGNOSTIC_CODE(0x0057a450, nfs::frontend::Append_57a450);
NFS_BIND_CODE(0x0057dea0, nfs::frontend::Destroy_57dea0);
NFS_DIAGNOSTIC_CODE(0x0057dea0, nfs::frontend::Destroy_57dea0);
NFS_BIND_CODE(0x0057dfa0, nfs::frontend::Setup_57dfa0);
NFS_DIAGNOSTIC_CODE(0x0057dfa0, nfs::frontend::Setup_57dfa0);
NFS_BIND_CODE(0x0057e540, nfs::frontend::Destroy_57e540);
NFS_DIAGNOSTIC_CODE(0x0057e540, nfs::frontend::Destroy_57e540);
