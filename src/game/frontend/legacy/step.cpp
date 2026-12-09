#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/input/events/typed_character_sequences.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/bustedmeter.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "game/frontend/text/textinputtracker.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL OnKey_5a3790(void* self, int key);
void NFS_THISCALL Refresh_573870(void* self);
}  // namespace nfs::frontend

// Game-code bodies from the night queue q2, address order from 0x005A01D0.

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

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x005A01D0, 156 bytes. HUD element constructor in the 0x5A0060 family:
// base table 0x8A1E80, list head at +0x8, package at +0x10, mask +0x18 =
// 0x800000, listener +0x30 (owner at +0x34) added with 0x5655F0 through
// 0x5D7930; then +0x30 gets 0x8A0388 and at once 0x8A248C, +0x38 byte and
// +0x3C cleared, bytes +0x50/+0x51 cleared, base table 0x8A2484. The third
// argument is not read. Answers self. The EH frame is dropped. Thiscall,
// three stack words, `ret 0xc`.
void* NFS_THISCALL Construct_5a01d0(void* self, void* owner, void* package,
                                   unsigned /*unused*/) {
    auto* const obj = static_cast<BustedMeter*>(self);
    using AddFn = void* NFS_THISCALL(void*, unsigned, void*);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    At<void*>(self, 0x8) = bytes + 0x8;
    At<void*>(self, 0xc) = bytes + 0x8;
    At<void*>(self, 0x10) = package;
    At<unsigned>(self, 0x18) = 0x800000u;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(self, 0x34) = owner;
    ::nfs::CodeAt<AddFn>(0x005d7930u)(owner, CodeAddress(0x005655f0u), bytes + 0x30);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A02A0, 0xe8);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A23F8, 0x94);
    At<unsigned char>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0;
    obj->field_50 = 0;
    obj->field_51 = 0;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A23F8, 0x8c);
    return self;
}

// 0x005A12D0, 170 bytes. Destructor body of a HUD element with two
// listeners: tables 0x8A261C at +0x0, 0x8A2630 at +0x30, 0x8A2618 at +0x38;
// the +0x38 listener then the +0x30 one reset to 0x890970 and removed from
// the lists at +0x3C / +0x34 (_IList::Remove 0x5D5A50); base table 0x8A1E80,
// then every node of the ring at +0x8 is unlinked and freed (bPNode::Free
// 0x466440), the head reread each turn. The EH frame is dropped. Thiscall,
// bare `ret`.
void NFS_THISCALL Destroy_5a12d0(void* self) {
    using RemoveFn = void NFS_THISCALL(void*, void*);
    using FreeFn = void(void*);
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2604, 0x18);
    At<unsigned>(self, 0x30) = NFS_AT(rdata_008A2630);
    At<unsigned>(self, 0x38) = NFS_AT(rdata_008A2604, 0x14);
    void* list = At<void*>(self, 0x3c);
    At<unsigned>(self, 0x38) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    ::nfs::CodeAt<RemoveFn>(0x005d5a50u)(list, bytes + 0x38);
    At<unsigned>(self, 0x30) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    ::nfs::CodeAt<RemoveFn>(0x005d5a50u)(At<void*>(self, 0x34), bytes + 0x30);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    void* const ring = bytes + 0x8;
    void* node = At<void*>(self, 0x8);
    while (node != ring) {
        void* const next = At<void*>(node, 0x0);
        void* const prev = At<void*>(node, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        ::nfs::memory::PooledListNodes::Release(node);
        node = At<void*>(ring, 0x0);
    }
}

void* NFS_THISCALL DeleteHudListWithTwoListeners(void* storage, unsigned flags) {
    Destroy_5a12d0(storage);
    if ((flags & 1u) != 0) {
        memory::runtime::Release(storage);
    }
    return storage;
}

template <unsigned Offset>
void* NFS_THISCALL DeleteHudListWithTwoListenersFromListener(void* listener, unsigned flags) {
    return DeleteHudListWithTwoListeners(static_cast<char*>(listener) - Offset, flags);
}

void* NFS_THISCALL Construct_5a6ec0(void* self, void* setup) {
    return static_cast<PostRaceResultsScreen*>(self)->Initialize(setup);
}

// 0x005A8700, 113 bytes. Key handler of the text entry screen: with byte
// +0x410 set and an input at +0x414 the key goes to 0x5A3790; otherwise,
// in state 3 of 0x925E90, 'q' or 'Q' (the input rechecked as absent)
// queues game message 0x62799A4C with 0, 0xFF (0x516C50 on 0x91CADC).
// Either way, when byte 0x8F8410 is set the key is fed to the typer at
// 0x8F8408 (0x65D9E0). Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL OnKey_5a8700(void* self, int key) {
    auto* const runtime = static_cast<volatile TextInputTracker*>(self);
    using KeyFn = bool NFS_THISCALL(void*, int);
    const unsigned char open = runtime->active;
    if (open != 0 && runtime->currentField != nullptr) {
        ::nfs::Named<KeyFn>(&::nfs::frontend::OnKey_5a3790)(self, key);
    } else if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3 &&
               (open == 0 || runtime->currentField == nullptr) &&
               (key == 0x71 || key == 0x51)) {
        PostScreenEvent(NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x62799a4cu), nullptr, 0xff);
    }
    auto* const easterEggs = CurrentEasterEggs();
    if (easterEggs->field_8 != 0) {
        ::nfs::input::TypedCharacterSequences::Feed(
            reinterpret_cast<::nfs::input::TypedSequenceState*>(easterEggs),
            static_cast<char>(key));
    }
}

void TextInputTracker::DispatchCharacter(int key) {
    OnKey_5a8700(Global(), key);
}

// 0x005AF2B0, 130 bytes. Unlinks a node from a hashed list: the head
// (+0x14) and tail (+0x18) follow it when it is one of them, its
// neighbours (+0x4 next, +0x8 previous) are joined, both links poisoned
// with 0xABADCAFE and the count +0x10 decremented. A node carrying an
// object at +0x14 also leaves bucket (+0x10 key mod +0x4) of the 16-byte
// buckets at +0x8 (FEMinList::RemNode 0x5AEF40); the object, reread, is
// destroyed through slot 0 with 1 when present, and +0x14 cleared. Null
// nodes are ignored. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Remove_5af2b0(void* self, void* node) {
    using RemoveFn = void NFS_THISCALL(void*, void*);
    using DeleteFn = void NFS_THISCALL(void*, int);
    if (node == nullptr) {
        return;
    }
    if (node == At<void*>(self, 0x14)) {
        At<void*>(self, 0x14) = At<void*>(node, 0x4);
    }
    if (node == At<void*>(self, 0x18)) {
        At<void*>(self, 0x18) = At<void*>(node, 0x8);
    }
    void* const previous = At<void*>(node, 0x8);
    if (previous != nullptr) {
        At<void*>(previous, 0x4) = At<void*>(node, 0x4);
    }
    void* const next = At<void*>(node, 0x4);
    if (next != nullptr) {
        At<void*>(next, 0x8) = At<void*>(node, 0x8);
    }
    At<unsigned>(node, 0x4) = 0xabadcafeu;
    At<unsigned>(node, 0x8) = 0xabadcafeu;
    --At<int>(self, 0x10);
    void* const object = At<void*>(node, 0x14);
    if (object == nullptr) {
        return;
    }
    const unsigned bucket = At<unsigned>(node, 0x10) % At<unsigned>(self, 0x4);
    ::nfs::CodeAt<RemoveFn>(0x005aef40u)(
        At<unsigned char*>(self, 0x8) + bucket * 16u, object);
    void* const owned = At<void*>(node, 0x14);
    if (owned != nullptr) {
        Slot<DeleteFn>(owned, 0x0)(owned, 1);
    }
    At<void*>(node, 0x14) = nullptr;
}

// 0x005B3DF0, 137 bytes. Places an object's anchor through a view: when
// `view` is present and the object's transform id (word +0x20) is nonzero,
// the view's slot +0x2C (thiscall, id and a 16-float matrix) is asked for
// the matrix; granted, the anchor (+0x1C of the object's data at +0x2C)
// goes through it (FEMultMatrix 0x5B0080, cdecl, into a zeroed three-float
// result) and x (through the x87, fld/fstp) and y are written to `out`.
// Otherwise the anchor's x and y are copied as words. Stdcall, three
// words, `ret 0xc`. The object comes first and the view second: the
// original takes the view from [esp+0x8] (0x005B3DF0) and the object from
// [esp+0x54] after 0x50 bytes of frame, and both callers in 0x005B9640 push
// out, view, object in that order (0x005B9702..0x005B9704).
void NFS_STDCALL PlaceAnchor_5b3df0(void* object, void* view, float* out) {
    using MatrixFn = bool NFS_THISCALL(void*, unsigned, void*);
    using MultiplyFn = void(float* out, const void* matrix, const void* in);
    if (view != nullptr) {
        const unsigned id = At<unsigned short>(object, 0x20);
        if (id != 0) {
            float matrix[16];
            if (Slot<MatrixFn>(view, 0x2c)(view, id, matrix)) {
                float placed[3];
                placed[0] = 0.0f;
                placed[1] = 0.0f;
                CodeAt<MultiplyFn>(0x005b0080u)(
                    placed, matrix,
                    At<unsigned char*>(object, 0x2c) + 0x1c);
                volatile float x = placed[0];
                out[0] = x;
                *reinterpret_cast<unsigned*>(out + 1) =
                    *reinterpret_cast<const unsigned*>(placed + 1);
                return;
            }
        }
    }
    const unsigned* const anchor = reinterpret_cast<const unsigned*>(
        At<unsigned char*>(object, 0x2c) + 0x1c);
    reinterpret_cast<unsigned*>(out)[0] = anchor[0];
    reinterpret_cast<unsigned*>(out)[1] = anchor[1];
}

// A hashed table of named records: vtable at +0x0, bucket count +0x4, a
// counted array of 16-byte bucket lists at +0x8 (count word before it),
// and the owning record list at +0xC (vtable 0x008A2C18, count +0x10,
// head +0x14, tail +0x18). The three bodies below share two steps.

// Allocates `count` bucket lists (count*16+4 bytes, 0x652AD0), storing the
// count first and building each list (0x7C90A0 over 0x5AD390, destroyed by
// 0x5B9540); answers the first list, or null when the allocation failed.
static unsigned char* MakeBuckets(unsigned count) {
    unsigned* const block = static_cast<unsigned*>(
        ::nfs::memory::runtime::Allocate(count * 16u + 4u));
    if (block == nullptr) {
        return nullptr;
    }
    block[0] = count;
    ::nfs::array::ConstructElements(
        block + 1, 0x10, static_cast<int>(count),
        &FEOwningList::InitializeElement,
        &FEOwningList::DestroyElement);
    return reinterpret_cast<unsigned char*>(block + 1);
}

// Releases the bucket array: through the first list's slot 0 with 3 (the
// vector deleting destructor) when its count is nonzero, else by freeing
// the block (0x652B10).
static void ReleaseBuckets(void* self) {
    using DeleteFn = void NFS_THISCALL(void*, int);
    using FreeFn = void(void*);
    unsigned char* const buckets = At<unsigned char*>(self, 0x8);
    if (buckets == nullptr) {
        return;
    }
    if (*reinterpret_cast<unsigned*>(buckets - 4) != 0) {
        Slot<DeleteFn>(buckets, 0x0)(buckets, 3);
    } else {
        ::nfs::memory::runtime::Release(buckets - 4);
    }
}

// Removes and destroys every record (0x5AF2B0, then slot 0 with 1), then
// releases the buckets.
static void ReleaseRecords(void* self) {
    using RemoveFn = void NFS_THISCALL(void*, void*);
    using DeleteFn = void NFS_THISCALL(void*, int);
    for (void* record = At<void*>(self, 0x14); record != nullptr;
         record = At<void*>(self, 0x14)) {
        ::nfs::Named<RemoveFn>(&::nfs::frontend::Remove_5af2b0)(self, record);
        Slot<DeleteFn>(record, 0x0)(record, 1);
    }
    ReleaseBuckets(self);
}

// 0x005BA2D0, 145 bytes. Constructs the table with `count` buckets: vtable
// 0x008A2D50, the record list empty with its vtable 0x008A2C18, the
// bucket count stored and the buckets made (null on a failed allocation).
// The original's EH frame guards only the bucket construction. Thiscall,
// one stack word, `ret 0x4`; answers self.
void* NFS_THISCALL Construct_5ba2d0(void* self, unsigned count) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2D4C, 0x4);
    At<unsigned>(self, 0xc) = NFS_AT(rdata_008A2C14, 0x4);
    At<void*>(self, 0x14) = nullptr;
    At<void*>(self, 0x18) = nullptr;
    At<int>(self, 0x10) = 0;
    At<unsigned>(self, 0x4) = count;
    At<unsigned char*>(self, 0x8) = MakeBuckets(count);
    return self;
}

// 0x005BA3D0, 158 bytes. Destroys the table: vtable 0x008A2D50, every
// record removed and destroyed and the buckets released, +0x8 cleared,
// then the record list (vtable 0x008A2C18) emptied (0x5B3B20). The
// original's EH frame only orders these steps. Thiscall, no stack words,
// bare `ret`.
void NFS_THISCALL Destroy_5ba3d0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2D4C, 0x4);
    ReleaseRecords(self);
    At<void*>(self, 0x8) = nullptr;
    At<unsigned>(self, 0xc) = NFS_AT(rdata_008A2C14, 0x4);
    ::nfs::frontend::FEOwningList::Clear(
        reinterpret_cast<::nfs::frontend::FEOwningList*>(static_cast<unsigned char*>(self) + 0xc));
}

// 0x005BA470, 178 bytes. Empties the table: every record removed and
// destroyed and the buckets released, then fresh buckets made for the
// bucket count +0x4 (none for a zero count) and stored at +0x8. The
// original's EH frame guards only the bucket construction. Thiscall, no
// stack words, bare `ret`.
void NFS_THISCALL Reset_5ba470(void* self) {
    ReleaseRecords(self);
    const unsigned count = At<unsigned>(self, 0x4);
    At<unsigned char*>(self, 0x8) =
        count != 0 ? MakeBuckets(count) : nullptr;
}

// 0x005BA530, 149 bytes. Rebuckets the table: the bucket array is
// released, the new count stored at +0x4 and fresh buckets made for a
// nonzero count (null otherwise or on a failed allocation) at +0x8. The
// records are left alone. The original's EH frame guards only the bucket
// construction. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL SetBucketCount_5ba530(void* self, unsigned count) {
    ReleaseBuckets(self);
    At<unsigned>(self, 0x4) = count;
    At<unsigned char*>(self, 0x8) =
        count != 0 ? MakeBuckets(count) : nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a01d0, nfs::frontend::Construct_5a01d0);
NFS_DIAGNOSTIC_CODE(0x005a01d0, nfs::frontend::Construct_5a01d0);
NFS_BIND_CODE(0x005a12d0, nfs::frontend::Destroy_5a12d0);
NFS_DIAGNOSTIC_CODE(0x005a12d0, nfs::frontend::Destroy_5a12d0);
NFS_BIND_CODE(0x005a12b0, nfs::frontend::DeleteHudListWithTwoListeners);
NFS_DIAGNOSTIC_CODE(0x005a12b0, nfs::frontend::DeleteHudListWithTwoListeners);
NFS_BIND_CODE(0x005a1290, nfs::frontend::DeleteHudListWithTwoListenersFromListener<0x30u>);
NFS_DIAGNOSTIC_CODE(0x005a1290, nfs::frontend::DeleteHudListWithTwoListenersFromListener<0x30u>);
NFS_BIND_CODE(0x005a12a0, nfs::frontend::DeleteHudListWithTwoListenersFromListener<0x38u>);
NFS_DIAGNOSTIC_CODE(0x005a12a0, nfs::frontend::DeleteHudListWithTwoListenersFromListener<0x38u>);
NFS_BIND_CODE(0x005a6ec0, nfs::frontend::Construct_5a6ec0);
NFS_DIAGNOSTIC_CODE(0x005a6ec0, nfs::frontend::Construct_5a6ec0);
NFS_BIND_CODE(0x005a8700, nfs::frontend::OnKey_5a8700);
NFS_DIAGNOSTIC_CODE(0x005a8700, nfs::frontend::OnKey_5a8700);
NFS_BIND_CODE(0x005af2b0, nfs::frontend::Remove_5af2b0);
NFS_DIAGNOSTIC_CODE(0x005af2b0, nfs::frontend::Remove_5af2b0);
NFS_BIND_CODE(0x005b3df0, nfs::frontend::PlaceAnchor_5b3df0);
NFS_DIAGNOSTIC_CODE(0x005b3df0, nfs::frontend::PlaceAnchor_5b3df0);
NFS_BIND_CODE(0x005ba2d0, nfs::frontend::Construct_5ba2d0);
NFS_DIAGNOSTIC_CODE(0x005ba2d0, nfs::frontend::Construct_5ba2d0);
NFS_BIND_CODE(0x005ba3d0, nfs::frontend::Destroy_5ba3d0);
NFS_DIAGNOSTIC_CODE(0x005ba3d0, nfs::frontend::Destroy_5ba3d0);
NFS_BIND_CODE(0x005be1a0,
            nfs::memory::DeleteOwnedStorage<0x005be1a0,
                &nfs::frontend::Destroy_5ba3d0>);
NFS_DIAGNOSTIC_CODE(0x005be1a0,
            nfs::memory::DeleteOwnedStorage<0x005be1a0,
                &nfs::frontend::Destroy_5ba3d0>);
NFS_BIND_CODE(0x005ba470, nfs::frontend::Reset_5ba470);
NFS_DIAGNOSTIC_CODE(0x005ba470, nfs::frontend::Reset_5ba470);
NFS_BIND_CODE(0x005ba530, nfs::frontend::SetBucketCount_5ba530);
NFS_DIAGNOSTIC_CODE(0x005ba530, nfs::frontend::SetBucketCount_5ba530);
