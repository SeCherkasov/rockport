#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/legacy/class_00893c3c.h"
#include "core/original_data/shared/objects.h"

// Ten small leaves from 0x00451430 to 0x00451750, none of which calls
// anything at all.
//
// They are neighbours in the image and they sit in the attribute system's
// corner of it: 0x00451430 walks the same twelve-byte record array that
// Attrib_EntryTableFindFreeSlot at 0x00451490 walks, with the same two tests
// for an empty slot, and 0x00451750 is the constructor of the base the
// database objects share. The rest are one-line accessors over a header the
// object keeps at +0x08 -- a count word at +0x2C and +0x2E and a pointer at
// +0x30 -- plus one scaling of a size and two field-by-field assignments.
// Nothing here holds them together beyond that; each fits in one reading.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00451580. Twenty parts in, sixteen out, rounded up to a multiple of four:
// the multiply and the shift are separate instructions in the original and the
// product is allowed to wrap, so the two cannot be folded into a single
// divide by five without changing the top two bits of the answer.
unsigned ScaleAndAlign_451580(unsigned value) {
    unsigned scaled = value * 5u;
    scaled <<= 2;
    scaled >>= 4;
    return (scaled + 3u) & 0xfffffffcu;
}

// 0x00451600. Whether the word at +0x1C is non-zero, as a full 0 or 1 in eax.
// The original spells it sbb/neg against a zeroed register rather than sete,
// which is the same answer.
int NFS_THISCALL TestNonZero_451600(void* self) {
    return At<unsigned>(self, 0x1c) != 0 ? 1 : 0;
}

// 0x00451690. Copy as many bytes as the header's other count word at +0x2C
// says, from the first argument to the second. The original is rep movsd for
// the whole words and rep movsb for the remaining one to three bytes, which
// together is that many bytes forwards; the zero count skips both and is
// written out here because the original tests it before touching either
// pointer.
//
// The source is the first argument and the destination the second, not the
// other way round: esi is loaded from the argument nearer the return address
// and rep movs reads through esi.
void NFS_THISCALL CopyCounted_451690(void* self, const void* source,
                                     void* destination) {
    const unsigned count = At<unsigned short>(At<void*>(self, 0x8), 0x2c);
    if (count == 0) {
        return;
    }
    ::nfs::CopyBlock(destination, source, count);
}

// 0x004516F0. The word at +0x14 of what +0x14 of this object leads to through
// its own +0x08, plus this object's own word at +0x08.
unsigned NFS_THISCALL SumThroughChain_4516f0(void* self) {
    void* const first = At<void*>(self, 0x14);
    void* const second = At<void*>(first, 0x8);
    return At<unsigned>(second, 0x14) + At<unsigned>(self, 0x8);
}

// 0x00451700, and 0x00451720 byte for byte after it. Nine bytes of assignment
// -- two words and a byte -- answering this. Written field by field rather
// than as one block: the byte at +0x08 is a ninth byte, not padding, and the
// original reads each field immediately before storing it, which is what makes
// the call safe to make with the source and the destination the same object.
void* NFS_THISCALL AssignNine_451700(void* self, void* source) {
    At<unsigned>(self, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned>(self, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned char>(self, 0x8) = At<unsigned char>(source, 0x8);
    return self;
}

// 0x00451750. The constructor of the base the attribute database objects
// share: the vtable at 0x00893C3C into the first word, the argument into the
// second, this answered. data/symbols.txt calls it AttribDatabaseBase_Ctor_Dead
// -- nothing in the image reaches it -- and the name is kept to the form here
// because the disassembly alone does not say whose base it is.
void* NFS_THISCALL Construct_451750(void* self, void* owner) {
    auto* const obj = static_cast<Class_00893C3C*>(self);
    obj->field_0 = NFS_AT(rdata_00893C2C, 0x10);
    obj->field_4 = owner;
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00451580, nfs::attrib::ScaleAndAlign_451580);
NFS_DIAGNOSTIC_CODE(0x00451580, nfs::attrib::ScaleAndAlign_451580);
NFS_BIND_CODE(0x00451600, nfs::attrib::TestNonZero_451600);
NFS_DIAGNOSTIC_CODE(0x00451600, nfs::attrib::TestNonZero_451600);
NFS_BIND_CODE(0x00451690, nfs::attrib::CopyCounted_451690);
NFS_DIAGNOSTIC_CODE(0x00451690, nfs::attrib::CopyCounted_451690);
NFS_BIND_CODE(0x004516f0, nfs::attrib::SumThroughChain_4516f0);
NFS_DIAGNOSTIC_CODE(0x004516f0, nfs::attrib::SumThroughChain_4516f0);
NFS_BIND_CODE(0x00451700, nfs::attrib::AssignNine_451700);
NFS_DIAGNOSTIC_CODE(0x00451700, nfs::attrib::AssignNine_451700);
NFS_BIND_CODE(0x00451720, nfs::attrib::AssignNine_451700);
NFS_DIAGNOSTIC_CODE(0x00451720, nfs::attrib::AssignNine_451700);
NFS_BIND_CODE(0x00451750, nfs::attrib::Construct_451750);
NFS_DIAGNOSTIC_CODE(0x00451750, nfs::attrib::Construct_451750);
