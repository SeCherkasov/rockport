#include "core/original_data/shared/online_mixed_operands.h"
#include <cstddef>
#include "game/memory/allocation/memory_allocator.h"

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/save/storage_records.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089c360.h"
#include "game/frontend/map/map_item.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/legacy/class_0089d784.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned Choose_511820();
unsigned char ButtonByte_571e80(const char* name);
void NFS_THISCALL Place_5742d0(void* self);
void PlaceElementOrigin_524cc0(void* element, float across, float down);
void SetExtentX_515380(void* item, float amount);
void SetExtentY_515450(void* item, float amount);
}  // namespace nfs::frontend
namespace nfs::str {
short* WidenCopy(short* dst, const char* src);
}  // namespace nfs::str
namespace nfs::sweep52 {
void* NFS_THISCALL Construct_526320(void* self);
}  // namespace nfs::sweep52

// Centre, Construct, Destroy, Hide and others, zFe.obj.

namespace nfs::frontend {
void* Lookup_518380(int index);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Copied as four consecutive DWORDs by the storage backend and the AV player.
struct SavePlayerInterfaces {
    using LookupEntry = void*(int);

    void* router;
    void* fileInterface;
    void* streamInterface;
    LookupEntry* lookupEntry;
};
static_assert(sizeof(SavePlayerInterfaces) == 0x10);
static_assert(offsetof(SavePlayerInterfaces, router) == 0);
static_assert(offsetof(SavePlayerInterfaces, fileInterface) == 4);
static_assert(offsetof(SavePlayerInterfaces, streamInterface) == 8);
static_assert(offsetof(SavePlayerInterfaces, lookupEntry) == 0xc);

// The prefix provider receives the cursor base, not the embedded record.
struct StartupSaveCursor {
    save::StorageCountedValue* current;
    save::StorageCountedValue initial;
};
static_assert(sizeof(StartupSaveCursor) == 0xc);
static_assert(offsetof(StartupSaveCursor, current) == 0);
static_assert(offsetof(StartupSaveCursor, initial) == 4);

struct StartupSaveState {
    const SavePlayerInterfaces* publishedInterfaces;
    StartupSaveCursor cursor;
    SavePlayerInterfaces interfaces;
    unsigned initializedParts;
};
static_assert(offsetof(StartupSaveState, cursor) == 0x04);
static_assert(offsetof(StartupSaveState, interfaces) == 0x10);
static_assert(offsetof(StartupSaveState, initializedParts) == 0x20);
static_assert(sizeof(StartupSaveState) == 0x24);

StartupSaveState& StartupSaveStorage() {
    static constinit StartupSaveState state{};
    return state;
}

void InitializeStartupSaveCursor(StartupSaveCursor& cursor) {
    cursor.initial.Initialize();
    volatile StartupSaveCursor& fields = cursor;
    fields.current = &cursor.initial;
    fields.initial.count = 1;
    fields.initial.value = 0;
}

}  // namespace

// 0x00526660, 407 bytes. Called by 0x005435D0. Two function-local statics
// guarded by the bits of [0x0091CCA4]: bit 1 zeroes the four words at
// 0x0091CC94, bit 2 runs 0x007F3EEF on 0x0091CC8C and then sets
// [0x0091CC88] = 0x0091CC8C, [0x0091CC8C] = 1, [0x0091CC90] = 0. While
// [0x0091CC84] is zero the block at 0x0091CC94 is filled once: its first
// word from [0x00910EF4], a 0x28-byte object (vtable 0x0089CCE0, +0x4 = 1,
// +0xC = 0x1000, +0x10..+0x20 zero, byte +0x24 zero; +0x8 is not written),
// a 0x24-byte one built by 0x00526320, the code address 0x00518380, and
// [0x0091CC84] = 0x0091CC94. Then +0xD0 = 0x0091CC88, the wide name at
// +0x7C is copied from 0x0089CD34 (0x004611C0), a 0x4C-byte object is built
// on it by 0x007F3D3F (thiscall, `ret 0x10`, with 0, 0, 0) into +0x34 and
// registered through 0x007F3E24 (cdecl: 0x0091CC94, 0x008F399C, it),
// whose answer lands at +0xC8; +0xC4 and +0x10 clear. Every block comes
// from 0x00652AD0. The frame only covers the new blocks. Thiscall, bare
// `ret`.
using Init526660MakeFn = void* NFS_THISCALL(void* self);
using Init526660CopyFn = short*(short* target, const char* source);
using Init526660BuildFn = void* NFS_THISCALL(void* self, short* name,
                                             unsigned, unsigned, unsigned);
using Init526660AddFn = unsigned(void* block, void* kind, void* object);

void NFS_THISCALL Init_526660(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    StartupSaveState& state = StartupSaveStorage();
    volatile StartupSaveState& control = state;
    SavePlayerInterfaces& interfaces = state.interfaces;
    volatile SavePlayerInterfaces& slots = interfaces;
    constexpr unsigned kInterfacesInitialized = 1u;
    constexpr unsigned kCursorInitialized = 2u;
    unsigned guard = control.initializedParts;
    if ((guard & kInterfacesInitialized) == 0) {
        guard |= kInterfacesInitialized;
        control.initializedParts = guard;
        slots.router = nullptr;
        slots.fileInterface = nullptr;
        slots.streamInterface = nullptr;
        slots.lookupEntry = nullptr;
    }
    if ((guard & kCursorInitialized) == 0) {
        control.initializedParts = guard | kCursorInitialized;
        InitializeStartupSaveCursor(state.cursor);
    }
    if (control.publishedInterfaces == nullptr) {
        slots.router = ::nfs::memory::SharedAllocatorPublication();
        void* const first = ::nfs::memory::runtime::Allocate(0x28u);
        if (first != nullptr) {
            At<unsigned>(first, 0x0) = NFS_AT(rdata_0089CCE0);
            At<unsigned>(first, 0x4) = 1;
            At<unsigned>(first, 0xc) = 0x1000u;
            At<unsigned>(first, 0x10) = 0;
            At<unsigned>(first, 0x14) = 0;
            At<unsigned>(first, 0x18) = 0;
            At<unsigned>(first, 0x1c) = 0;
            At<unsigned>(first, 0x20) = 0;
            At<unsigned char>(first, 0x24) = 0;
        }
        slots.fileInterface = first;
        void* second = ::nfs::memory::runtime::Allocate(0x24u);
        if (second != nullptr)
            second = ::nfs::Named<Init526660MakeFn>(&::nfs::sweep52::Construct_526320)(second);
        slots.streamInterface = second;
        slots.lookupEntry = &Lookup_518380;
        control.publishedInterfaces = &interfaces;
    }
    short* const name = reinterpret_cast<short*>(at + 0x7c);
    ::nfs::StoreWord(at, 0xd0, &state.cursor);
    ::nfs::Named<Init526660CopyFn>(&::nfs::str::WidenCopy)(
        name, reinterpret_cast<const char*>(NFS_AT(rdata_0089CD24, 0x10)));
    void* item = ::nfs::memory::runtime::Allocate(0x4cu);
    if (item != nullptr)
        item = ::nfs::CodeAt<Init526660BuildFn>(0x007f3d3fu)(item, name, 0, 0, 0);
    At<void*>(at, 0x34) = item;
    const unsigned answer = ::nfs::CodeAt<Init526660AddFn>(0x007f3e24u)(
        &interfaces,
        reinterpret_cast<void*>(NFS_AT(data_008F399C)), item);
    At<unsigned>(at, 0xc4) = 0;
    At<unsigned>(at, 0x10) = 0;
    At<unsigned>(at, 0xc8) = answer;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00529280, 136 bytes. Destructor body: vtable 0x0089CF60, the seven
// blocks at +0x130..+0x144 and +0x14C freed through 0x00652B00 (cdecl, one
// word; +0x144 cleared after its block is read for the seventh call and
// before it runs), +0x14C cleared, the word pointed to by 0x0091CA20
// cleared, and a tail jump to the base destructor 0x00528E30. thiscall, no
// stack words, `ret`.
using Free529280Fn = void* (void* block);
using Base529280Fn = void NFS_THISCALL(void* self);

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0052C360, 92 bytes. Constructor: vtable 0x0089D344, an empty ring at
// +0xC (both links at itself), the byte at +0x14 set, then 0x0051DCF0
// (thiscall, `ret 0x8`) with both arguments. The EH frame only unwinds.
// thiscall, `ret 0x8`, answers self.
using Init52c360Fn = void NFS_THISCALL(void* self, unsigned first,
                                       unsigned second);

void* NFS_THISCALL Construct_52c360(void* self, unsigned first,
                                    unsigned second) {
    unsigned char* const ring = static_cast<unsigned char*>(self) + 0xc;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089D344);
    At<void*>(ring, 0x0) = ring;
    At<void*>(ring, 0x4) = ring;
    At<unsigned char>(self, 0x14) = 1;
    ::nfs::CodeAt<Init52c360Fn>(0x0051dcf0u)(self, first, second);
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
using Plain513aa0Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0052C450, 83 bytes. Destructor: vtable 0x0089D34C, then the lists at
// +0x10 (0x00527B80) and +0x8 (0x00527B50) cleared, both thiscall. The EH
// frame only unwinds. thiscall, bare `ret`.
void NFS_THISCALL Destroy_52c450(void* self) {
    static_cast<SliderRowList*>(self)->Destroy();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0052EDF0, 28 bytes. Shows the objects at +0x38 and +0x3C of the
// argument (0x00514CC0, cdecl, the second call a tail jump). Cdecl, `jmp`.
void Show_52edf0(void* widget) {
    FEObject::ShowTree(static_cast<FEObject*>(At<void*>(widget, 0x38u)));
    FEObject::ShowTree(static_cast<FEObject*>(At<void*>(widget, 0x3cu)));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using CentreFn_52f5c0 = void(void* element, void* across, void* down);

}  // namespace

// 0x0052F5C0, 24 bytes. Centre of the element at +0x0C into the pair at
// the argument (0x00524EE0, cdecl: element, &x, &y). Thiscall, one stack
// word, `ret 0x4`.
void NFS_THISCALL Centre_52f5c0(void* self, unsigned char* pair) {
    ::nfs::CodeAt<CentreFn_52f5c0>(0x00524ee0u)(At<void*>(self, 0xcu), pair,
                                                pair + 4);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using PlaceFn_52f5e0 = void(void* element, unsigned across, unsigned down);

}  // namespace

// 0x0052F5E0, 26 bytes, slot 5 of 0x0089C334 and slot 1 of 0x0089D768.
// Places the element at +0x0C at the pair of words at the argument
// (0x00525050, cdecl, words moved as raw bits). Thiscall, one stack word,
// `ret 0x4`.
void NFS_THISCALL Place_52f5e0(void* self, void* pair) {
    auto* const object = static_cast<::nfs::frontend::MapItem*>(self);
    ::nfs::CodeAt<PlaceFn_52f5e0>(0x00525050u)(
        object->field_c, At<unsigned>(pair, 0x0u),
        At<unsigned>(pair, 0x4u));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0052F710, 52 bytes. Scales the object at +0xC by the argument: the
// product with +0x18 goes to 0x00515380 and the product with +0x1C to
// 0x00515450 (both cdecl, the object and a float), each rounded to float
// by the `fstp` into its argument slot. thiscall, `ret 0x4`.
using Scale52f710Fn = void(void* object, float value);

void NFS_THISCALL Scale_52f710(void* self, float factor) {
    auto* const object = static_cast<::nfs::frontend::Class_0089D784*>(self);
    ::nfs::Named<Scale52f710Fn>(&::nfs::frontend::SetExtentX_515380)(
        object->field_c, factor * object->field_18);
    ::nfs::Named<Scale52f710Fn>(&::nfs::frontend::SetExtentY_515450)(
        object->field_c, factor * object->field_1c);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0052F750, 24 bytes, slot 11 of 0x0089D768. Shows the objects at +0x0C
// and +0x3C (0x00514CC0). Thiscall, no stack words, `ret`.
void NFS_THISCALL Show_52f750(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_0089D784*>(self);
    FEObject::ShowTree(reinterpret_cast<FEObject*>(object->field_c));
    FEObject::ShowTree(reinterpret_cast<FEObject*>(object->field_3c));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0052F770, 26 bytes, slot 12 of 0x0089D768. Hides the objects at +0x0C
// and +0x3C (0x00514C70). Thiscall, no stack words, `ret`.
void NFS_THISCALL Hide_52f770(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_0089D784*>(self);
    FEObject::HideTree(reinterpret_cast<FEObject*>(object->field_c));
    FEObject::HideTree(reinterpret_cast<FEObject*>(object->field_3c));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0052F890, 125 bytes. Destructor: vtable 0x0089D7B8, the streaming
// texture packs waited out (0x00503380, cdecl, null), the texture chosen
// by 0x00511820 (cdecl, ignores ecx) unloaded through a one-word stack
// array (0x00503360, cdecl, array and count 1), the member at +0x48
// destroyed (0x0051F4B0, thiscall) and the base follows (0x00572360).
// FuncInfo 0x008D14C0, no try blocks. Thiscall, `ret`.
using Dtor52f890ChooseFn = unsigned();

void NFS_THISCALL Destroy_52f890(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089D768, 0x50);
    ::nfs::file::StreamedTextureBindings::WaitForPack(nullptr);
    unsigned hashes[1];
    hashes[0] = ::nfs::Named<Dtor52f890ChooseFn>(&::nfs::frontend::Choose_511820)();
    ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(hashes, 1);
    reinterpret_cast<::nfs::frontend::RapSheetRivalStreamer*>(
        static_cast<unsigned char*>(self) + 0x48)->Destroy();
    reinterpret_cast<::nfs::frontend::BaseScreen*>(self)->Destroy();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0059BFB0, 54 bytes. UIWidgetMenu::SetOption: a different, non-null
// previous option (+0x34) is left through its slot +0x28; the new one is
// stored, entered through its slot +0x24 with the word +0x10 when it is
// non-null, and UIWidgetMenu::UpdateCursorPos (0x00593B10, thiscall)
// runs. thiscall, `ret 0x4`.
using Leave59bfb0Fn = void NFS_THISCALL(void* self);

// 0x00530570, 50 bytes. After 0x005742D0 (thiscall) the object at +0x44 is
// placed by 0x00524CC0 (cdecl) at (+0xC less [0x0089D8D0], +0x10 plus
// [0x0089D8D4]), each a single float operation rounded by its `fstp`.
// thiscall, bare `ret`.
using Place530570Fn = void(void* object, float x, float y);

void NFS_THISCALL Place_530570(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_0089C360*>(self);
    ::nfs::Named<Leave59bfb0Fn>(&::nfs::frontend::Place_5742d0)(self);
    const float y = object->field_10 + NFS_OBJ(sharedFloat11);
    const float x = object->field_c - NFS_OBJ(rdata_0089D8D0);
    ::nfs::Named<Place530570Fn>(&::nfs::frontend::PlaceElementOrigin_524cc0)(object->field_44, x, y);
}

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00526660, nfs::frontend::Init_526660);
NFS_DIAGNOSTIC_CODE(0x00526660, nfs::frontend::Init_526660);
NFS_BIND_CODE(0x0052c360, nfs::frontend::Construct_52c360);
NFS_DIAGNOSTIC_CODE(0x0052c360, nfs::frontend::Construct_52c360);
NFS_BIND_CODE(0x0052c450, nfs::frontend::Destroy_52c450);
NFS_DIAGNOSTIC_CODE(0x0052c450, nfs::frontend::Destroy_52c450);
NFS_BIND_CODE(0x0052c4b0,
            nfs::memory::DeleteOwnedStorage<0x0052c4b0,
                &nfs::frontend::Destroy_52c450>);
NFS_DIAGNOSTIC_CODE(0x0052c4b0,
            nfs::memory::DeleteOwnedStorage<0x0052c4b0,
                &nfs::frontend::Destroy_52c450>);
NFS_BIND_CODE(0x0052edf0, nfs::frontend::Show_52edf0);
NFS_DIAGNOSTIC_CODE(0x0052edf0, nfs::frontend::Show_52edf0);
NFS_BIND_CODE(0x0052f5c0, nfs::frontend::Centre_52f5c0);
NFS_DIAGNOSTIC_CODE(0x0052f5c0, nfs::frontend::Centre_52f5c0);
NFS_BIND_CODE(0x0052f5e0, nfs::frontend::Place_52f5e0);
NFS_DIAGNOSTIC_CODE(0x0052f5e0, nfs::frontend::Place_52f5e0);
NFS_BIND_CODE(0x0052f710, nfs::frontend::Scale_52f710);
NFS_DIAGNOSTIC_CODE(0x0052f710, nfs::frontend::Scale_52f710);
NFS_BIND_CODE(0x0052f750, nfs::frontend::Show_52f750);
NFS_DIAGNOSTIC_CODE(0x0052f750, nfs::frontend::Show_52f750);
NFS_BIND_CODE(0x0052f770, nfs::frontend::Hide_52f770);
NFS_DIAGNOSTIC_CODE(0x0052f770, nfs::frontend::Hide_52f770);
NFS_BIND_CODE(0x0052f890, nfs::frontend::Destroy_52f890);
NFS_DIAGNOSTIC_CODE(0x0052f890, nfs::frontend::Destroy_52f890);
NFS_BIND_CODE(0x00548000,
            nfs::memory::DeleteOwnedStorage<0x00548000,
                &nfs::frontend::Destroy_52f890>);
NFS_DIAGNOSTIC_CODE(0x00548000,
            nfs::memory::DeleteOwnedStorage<0x00548000,
                &nfs::frontend::Destroy_52f890>);
NFS_BIND_CODE(0x00530570, nfs::frontend::Place_530570);
NFS_DIAGNOSTIC_CODE(0x00530570, nfs::frontend::Place_530570);
