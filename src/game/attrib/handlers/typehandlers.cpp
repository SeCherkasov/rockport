#include "game/attrib/collections/collection_handle.h"
#include "game/memory/runtime_memory.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The seven value-type handlers: what a container does to a value it does not
// know the shape of.
//
// A value type whose data is a plain blob needs nothing — the container copies
// bytes and frees them. A value type that owns a reference does, because the
// reference has to be taken on a copy and dropped on a destruction, and the
// container has no way of knowing that. So the database keeps a handler per
// type, cached in ValueType::handler, and calls four virtuals on it.
//
// The four are not what their positions suggest, and the difference between
// the first two is the whole point of the interface:
//
//   0  adopt    the caller already owns the value; take the pointer as it is
//   1  clone    the value belongs to somebody else; make one that does not
//   2  release  the collection is being torn down
//   3  destroy  this one value is going away
//
// Slot 0 is the identity function in all seven, and that is correct rather
// than lazy: ownership transfers, so there is nothing to do. Slot 1 has to
// allocate. Slots 2 and 3 are byte-for-byte the same in every handler — MSVC
// emitted both and folded neither — but they are two distinct virtuals reached
// from different places, so both are replaced.
//
// The handler objects are stateless: each is four bytes, a vptr and nothing
// else, and not one of the twenty-eight slots reads the this it is given.
//
// Two things about the table are worth having on the record.
//
// The first is that the seven type names are now settled. The keys at
// 0x008F66E4 hash back to Attrib::RefSpec, AICollisionReactionRecord,
// EffectLinkageRecord, TrafficPatternRecord, TireEffectRecord, UpgradeSpecs
// and CollisionStream — all seven are in the type-name table of
// attributes.bin, and every one of the sizes slot 1 allocates matches the size
// the file records for that type. Attrib::RefSpec settles the name of the
// twelve-byte reference type that had been called descriptively until now:
// GCollectionKey, the other candidate, hashes to 0x6CD4B70A and is not in the
// table.
//
// The second is that four of the seven handlers cannot be reached. The lookup
// at 0x00626C50 walks the key array as an implicit binary tree — index becomes
// 2i+1+(keys[i] < key) — and the array as shipped is not in tree order:
// keys[0] is the smallest of the seven, so the left branch out of the root is
// never taken and every miss walks 0 -> 2 -> 6 -> 14 and falls off the end.
// Only Attrib::RefSpec, EffectLinkageRecord and CollisionStream answer.
// TrafficPatternRecord, TireEffectRecord, UpgradeSpecs and
// AICollisionReactionRecord are handled by the generic path in the shipped
// game, and the sixteen slots belonging to them are dead code that is restored
// here for completeness and cannot be exercised.
//
// None of the seven reproduces its SEH frame. The frames guard the
// new-expression in the middle of slot 1 and nothing else; this module is
// built without unwinding, and the allocator hits an int3 rather than
// throwing, so the funclet they name would never run either way.

namespace nfs::attrib {
namespace {

// 0x00652AC0, not restored: a five-byte jump into the CRT's operator new. Six
// of the seven clones go through it. The seventh does not — see Attrib_ValueAlloc.
inline void* OperatorNew(unsigned size) {
    // The call went through the five-byte relay at 0x00652AC0, ours since
    // msvc/relay.cpp; it is made straight to where that relay jumps,
    // because a thiscall relay cannot carry a cdecl argument.
    return ::nfs::memory::runtime::Allocate(size);
}

// The six records that are not a bare reference. Every one of them is a
// reference plus trailing fields the handler copies verbatim and never looks
// into, so the trailing fields stay unnamed: what they mean is a question for
// whoever restores the systems that read them.

struct CollisionStream {
    CollectionRef ref;              // +0x00
    unsigned char unknown_0c;       // +0x0c
};
static_assert(sizeof(CollisionStream) == 0x10, "");

struct EffectLinkageRecord {
    CollectionRef ref;              // +0x00
    CollectionRef link;             // +0x0c  a second reference, not padding
    unsigned unknown_18;            // +0x18
    unsigned unknown_1c;            // +0x1c
};
static_assert(sizeof(EffectLinkageRecord) == 0x20, "");

struct TireEffectRecord {
    CollectionRef ref;              // +0x00
    unsigned unknown_0c;            // +0x0c
    unsigned unknown_10;            // +0x10
};
static_assert(sizeof(TireEffectRecord) == 0x14, "");

struct TrafficPatternRecord {
    CollectionRef ref;              // +0x00
    unsigned unknown_0c;            // +0x0c
    unsigned unknown_10;            // +0x10
    unsigned unknown_14;            // +0x14
};
static_assert(sizeof(TrafficPatternRecord) == 0x18, "");

struct UpgradeSpecs {
    CollectionRef ref;              // +0x00
    unsigned char unknown_0c;       // +0x0c
};
static_assert(sizeof(UpgradeSpecs) == 0x10, "");

// The one record whose reference is not first. Its slot 2 and slot 3 add four
// to the value before releasing, which is the only reason the layout is known.
struct AICollisionReactionRecord {
    unsigned unknown_00;            // +0x00
    CollectionRef ref;              // +0x04
};
static_assert(sizeof(AICollisionReactionRecord) == 0x10, "");

}  // namespace

// --- the allocator the reference handler uses, and only it ------------------
//
// 0x00626A70 and 0x00626AA0. Six of the seven clones take their block from the
// CRT heap; this one takes it from whatever allocator is current, which is not
// the same place and may be a bump pointer into somebody else's buffer. That
// is the trap the whole memory chapter is about, and it is here in one table.
//
// A zero size is accounted for and answered with null rather than passed on,
// the same shape AllocAccounted has.

void* Attrib_ValueAlloc(unsigned size) {
    memory::AttributeAllocation::AdjustAccountedBytes(size, 1);
    if (size == 0) {
        return nullptr;
    }
    return memory::Alloc(size, nullptr);
}

// Nothing reaches this in our build. Its only reference in the original is
// from the unwind funclet at 0x00877796, and we install no frame for it to
// unwind; it is restored because it is the other half of the pair and because
// it is the one place that records where a reference handler's block goes
// back to.
void Attrib_ValueFree(void* block, unsigned size) {
    memory::AttributeAllocation::AdjustAccountedBytes(size, 0);
    if (block == nullptr || size == 0) {
        return;
    }
    memory::Free(block, size, nullptr);
}

// --- slot 0: adopt ----------------------------------------------------------

void* NFS_THISCALL ValueAdopt(void*, void* value) { return value; }

// --- slot 1: clone ----------------------------------------------------------

void* NFS_THISCALL RefSpecClone(void*, const CollectionRef* source) {
    auto* const copy = static_cast<CollectionRef*>(Attrib_ValueAlloc(sizeof(CollectionRef)));
    if (copy == nullptr) {
        return nullptr;
    }
    return copy->CopyFrom(source);
}

void* NFS_THISCALL CollisionStreamClone(void*, const CollisionStream* source) {
    auto* const copy =
        static_cast<CollisionStream*>(OperatorNew(sizeof(CollisionStream)));
    if (copy == nullptr) {
        return nullptr;
    }
    copy->ref.CopyFrom(&source->ref);
    copy->unknown_0c = source->unknown_0c;
    return copy;
}

// 0x00633A00, the one copy-constructor MSVC did not inline into its clone:
// two references and two words is past whatever its budget was.
EffectLinkageRecord* NFS_THISCALL Attrib_EffectLinkageRecord_Copy(
        EffectLinkageRecord* self, const EffectLinkageRecord* source) {
    self->ref.CopyFrom(&source->ref);
    self->link.CopyFrom(&source->link);
    self->unknown_18 = source->unknown_18;
    self->unknown_1c = source->unknown_1c;
    return self;
}

void* NFS_THISCALL EffectLinkageClone(void*, const EffectLinkageRecord* source) {
    auto* const copy =
        static_cast<EffectLinkageRecord*>(OperatorNew(sizeof(EffectLinkageRecord)));
    if (copy == nullptr) {
        return nullptr;
    }
    return Attrib_EffectLinkageRecord_Copy(copy, source);
}

void* NFS_THISCALL TireEffectClone(void*, const TireEffectRecord* source) {
    auto* const copy =
        static_cast<TireEffectRecord*>(OperatorNew(sizeof(TireEffectRecord)));
    if (copy == nullptr) {
        return nullptr;
    }
    copy->ref.CopyFrom(&source->ref);
    copy->unknown_0c = source->unknown_0c;
    copy->unknown_10 = source->unknown_10;
    return copy;
}

void* NFS_THISCALL TrafficPatternClone(void*, const TrafficPatternRecord* source) {
    auto* const copy =
        static_cast<TrafficPatternRecord*>(OperatorNew(sizeof(TrafficPatternRecord)));
    if (copy == nullptr) {
        return nullptr;
    }
    copy->ref.CopyFrom(&source->ref);
    copy->unknown_0c = source->unknown_0c;
    copy->unknown_10 = source->unknown_10;
    copy->unknown_14 = source->unknown_14;
    return copy;
}

void* NFS_THISCALL UpgradeSpecsClone(void*, const UpgradeSpecs* source) {
    auto* const copy = static_cast<UpgradeSpecs*>(OperatorNew(sizeof(UpgradeSpecs)));
    if (copy == nullptr) {
        return nullptr;
    }
    copy->ref.CopyFrom(&source->ref);
    copy->unknown_0c = source->unknown_0c;
    return copy;
}

// The word first and the reference second, and the reference copied through a
// pointer the original forms by adding four to the source rather than by
// taking the field's address. The result is the same.
void* NFS_THISCALL AICollisionReactionClone(
        void*, const AICollisionReactionRecord* source) {
    auto* const copy = static_cast<AICollisionReactionRecord*>(
        OperatorNew(sizeof(AICollisionReactionRecord)));
    if (copy == nullptr) {
        return nullptr;
    }
    copy->unknown_00 = source->unknown_00;
    copy->ref.CopyFrom(&source->ref);
    return copy;
}

// --- slots 2 and 3: release and destroy -------------------------------------
//
// Three bodies between the fourteen functions, and none of them frees the
// block. That is not an omission here: the block belongs to whoever holds the
// entry, and these only drop what the value holds on top of it.

void NFS_THISCALL ReleaseLeadingRef(void*, CollectionRef* value) {
    value->Release();
}

void NFS_THISCALL ReleaseTwoRefs(void*, EffectLinkageRecord* value) {
    value->ref.Release();
    value->link.Release();
}

void NFS_THISCALL ReleaseSecondRef(void*, AICollisionReactionRecord* value) {
    value->ref.Release();
}

}  // namespace nfs::attrib

// --- 0x008A7994  Attrib::RefSpec --------------------------------------------
NFS_BIND_CODE(0x00494f30, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00494f30, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x00495b60, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00495b60, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x005e0880, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x005e0880, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x005e0890, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x005e0890, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x00626a00, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00626a00, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x00626a10, nfs::attrib::RefSpecClone);
NFS_DIAGNOSTIC_CODE(0x00626a10, nfs::attrib::RefSpecClone);
NFS_BIND_CODE(0x00626ad0, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626ad0, nfs::attrib::ReleaseLeadingRef);
NFS_BIND_CODE(0x00626ae0, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626ae0, nfs::attrib::ReleaseLeadingRef);
NFS_BIND_CODE(0x00626a70, nfs::attrib::Attrib_ValueAlloc);
NFS_DIAGNOSTIC_CODE(0x00626a70, nfs::attrib::Attrib_ValueAlloc);
NFS_BIND_CODE(0x00626aa0, nfs::attrib::Attrib_ValueFree);
NFS_DIAGNOSTIC_CODE(0x00626aa0, nfs::attrib::Attrib_ValueFree);

// --- 0x008A79A4  CollisionStream --------------------------------------------
NFS_BIND_CODE(0x00626b00, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00626b00, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x00633940, nfs::attrib::CollisionStreamClone);
NFS_DIAGNOSTIC_CODE(0x00633940, nfs::attrib::CollisionStreamClone);
NFS_BIND_CODE(0x00626b10, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626b10, nfs::attrib::ReleaseLeadingRef);
NFS_BIND_CODE(0x00626b20, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626b20, nfs::attrib::ReleaseLeadingRef);

// --- 0x008A79B4  EffectLinkageRecord ----------------------------------------
NFS_BIND_CODE(0x00626b40, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00626b40, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x006339a0, nfs::attrib::EffectLinkageClone);
NFS_DIAGNOSTIC_CODE(0x006339a0, nfs::attrib::EffectLinkageClone);
NFS_BIND_CODE(0x00633a00, nfs::attrib::Attrib_EffectLinkageRecord_Copy);
NFS_DIAGNOSTIC_CODE(0x00633a00, nfs::attrib::Attrib_EffectLinkageRecord_Copy);
NFS_BIND_CODE(0x00626b50, nfs::attrib::ReleaseTwoRefs);
NFS_DIAGNOSTIC_CODE(0x00626b50, nfs::attrib::ReleaseTwoRefs);
NFS_BIND_CODE(0x00626b70, nfs::attrib::ReleaseTwoRefs);
NFS_DIAGNOSTIC_CODE(0x00626b70, nfs::attrib::ReleaseTwoRefs);

// --- 0x008A79C4  TireEffectRecord (unreachable, see the header) -------------
NFS_BIND_CODE(0x00626ba0, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00626ba0, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x00633a60, nfs::attrib::TireEffectClone);
NFS_DIAGNOSTIC_CODE(0x00633a60, nfs::attrib::TireEffectClone);
NFS_BIND_CODE(0x00626bb0, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626bb0, nfs::attrib::ReleaseLeadingRef);
NFS_BIND_CODE(0x00626bc0, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626bc0, nfs::attrib::ReleaseLeadingRef);

// --- 0x008A79D4  TrafficPatternRecord (unreachable) -------------------------
NFS_BIND_CODE(0x00626be0, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00626be0, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x00633ac0, nfs::attrib::TrafficPatternClone);
NFS_DIAGNOSTIC_CODE(0x00633ac0, nfs::attrib::TrafficPatternClone);
NFS_BIND_CODE(0x00626bf0, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626bf0, nfs::attrib::ReleaseLeadingRef);
NFS_BIND_CODE(0x00626c00, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626c00, nfs::attrib::ReleaseLeadingRef);

// --- 0x008A79E4  UpgradeSpecs (unreachable) ---------------------------------
NFS_BIND_CODE(0x00626c20, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00626c20, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x00633b30, nfs::attrib::UpgradeSpecsClone);
NFS_DIAGNOSTIC_CODE(0x00633b30, nfs::attrib::UpgradeSpecsClone);
NFS_BIND_CODE(0x00626c30, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626c30, nfs::attrib::ReleaseLeadingRef);
NFS_BIND_CODE(0x00626c40, nfs::attrib::ReleaseLeadingRef);
NFS_DIAGNOSTIC_CODE(0x00626c40, nfs::attrib::ReleaseLeadingRef);

// --- 0x008A7B40  AICollisionReactionRecord (unreachable) --------------------
NFS_BIND_CODE(0x00633ba0, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x00633ba0, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x007638c0, nfs::attrib::ValueAdopt);
NFS_DIAGNOSTIC_CODE(0x007638c0, nfs::attrib::ValueAdopt);
NFS_BIND_CODE(0x00633bd0, nfs::attrib::AICollisionReactionClone);
NFS_DIAGNOSTIC_CODE(0x00633bd0, nfs::attrib::AICollisionReactionClone);
NFS_BIND_CODE(0x00633bb0, nfs::attrib::ReleaseSecondRef);
NFS_DIAGNOSTIC_CODE(0x00633bb0, nfs::attrib::ReleaseSecondRef);
NFS_BIND_CODE(0x00633bc0, nfs::attrib::ReleaseSecondRef);
NFS_DIAGNOSTIC_CODE(0x00633bc0, nfs::attrib::ReleaseSecondRef);
