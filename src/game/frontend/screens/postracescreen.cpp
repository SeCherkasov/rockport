#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/sim/interface_index_storage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/sim/registered_interface.h"
#include "game/sim/world.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/eshowresults.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
void* ClearField74_41ace0();
}  // namespace nfs::ai
namespace nfs::frontend {
unsigned BitOfIndex_573020(unsigned index);
unsigned char AskPhotoAllowed_542670(int slot, unsigned char allow, unsigned char forced);
unsigned char NFS_THISCALL NameMatches_516b90(void* self, const char* name);
void NFS_THISCALL Snapshot_56a440(void* self, void* racer, void* stats, int place);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep48 {
void NFS_THISCALL PopModal_5425d0(void* self);
}  // namespace nfs::sweep48



// 0x00642140, 389 bytes, thiscall -- `ret 0x8`, two stack words, `this` in ecx
// (`mov edi,ecx` at 0x00642158). It answers `this` (`mov eax,edi` at
// 0x006422B4) on every one of its three exits. Six callers: 0x0057C660,
// 0x005A7D20, 0x005A7EA0, 0x00605690, 0x0060AC20 and 0x00642300.
//
// The head is an SEH frame -- `push -1; push 0x879998; mov fs:0,esp` -- with
// the try level at the return address minus four (zeroed at 0x00642173) and
// `this` spilled into the `push ecx` slot at 0x0064215A for the unwind
// funclet. The module is built without exceptions, so the frame is not
// reproduced; the precedent is src/game/attrib/legacy/create.cpp.
//
// Three pushes stand when the arguments are read, so [esp+0x1C] is the first
// word and [esp+0x20] the second -- a byte. They become self+0x8 and the byte
// at self+0xC; self+0x4 takes 0x10 and self+0x0 the table at 0x008A7DD4.
//
// 0x00542670 is then asked with (0, 1, 0), and a false answer together with a
// non-zero byte at self+0xC ends the body at 0x006422B0 with nothing else
// done.
//
// self+0x8 picks the screen: 0 is 'PostRace_Results.fng' and 1 is
// 'PostRace_Pursuit.fng'. Any other value leaves through 0x006422AF, again
// with nothing done -- the name would have been unset.
//
// Only the pursuit screen walks the vehicle. The walk opens on a pointer the
// original proves null on one branch and dereferences on the next
// (`xor ecx,ecx` at 0x006421D4, `mov eax,[ecx]` at 0x006421D6), so that null
// takes the barrier from opaque.h. Every step is guarded after that: slot 1 of
// the pointer's table, then 0x005D59F0 keyed 0x004040E0 over its +0x4, then
// slot 43 of what that found and slot 40 of what slot 43 answered. The word
// 0x0040E180 leaves in the second argument slot -- which `ret 0x8` makes the
// callee's own -- is read back at 0x00642216 and handed to 0x0056A440 with -1.
//
// The mask the screen is opened with is the bit of the signed byte at
// [0x91CF90]+0xC, and the bit of +0xD is added when the word at 0x00988E04 is
// exactly one or when bit 2 of [0x91CF90]+0x12C is set together with a byte
// of 2 at [0x91CF90] itself. `dec; neg; sbb; inc` at 0x0064225C is that
// equal-to-one test written without a branch.

namespace nfs::frontend {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// 0x00542670: cdecl, bare `ret`, three stack words, answers al. Ours as
// nfs::frontend::AskPhotoAllowed_542670.
using AskPhotoFn = unsigned char(int slot, unsigned char allow,
                                 unsigned char forced);

// 0x0041ACE0: cdecl, bare `ret`, no stack words. Ours as
// nfs::ai::ClearField74_41ace0.
using ClearFieldFn = void*();

// 0x005D59F0: thiscall, `ret 0x4`. Ours as nfs::stl::SortedFindValue8.
using FindValueFn = void* NFS_THISCALL(void* self, unsigned key);

// 0x0040E180: thiscall, `ret 0x4`, answers al. Ours as
// RegisteredInterface::FindNative<Kind::Perpetrator>.
using FetchFn = unsigned char NFS_THISCALL(void* self, void** out);

// 0x0056A440: thiscall, `ret 0xC`. Not ours yet.
using PublishFn = void NFS_THISCALL(void* self, void* first, void* second,
                                    int third);

// 0x00573020: cdecl, bare `ret`, one stack word. Ours as
// nfs::frontend::BitOfIndex_573020.
using BitOfIndexFn = unsigned(unsigned index);

// 0x006E8DF0: cdecl, bare `ret`, no stack words. Ours as
// nfs::sim::SimulationWorld::UserMode.

// 0x00516B90: thiscall, `ret 0x4`, answers al. Ours as
// nfs::frontend::NameMatches_516b90.
using NameMatchesFn = unsigned char NFS_THISCALL(void* self, const char* name);

// 0x005425D0: thiscall, bare `ret`, no stack words. Ours as
// nfs::sweep48::PopModal_5425d0.
using PopModalFn = void NFS_THISCALL(void* self);

// 0x005257F0: thiscall, `ret 0x10`. Ours as
// nfs::frontend::OpenScreen_5257f0.
using OpenScreenFn = void NFS_THISCALL(void* self, unsigned char* name,
                                       void* payload, void* extra, char quiet);

// Slot 1 of the pointer's own table, and slots 43 and 40 further in: thiscall
// with nothing pushed.
using SlotFn = void* NFS_THISCALL(void* self);

void WalkVehicle() {
    void* holder = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u) {
        holder = *static_cast<void**>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)));
    }
    holder = ::nfs::Opaque(holder);

    void* const owner = reinterpret_cast<SlotFn*>(VtableOf(holder)[1])(holder);
    if (owner == nullptr) {
        return;
    }

    void* const vehicle = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(owner, 0x4), CodeAddress(0x004040e0u));
    if (vehicle == nullptr) {
        return;
    }

    void* carried = nullptr;
    ::nfs::Named<FetchFn>(&::nfs::sim::RegisteredInterface::FindNative<
            ::nfs::sim::RegisteredInterface::Kind::Perpetrator>)(vehicle, &carried);

    void* const first =
        reinterpret_cast<SlotFn*>(VtableOf(vehicle)[43])(vehicle);
    if (first == nullptr) {
        return;
    }

    void* const second = reinterpret_cast<SlotFn*>(VtableOf(first)[40])(first);
    ::nfs::Named<PublishFn>(&::nfs::frontend::Snapshot_56a440)(
        &::nfs::frontend::CurrentPursuitData(), second, carried, -1);
}

}  // namespace

void* NFS_THISCALL EShowResults_EShowResults(void* self, unsigned which,
                                                  unsigned char quiet) {
    auto* const eshowresults = static_cast<EShowResults*>(self);
    eshowresults->field_4 = 0x10;
    eshowresults->field_0 = NFS_AT(rdata_008A7DC4, 0x10);
    eshowresults->field_8 = which;
    eshowresults->field_c = quiet;

    if (::nfs::Named<AskPhotoFn>(&::nfs::frontend::AskPhotoAllowed_542670)(0, 1, 0) == 0u &&
        eshowresults->field_c != 0u) {
        return self;
    }

    ::nfs::Named<ClearFieldFn>(&::nfs::ai::ClearField74_41ace0)();

    unsigned char* name;
    if (eshowresults->field_8 == 0u) {
        name = reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089E778));
    } else if (eshowresults->field_8 == 1u) {
        name = reinterpret_cast<unsigned char*>(NFS_AT(rdata_00897210));
    } else {
        return self;
    }

    if (eshowresults->field_8 == 1u) {
        WalkVehicle();
    }

    unsigned mask = ::nfs::Named<BitOfIndexFn>(&::nfs::frontend::BitOfIndex_573020)(
        static_cast<unsigned>(static_cast<int>(
            At<signed char>(NFS_OBJ(bss_0091CF90, .field_00), 0xc))));

    void* const hub = NFS_OBJ(bss_0091CF90, .field_00);
    unsigned forced = 0u;
    if ((At<unsigned char>(hub, 0x12c) & 4u) != 0u &&
        At<unsigned char>(hub, 0x0) == 2u) {
        forced = 1u;
    }

    if (::nfs::sim::SimulationWorld::UserMode() == 1u || forced != 0u) {
        mask |= ::nfs::Named<BitOfIndexFn>(&::nfs::frontend::BitOfIndex_573020)(
            static_cast<unsigned>(static_cast<int>(
                At<signed char>(NFS_OBJ(bss_0091CF90, .field_00), 0xd))));
    }

    if (::nfs::Named<NameMatchesFn>(&::nfs::frontend::NameMatches_516b90)(
            NFS_OBJ(publishedFrontendController), Text(NFS_AT(rdata_0089CBF0))) != 0u) {
        ::nfs::Named<PopModalFn>(&::nfs::sweep48::PopModal_5425d0)(NFS_OBJ(publishedFrontendController));
    }

    ::nfs::frontend::ScreenPackageStack::PushAs<OpenScreenFn>(
        NFS_OBJ(publishedFrontendController), name, nullptr,
        reinterpret_cast<void*>(mask), 0);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00642140, nfs::frontend::EShowResults_EShowResults);
NFS_DIAGNOSTIC_CODE(0x00642140, nfs::frontend::EShowResults_EShowResults);
