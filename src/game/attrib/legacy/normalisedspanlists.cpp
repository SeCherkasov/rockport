#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/memory/pools/fast_memory.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/attrib/database/current_database.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/legacy/normalised_span_bounds.h"
#include "game/containers/linked_list.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
int IsRisingSpan_66c9a0(void* collection);
using IsRisingSpan_66c9a0Fn = int (void* collection);
void NFS_THISCALL DatabaseFlush(void* self);
using DatabaseFlushFn = void NFS_THISCALL (void* self);
void* DefaultValuePtr(unsigned);
using DefaultValuePtrFn = void* (unsigned);
}  // namespace nfs::attrib
namespace nfs::sweep47 {
int Gather_67f950(void* source);
using Gather_67f950Fn = int (void* source);
}  // namespace nfs::sweep47



// 0x00683EB0, 1881 bytes, cdecl, bare `ret`, no arguments -- the body reads no
// slot of the incoming frame at all. Its one caller is 0x00665FC0, and nothing
// there reads eax after the call, so the answer is void.
//
// The body rebuilds the global list at 0x0092C4E4 out of the collections of
// one attribute class, normalises three words of every node against the widest
// box the nodes span, and then carries the result of a second, narrower pass
// over the top of the first. The class key is 0x4A97EC8F; no name for it is
// known, so nothing here pretends to one.
//
// The MSVC exception frame -- `push -1`, `push 0x87611C`, `push fs:0`,
// `mov fs:0,esp` -- is not reproduced; the module is built -fno-exceptions,
// and the `mov [esp+0x78],N` stores that follow it are its trylevel, inert on
// the path that returns. What that frame guards is the two lists and the
// handle, all of which this body releases itself on every path it can take.
//
// The frame is `sub esp,0x60` plus four saved registers, so with L for the
// steady value of esp through the body (L = entry - 0x7C):
//
//   L+0x10  the collection key of the outer walk, later a scratch slot for
//           the `fstp` of every normalised value
//   L+0x14  the class object
//   L+0x18  the first list: {allocator, head, size} at +0x00, +0x04, +0x08
//   L+0x24  the second list, laid out the same way
//   L+0x30  the CollectionHandle, 0x14 bytes -- its `base` is L+0x38 and its
//           flags word L+0x40, which is what pins the base of the frame
//   L+0x44  the 0x2C-byte payload every node carries, ending exactly at
//           L+0x70 where the saved fs:0 chain begins
//   L+0x78  the trylevel
//
// A node is 0x34 bytes: next at +0x00, prev at +0x04, and the payload from
// +0x08. 0x00674E30 buys the sentinel of a list (a 0x34-byte
// block whose two pointers name itself), 0x006758B0 copies eleven words --
// it takes next, prev and the payload and copies eleven words -- and
// 0x006820A0 is `_Incsize`. The three of them together are one `push_back`,
// which is what `PushBack` below spells out; the two stores after the call are
// the ones the original makes at 0x0068400C and 0x00684011.
//
// Payload words, by their offset inside the node:
//   +0x08, +0x0C, +0x10  the three components of the box (`WidestBox_6794E0`
//                        reads exactly these three)
//   +0x14, +0x18, +0x1C  the normalised values this body writes
//   +0x20, +0x24, +0x28  the carried copy of the three above
//   +0x2C                the collection key the node came from
// The payload's own +0x28 -- node +0x30 -- is a byte: the original clears one
// byte there (`mov BYTE PTR [esp+0x74],cl`) and raises it to 1 at 0x00683FF4
// and 0x0068413A, just before the node is copied out. The three bytes above it
// are never written and go into the node as whatever the frame held; the word
// is cleared here instead, which is the same for the byte anything reads and
// keeps the rest from being indeterminate.
//
// The three normalised values do not line up with the three components: the
// third component feeds +0x18, the first feeds +0x1C as its complement, and
// the second feeds +0x14. That is the order the original writes them in and it
// is not a transcription slip -- 0x0068427C, 0x006842DB and 0x00684344 name
// the three minima, and 0x006842BC, 0x00684323 and 0x00684384 the three
// destinations.
//
// Every one of the six clamps is written the same way and each comparison is
// read from its own pair of mask and condition:
//   `fcom 0x008A92D4` + `test ah,0x41` + `jne`  -- everything but "greater"
//     leaves, so the division happens only on `range > 1e-6f`, and a NaN range
//     leaves, which is what `>` gives in C++ as well;
//   `fcomp 0x0089096C` + `test ah,0x5` + `jp`   -- "greater", "equal" and
//     "unordered" go together, so the test is `!(t < 1.0f)`, not `t > 1.0f`;
//   `fcomp` of 0.0 against t + `test ah,0x41` + `jne` -- everything but
//     "greater" keeps t, so the floor is `(0.0f > t) ? 0.0f : t` and a NaN t
//     would survive it, exactly as here.
// The quotient is `fstp`-parked at 0x00684284 and read back at 0x0068428A, so
// it is held in a volatile slot: a float-typed name would leave GCC free to
// keep the wide value on the register stack.
//
// The globals: 0x0092C578..0x0092C580 is the box under a scale of -1.0f and
// 0x0092619C..0x009261A4 the box under +1.0f, both filled by 0x006794E0 over
// the first list; 0x0092C4E4 is the global list, 0x0092C4E8 its sentinel and
// 0x0092C4EC its size; 0x0090DCBC is the attribute database; 0x0091DDBC is the
// word every candidate's value block is compared against; 0x00926184 is a byte
// this body raises once it has finished. The original makes the second
// 0x006794E0 call without reloading ecx, trusting that the first left the list
// in it; both calls are written here with the list named, which is the same
// object and does not depend on that.
//
// Nodes go back to gFastMem with the size the original hands it -- `push 0`,
// `push 0x34`, `push block`, `mov ecx,0x925B30` -- and that is the pool they
// came from through `NodeList::CreateSentinel` and `NodeList::CreateWordNode`.
//
// Native entries used by the two collection walks include 0x00455BC0, 0x00456B00,
// 0x00674E30, 0x00455FD0, 0x00452380, 0x006269B0, 0x0066C9A0, 0x006758B0,
// 0x006820A0, 0x0045C030, 0x00456B20, 0x0045A430, 0x0067F950, 0x006794E0 and
// 0x005D0370. 0x00678CE0 is not ours yet and stays OriginalAt; it is thiscall
// with `ret 0xC`, so the two zeros pushed above the handle are its second and
// third arguments, and it answers in al.

namespace nfs::attrib {
namespace {

inline long double Wide(float value) { return value; }

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float FloatAt(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

constexpr unsigned kClassKey = 0x4a97ec8fu;
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);
constexpr auto kEpsilon = NFS_DATA_LOCATION(sharedAttributeAndVehicleEpsilon);
constexpr auto kGlobalList = NFS_DATA_LOCATION(vehicleOverlapRegistry);
constexpr auto kGlobalHead = NFS_DATA_LOCATION(vehicleOverlapRegistry, offsetof(::nfs::containers::NodeList, head));
constexpr auto kGlobalSize = NFS_DATA_LOCATION(vehicleOverlapRegistry, offsetof(::nfs::containers::NodeList, size));
constexpr auto kFastMem = NFS_DATA_LOCATION(fastMemoryPool);

float* NegativeScaleBox() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return negativeScaleSpanBounds.bounds.components;
#else
    return reinterpret_cast<float*>(NFS_AT(bss_0092C578));
#endif
}

float* PositiveScaleBox() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return positiveScaleSpanBounds.components;
#else
    return reinterpret_cast<float*>(NFS_AT(bss_0092619C));
#endif
}

// The frame's list object. Only the last two words are ever touched: the
// original never writes the first, and neither does anything it calls.
struct SpanNodeList {
    void* allocator;
    void* head;
    unsigned size;
};

using DefaultFn = void*(unsigned size);
using IsRisingFn = int(void* handle);
using GatherFn = int(void* handle);
using FillFn = unsigned char NFS_THISCALL(void* self, void* handle,
                                          unsigned second, void* third);
using IncsizeFn = void NFS_THISCALL(void* self, unsigned count);
using FlushFn = void NFS_THISCALL(void* self);
using WidestBoxFn = void NFS_THISCALL(void* self, float scale, float* out);

// 0x0068400C..0x00684013, and the same three stores at 0x00684151 and
// 0x00684180: the node is spliced in front of the sentinel, which is what
// `list::push_back` comes to once _Buynode and _Incsize are separate calls.
void PushBack(void* list, void* head, const unsigned* payload) {
    void* const back = At<void*>(head, 0x04u);
    void* const node =
        ::nfs::containers::NodeList::CreateWordNode(11u, head, back, payload);
    ::nfs::CodeAt<IncsizeFn>(0x006820a0u)(list, 1u);
    At<void*>(head, 0x04u) = node;
    At<void*>(At<void*>(node, 0x04u), 0x00u) = node;
}

// One component of the clamp, read from the pair of extremes the two
// 0x006794E0 calls left in memory. Both globals are read again for every node,
// which is what the original does.
float Normalised(void* node, unsigned component, const float& high,
                 const float& low) {
    const long double range = Wide(high) - low;
    if (!(range > FloatAt(NFS_LOCATION_ADDRESS(kEpsilon)))) {
        return FloatAt(NFS_LOCATION_ADDRESS(kZero));
    }

    volatile float slot = static_cast<float>(
        (Wide(At<float>(node, component)) - low) / range);
    const float value = slot;

    if (!(value < FloatAt(NFS_LOCATION_ADDRESS(kOne)))) {
        return FloatAt(NFS_LOCATION_ADDRESS(kOne));
    }
    return (FloatAt(NFS_LOCATION_ADDRESS(kZero)) > value) ? FloatAt(NFS_LOCATION_ADDRESS(kZero)) : value;
}

// The three writes every node of both lists gets, in the original's order.
void NormaliseNode(void* node) {
    const float* const high = PositiveScaleBox();
    const float* const low = NegativeScaleBox();
    ::nfs::StoreWord(node, 0x18u,
                     Normalised(node, 0x10u, high[2], low[2]));

    const float across = Normalised(node, 0x08u, high[0], low[0]);
    volatile float complementSlot =
        static_cast<float>(Wide(FloatAt(NFS_LOCATION_ADDRESS(kOne))) - across);
    ::nfs::StoreWord(node, 0x1cu, static_cast<float>(complementSlot));

    ::nfs::StoreWord(node, 0x14u,
                     Normalised(node, 0x0cu, high[1], low[1]));
}

void FreeNode(void* node) {
    ::nfs::memory::FastMemFree(reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem)),
                                           node, 0x34u, nullptr);
}

// The teardown both exits share: every node of a list goes back to the pool,
// the sentinel is closed on itself first, and the sentinel goes last.
void Discard(void* head) {
    void* node = At<void*>(head, 0x00u);
    At<void*>(head, 0x00u) = head;
    At<void*>(head, 0x04u) = head;
    while (node != head) {
        void* const next = At<void*>(node, 0x00u);
        FreeNode(node);
        node = next;
    }
    FreeNode(head);
}

}  // namespace

void RebuildNormalisedSpanLists_683eb0() {
    auto* const database = ::nfs::attrib::CurrentDatabase();
    Class* const classObject = Database::FindClass(database, kClassKey);
    unsigned key = classObject->FirstCollectionKey();

    SpanNodeList gathered;
    gathered.head = ::nfs::containers::NodeList::CreateSentinel(0x34u);
    gathered.size = 0u;

    SpanNodeList narrowed;
    narrowed.head = ::nfs::containers::NodeList::CreateSentinel(0x34u);
    narrowed.size = 0u;

    CollectionHandle handle;
    unsigned payload[11];

    while (key != 0u) {
        handle.Initialize(Database::FindCollection(kClassKey, key), 0, nullptr);

        void* base = reinterpret_cast<void*>(handle.base);
        if (base == nullptr) {
            base = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(0x50u);
            handle.base = reinterpret_cast<unsigned>(base);
        }

        if (At<unsigned>(base, 0x18u) != NFS_OBJ(sharedNullGameKey) &&
            (handle.flags & 1u) == 0 &&
            (::nfs::Named<::nfs::attrib::IsRisingSpan_66c9a0Fn>(&::nfs::attrib::IsRisingSpan_66c9a0)(&handle) & 0xff) != 0) {
            payload[0] = 0u;
            payload[1] = 0u;
            payload[2] = 0u;
            payload[3] = 0u;
            payload[4] = 0u;
            payload[5] = 0u;
            payload[6] = 0u;
            payload[7] = 0u;
            payload[8] = 0u;
            payload[9] = key;
            payload[10] = 0u;

            if (::nfs::CodeAt<FillFn>(0x00678ce0u)(payload, &handle, 0u,
                                                       nullptr) != 0) {
                *reinterpret_cast<unsigned char*>(&payload[10]) = 1u;
                PushBack(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGlobalList)),
                         Global<void*>(NFS_LOCATION_ADDRESS(kGlobalHead)), payload);
                PushBack(&gathered, gathered.head, payload);
            }
            ::nfs::Named<::nfs::attrib::DatabaseFlushFn>(&::nfs::attrib::DatabaseFlush)(::nfs::attrib::CurrentDatabase());
        }

        key = classObject->NextCollectionKey(key);
        handle.Release();
    }

    // The second walk goes over the list the first one built, and keeps the
    // ones 0x0067F950 accepts in a list of their own.
    void* entry = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kGlobalHead)), 0x00u);
    while (entry != Global<void*>(NFS_LOCATION_ADDRESS(kGlobalHead))) {
        const unsigned entryKey = At<unsigned>(entry, 0x2cu);
        handle.Initialize(Database::FindCollection(kClassKey, entryKey), 0, nullptr);

        void* base = reinterpret_cast<void*>(handle.base);
        if (base == nullptr) {
            base = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(0x50u);
            handle.base = reinterpret_cast<unsigned>(base);
        }

        if ((::nfs::Named<::nfs::sweep47::Gather_67f950Fn>(&::nfs::sweep47::Gather_67f950)(&handle) & 0xff) != 0) {
            payload[0] = 0u;
            payload[1] = 0u;
            payload[2] = 0u;
            payload[3] = 0u;
            payload[4] = 0u;
            payload[5] = 0u;
            payload[6] = 0u;
            payload[7] = 0u;
            payload[8] = 0u;
            payload[9] = At<unsigned>(entry, 0x2cu);
            payload[10] = 0u;

            if (::nfs::CodeAt<FillFn>(0x00678ce0u)(payload, &handle, 0u,
                                                       nullptr) != 0) {
                *reinterpret_cast<unsigned char*>(&payload[10]) = 1u;
                PushBack(&narrowed, narrowed.head, payload);
                PushBack(&gathered, gathered.head, payload);
            }
            ::nfs::Named<::nfs::attrib::DatabaseFlushFn>(&::nfs::attrib::DatabaseFlush)(::nfs::attrib::CurrentDatabase());
        }

        handle.Release();
        entry = At<void*>(entry, 0x00u);
    }

    // Nothing gathered: both lists go back and the body is done. The byte at
    // 0x00926184 is not raised on this path.
    if (Global<unsigned>(NFS_LOCATION_ADDRESS(kGlobalSize)) == 0u) {
        Discard(narrowed.head);
        Discard(gathered.head);
        return;
    }

    ::nfs::CodeAt<WidestBoxFn>(0x006794e0u)(
        &gathered, -1.0f, NegativeScaleBox());
    ::nfs::CodeAt<WidestBoxFn>(0x006794e0u)(
        &gathered, 1.0f, PositiveScaleBox());

    for (void* node = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kGlobalHead)), 0x00u);
         node != Global<void*>(NFS_LOCATION_ADDRESS(kGlobalHead));
         node = At<void*>(node, 0x00u)) {
        NormaliseNode(node);
    }

    for (void* node = At<void*>(narrowed.head, 0x00u); node != narrowed.head;
         node = At<void*>(node, 0x00u)) {
        NormaliseNode(node);
    }

    // The three normalised words are carried into +0x20..+0x28, and a node of
    // the narrower list with the same key overrides them.
    for (void* node = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kGlobalHead)), 0x00u);
         node != Global<void*>(NFS_LOCATION_ADDRESS(kGlobalHead));
         node = At<void*>(node, 0x00u)) {
        At<unsigned>(node, 0x20u) = At<unsigned>(node, 0x14u);
        At<unsigned>(node, 0x24u) = At<unsigned>(node, 0x18u);
        At<unsigned>(node, 0x28u) = At<unsigned>(node, 0x1cu);

        void* other = At<void*>(narrowed.head, 0x00u);
        if (other == narrowed.head) {
            continue;
        }
        const unsigned wanted = At<unsigned>(node, 0x2cu);
        for (;;) {
            if (wanted == At<unsigned>(other, 0x2cu)) {
                At<unsigned>(node, 0x20u) = At<unsigned>(other, 0x14u);
                At<unsigned>(node, 0x24u) = At<unsigned>(other, 0x18u);
                At<unsigned>(node, 0x28u) = At<unsigned>(other, 0x1cu);
                break;
            }
            other = At<void*>(other, 0x00u);
            if (other == narrowed.head) {
                break;
            }
        }
    }

    Global<unsigned char>(NFS_AT(bss_00926184)) = 1u;
    Discard(narrowed.head);
    Discard(gathered.head);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00683eb0, nfs::attrib::RebuildNormalisedSpanLists_683eb0);
NFS_DIAGNOSTIC_CODE(0x00683eb0, nfs::attrib::RebuildNormalisedSpanLists_683eb0);
