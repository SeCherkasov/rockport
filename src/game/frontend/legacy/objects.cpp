#include "game/array/element_lifetime.h"
#include "game/frontend/scripts/fereflist.h"
#include "game/frontend/scripts/fekeytrack.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "game/frontend/scripts/script_events.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a2ce0.h"
#include "game/frontend/text/fewidestring.h"
#include "game/frontend/legacy/class_008a2d50.h"
#include "game/frontend/packages/fepackagereader.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL AppendTracedNode_5b1be0(void* self, void* node);
}  // namespace nfs::frontend

// One run of small self-contained functions from 0x005B8830 to 0x005BA9E0.
//
// They belong to one subsystem: an object that keeps a table of records, a
// wide-string holder that grows its own buffer, and the constructors and
// destructors around both. What holds them together in one file is only that
// they are neighbours in the image and that each of them fits in one reading.
//
// Four addresses of the run are not taken. 0x005B9070, 0x005B9810, 0x005BA240
// and 0x005BA2D0 each open a structured exception frame in the prologue, and
// the module is built without unwinding; the reason is spelled out at the end
// of the namespace.
//
// The C runtime's malloc and free are reached one hop early, at 0x007C66D0 and
// 0x007C7250: the five-byte relays at 0x00652AC0, 0x00652AD0, 0x00652B00 and
// 0x00652B10 have been ours since msvc/relay.cpp, and going through one of
// them would put our own jump in front of our own code.


namespace nfs::frontend {
void* NFS_THISCALL FindByNameHash_5b0870(void* self, int hash);
void* NFS_THISCALL FindEntry_5b1f80(void* self, unsigned key);
}  // namespace nfs::frontend

namespace nfs::stl {
void NFS_THISCALL UnlinkAndPoison(void* self, unsigned* node);
}  // namespace nfs::stl

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


// 0x00652AD0 -> 0x007C66D0, the runtime's malloc.
void* CrtAlloc(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// 0x00652B10 -> 0x007C7250, the runtime's free.
void CrtFree(void* block) { ::nfs::memory::runtime::Release(block); }




}  // namespace

// 0x005B8830. The table at +0x70 holds [+0x6C] records of sixteen bytes; each
// record has a count at +0x08 and an array of pointers at +0x0C. Every pointer
// is handed to 0x005B85A0 and replaced by what comes back.
//
// The record base and the inner count are read again after each call, not
// carried across it: the callee builds objects, and the original does not
// assume the table stayed where it was.
void NFS_THISCALL RemapGroups_5b8830(void* self) {
    for (unsigned group = 0; group < At<unsigned>(self, 0x6c); ++group) {
        unsigned char* record = At<unsigned char*>(self, 0x70) + group * 0x10u;
        unsigned count = At<unsigned>(record, 0x8);
        unsigned index = 0;
        while (index < count) {
            void* const element = At<void**>(record, 0xc)[index];
            void* const mapped =
                FEPackage::FindObjectByGuid(
                    static_cast<FEPackage*>(self), reinterpret_cast<unsigned>(element));
            record = At<unsigned char*>(self, 0x70) + group * 0x10u;
            At<void**>(record, 0xc)[index] = mapped;
            count = At<unsigned>(record, 0x8);
            ++index;
        }
    }
}

// 0x005B8890. The same pass over the single array at +0x90 with its count at
// +0x94, without the outer table.
void NFS_THISCALL RemapList_5b8890(void* self) {
    unsigned index = 0;
    while (index < At<unsigned>(self, 0x94)) {
        void* const element = At<void**>(self, 0x90)[index];
        void* const mapped = FEPackage::FindObjectByGuid(
                    static_cast<FEPackage*>(self), reinterpret_cast<unsigned>(element));
        At<void**>(self, 0x90)[index] = mapped;
        ++index;
    }
}

// 0x005B88D0, slot 16 of vtable_008A2CA4. Hand the item to 0x005B1BE0 on the
// object at +0x04 when bit 0x20000 of the item's own flag word is set, and
// answer true either way.
bool NFS_THISCALL Visit_5b88d0(void* self, void* item) {
    auto* const obj = static_cast<Class_008A2CE0*>(self);
    if ((At<unsigned>(item, 0x1c) & 0x20000u) != 0) {
        ::nfs::Named<void NFS_THISCALL(void*, void*)>(&::nfs::frontend::AppendTracedNode_5b1be0)(
            obj->field_4, item);
    }
    return true;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using UnlinkAndPoisonFn = decltype(::nfs::stl::UnlinkAndPoison);

// 0x005B8CE0. Walk the list at +0x08 through the next link at +0x04 looking
// for one node by identity. Found, it is unlinked and the answer is true;
// walked off the end, false. A node that is not on this list is left alone --
// the unlink is only reached from the match.
bool NFS_THISCALL RemoveIfPresent_5b8ce0(void* self, unsigned* node) {
    unsigned* current = At<unsigned*>(self, 0x8);
    while (current != nullptr) {
        if (current == node) {
            ::nfs::Named<UnlinkAndPoisonFn>(&::nfs::stl::UnlinkAndPoison)(self, node);
            return true;
        }
        current = reinterpret_cast<unsigned*>(current[1]);
    }
    return false;
}

// 0x005B8D10. Eleven of the object's words back to zero, in the order the
// original writes them -- each pair high half first, which is the instruction
// stream's order and not a field-by-field clear's.
void* NFS_THISCALL Clear_5b8d10(void* self) {
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x44) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x4c) = 0;
    At<unsigned>(self, 0x48) = 0;
    return self;
}

// 0x005B8F20. Three steps, and each of them can end the whole thing: find the
// entry for the key in the table at +0x00, find its owner by the hash the
// entry carries at +0x04 in the table at +0x3C, then let the owner build the
// value out of what the entry carries at +0x08.
//
// Both out-parameters are cleared before anything else, so the failing paths
// need write nothing of their own. `owner` is the only one written twice, and
// only on the path that reached the second lookup at all.
bool NFS_THISCALL Lookup_5b8f20(void* self, unsigned key, void** value,
                                void** owner) {
    auto* const obj = static_cast<::nfs::frontend::FEPackageReader*>(self);
    *value = nullptr;
    *owner = nullptr;
    void* const entry =
        ::nfs::frontend::FindEntry_5b1f80(obj->field_0, key);
    if (entry == nullptr) {
        return false;
    }
    void* const found = ::nfs::frontend::FindByNameHash_5b0870(
        obj->field_3c, At<int>(entry, 0x4));
    *owner = found;
    if (found == nullptr) {
        return false;
    }
    void* const built =
        FEPackage::FindObjectByGuid(
            static_cast<FEPackage*>(found), reinterpret_cast<unsigned>(At<void*>(entry, 0x8)));
    *value = built;
    return built != nullptr;
}

// 0x005B8FD0. Seven words from +0x04 to +0x1C copied across; +0x00 is left
// alone, which is where the vtable is.
void* NFS_THISCALL CopyFields_5b8fd0(void* self, void* source) {
    At<unsigned>(self, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned>(self, 0x8) = At<unsigned>(source, 0x8);
    At<unsigned>(self, 0xc) = At<unsigned>(source, 0xc);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x14);
    At<unsigned>(self, 0x18) = At<unsigned>(source, 0x18);
    At<unsigned>(self, 0x1c) = At<unsigned>(source, 0x1c);
    return self;
}

// 0x005B9010. How many bytes the object would take written out: a fixed 0x34,
// twelve for each of the [+0x24] items, and for each of the [+0x1C] records at
// +0x20 a fixed 0x38 plus thirty-two for every link on its chain.
//
// A record is 0x38 bytes and the walk starts at its +0x30, so the flag byte
// the original reads at [edi-4] is that record's +0x2C. Set, the head of the
// chain comes from 0x005AD440 instead of straight out of the slot.
unsigned NFS_THISCALL Measure_5b9010(void* self) {
    unsigned total = At<unsigned>(self, 0x24) * 12u + 0x34u;
    const unsigned records = At<unsigned>(self, 0x1c);
    if (records == 0) {
        return total;
    }
    unsigned char* slot = At<unsigned char*>(self, 0x20) + 0x30u;
    for (unsigned left = records; left != 0; --left) {
        void* node = *reinterpret_cast<void**>(slot);
        if (slot[-4] != 0) {
            node = FERefList::ResolveHead(
                static_cast<FERefList*>(node));
        }
        unsigned links = 0;
        while (node != nullptr) {
            node = At<void*>(node, 0x4);
            ++links;
        }
        slot += 0x38u;
        total += (links << 5) + 0x38u;
    }
    return total;
}

// 0x005B9110. Build a 0x24-byte entry, hand it the name, tag it with the kind
// at +0x14 and with the kind's row of the table at 0x008A2BA0 at +0x18, and
// give it to 0x005B7300.
//
// A failed allocation is not a path of its own here. The original leaves esi
// at zero and calls through it regardless, so the two calls are made with a
// null `this` exactly as they are made in the game.
void NFS_THISCALL AddEntry_5b9110(void* self, const char* name, unsigned kind) {
    void* entry = CrtAlloc(0x24u);
    if (entry != nullptr) {
        At<unsigned>(entry, 0xc) = 0;
        At<unsigned>(entry, 0x10) = 0;
        At<unsigned>(entry, 0x18) = 0;
        At<unsigned>(entry, 0x1c) = 0;
        At<unsigned>(entry, 0x20) = 0;
        At<unsigned>(entry, 0x4) = 0xabadcafeu;
        At<unsigned>(entry, 0x8) = 0xabadcafeu;
        At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A2C68, 0x10);
    }
    ::nfs::CodeAt<void NFS_THISCALL(void*, const char*)>(0x005b59c0u)(entry, name);
    At<unsigned>(entry, 0x14) = kind;
    At<unsigned>(entry, 0x18) =
        reinterpret_cast<const unsigned*>(NFS_AT(rdata_008A2BA0))[kind];
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*)>(0x005b7300u)(self, entry);
}

// 0x005B9CD0. Take the count out of the source, let 0x005B5350 make room for
// it here, and copy twelve bytes for each counted element from the source's
// buffer at +0x04 into ours.
//
// The original counts the bytes and then splits them into words and a byte
// remainder; the remainder is always empty, because twelve times anything is a
// multiple of four, so the byte tail is not written out here.
void NFS_THISCALL CopyBlock_5b9cd0(void* self, void* source) {
    FEEventArray::Resize(static_cast<FEEventArray*>(self), At<unsigned>(source, 0x0));
    // rep movs in the original, counted in bytes.
    ::nfs::CopyBlock(At<void*>(self, 0x4), At<void*>(source, 0x4),
                     At<unsigned>(self, 0x0) * 12u);
}

// 0x005BA2A0. Two vtables and five cleared words.
void* NFS_THISCALL Construct_5ba2a0(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A2D50*>(self);
    obj->field_0 = NFS_AT(rdata_008A2D4C, 0x4);
    obj->field_c = NFS_AT(rdata_008A2C14, 0x4);
    obj->field_14 = 0;
    obj->field_18 = 0;
    obj->field_10 = 0;
    obj->field_4 = 0;
    obj->field_8 = 0;
    return self;
}

// 0x005BA980. Five buffers back to the runtime, and then the array at +0x18 if
// it is there. Its element count sits in the word in front of it, the elements
// are eight bytes each and are destroyed by 0x005B3230 through the compiler's
// guarded array walker, and the block that goes back is the one starting at
// that count word -- four bytes below what +0x18 points at.
void NFS_THISCALL Release_5ba980(void* self) {
    CrtFree(At<void*>(self, 0x0));
    CrtFree(At<void*>(self, 0x4));
    CrtFree(At<void*>(self, 0x8));
    CrtFree(At<void*>(self, 0xc));
    CrtFree(At<void*>(self, 0x10));
    unsigned char* const elements = At<unsigned char*>(self, 0x18);
    if (elements == nullptr) {
        return;
    }
    unsigned char* const block = elements - 4;
    ::nfs::array::DestroyElements(
        elements, 8u, *reinterpret_cast<const int*>(block),
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(reinterpret_cast<void*>(&::nfs::frontend::FEWideString::DestroyStorage)));
    CrtFree(block);
}

// 0x005BA9E0. A vtable at +0x04, one flag byte raised, the rest cleared.
void* NFS_THISCALL Construct_5ba9e0(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x4) = NFS_AT(rdata_008A2D18, 0x30);
    At<unsigned char>(self, 0x14) = 1;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned char>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    return self;
}

// Four addresses of this run are left to the game, and for one reason. Each of
// 0x005B9070, 0x005B9810, 0x005BA240 and 0x005BA2D0 opens a structured
// exception frame in its prologue -- `push 0xffffffff`, the handler's address,
// then the old fs:0x0 pushed and replaced -- and unregisters it before
// returning. The module is built with -fno-exceptions and has no way to put
// that frame back, and the frame is not decoration here: each of the four
// allocates in the middle, and the handler is what the game unwinds through
// when the allocation throws. 0x005B9070 links a freshly built node into the
// list at +0x14, 0x005B9810 swaps the array at +0x90 for one of a new length,
// and 0x005BA240 and 0x005BA2D0 are constructors.

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b8830, nfs::frontend::RemapGroups_5b8830);
NFS_DIAGNOSTIC_CODE(0x005b8830, nfs::frontend::RemapGroups_5b8830);
NFS_BIND_CODE(0x005b8890, nfs::frontend::RemapList_5b8890);
NFS_DIAGNOSTIC_CODE(0x005b8890, nfs::frontend::RemapList_5b8890);
NFS_BIND_CODE(0x005b88d0, nfs::frontend::Visit_5b88d0);
NFS_DIAGNOSTIC_CODE(0x005b88d0, nfs::frontend::Visit_5b88d0);
NFS_BIND_CODE(0x005b8ce0, nfs::frontend::RemoveIfPresent_5b8ce0);
NFS_DIAGNOSTIC_CODE(0x005b8ce0, nfs::frontend::RemoveIfPresent_5b8ce0);
NFS_BIND_CODE(0x005b8d10, nfs::frontend::Clear_5b8d10);
NFS_DIAGNOSTIC_CODE(0x005b8d10, nfs::frontend::Clear_5b8d10);
NFS_BIND_CODE(0x005b8f20, nfs::frontend::Lookup_5b8f20);
NFS_DIAGNOSTIC_CODE(0x005b8f20, nfs::frontend::Lookup_5b8f20);
NFS_BIND_CODE(0x005b8fd0, nfs::frontend::CopyFields_5b8fd0);
NFS_DIAGNOSTIC_CODE(0x005b8fd0, nfs::frontend::CopyFields_5b8fd0);
NFS_BIND_CODE(0x005b9010, nfs::frontend::Measure_5b9010);
NFS_DIAGNOSTIC_CODE(0x005b9010, nfs::frontend::Measure_5b9010);
NFS_BIND_CODE(0x005b9110, nfs::frontend::AddEntry_5b9110);
NFS_DIAGNOSTIC_CODE(0x005b9110, nfs::frontend::AddEntry_5b9110);
NFS_BIND_CODE(0x005b9cd0, nfs::frontend::CopyBlock_5b9cd0);
NFS_DIAGNOSTIC_CODE(0x005b9cd0, nfs::frontend::CopyBlock_5b9cd0);
NFS_BIND_CODE(0x005ba2a0, nfs::frontend::Construct_5ba2a0);
NFS_DIAGNOSTIC_CODE(0x005ba2a0, nfs::frontend::Construct_5ba2a0);
NFS_BIND_CODE(0x005ba980, nfs::frontend::Release_5ba980);
NFS_DIAGNOSTIC_CODE(0x005ba980, nfs::frontend::Release_5ba980);
NFS_BIND_CODE(0x005ba9e0, nfs::frontend::Construct_5ba9e0);
NFS_DIAGNOSTIC_CODE(0x005ba9e0, nfs::frontend::Construct_5ba9e0);
