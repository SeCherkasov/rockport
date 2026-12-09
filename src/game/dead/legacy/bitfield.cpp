#include "core/original_data/shared/view_state_publication_gate.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/camera/original_data/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::shape2 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// slot = [ecx+Base] + [ecx+Index] * 8, and the index moves on when asked
template <unsigned Index, unsigned Base>
void* NFS_THISCALL TakeSlot(void* self, unsigned advance) {
    unsigned& used = At<unsigned>(self, Index);
    void* slot = static_cast<unsigned char*>(At<void*>(self, Base)) + used * 8u;
    if ((advance & 0xffu) != 0) {
        ++used;
    }
    return slot;
}

// scan [first,last) for the word behind `value` and report where it stopped
unsigned** FindWord(unsigned** out, unsigned* first, unsigned* last,
                    const unsigned* value) {
    if (first != last) {
        unsigned want = *value;
        while (*first != want) {
            ++first;
            if (first == last) {
                break;
            }
        }
    }
    *out = first;
    return out;
}

// test ah,5 / jp: the one case that falls through is C0 alone, that is, less
template <unsigned Deep, unsigned Off, auto Global>
unsigned NFS_THISCALL LessThanGlobal(void* self) {
    void* object = At<void*>(self, Deep);
    return At<float>(object, Off) < *reinterpret_cast<const float*>(Global.Address()) ? 1u
                                                                           : 0u;
}

// walk a list from [ecx+Head] until [node+Key] matches, or the list ends
template <unsigned Head, unsigned Key, unsigned Next>
void* NFS_THISCALL FindInList(void* self, void* key) {
    void* node = At<void*>(self, Head);
    while (node != nullptr) {
        if (At<void*>(node, Key) == key) {
            break;
        }
        node = At<void*>(node, Next);
    }
    return node;
}

// three words from [ecx+Base] out through the pointer argument
template <unsigned Base>
void* NFS_THISCALL CopyThreeSaved(void* self, void* out) {
    At<unsigned>(out, 0) = At<unsigned>(self, Base);
    At<unsigned>(out, 4) = At<unsigned>(self, Base + 4u);
    At<unsigned>(out, 8) = At<unsigned>(self, Base + 8u);
    return out;
}

// count copies of the word behind `value`, and the end of what was written
unsigned* FillWords(unsigned* out, unsigned count, const unsigned* value) {
    while (count != 0) {
        *out = *value;
        ++out;
        --count;
    }
    return out;
}

// an empty ring at [ecx+Ring], a flag, the head and one more constant
template <unsigned Ring, unsigned Flag, auto Head, unsigned Off,
          unsigned Value>
void* NFS_THISCALL InitRing(void* self) {
    unsigned char* ring = static_cast<unsigned char*>(self) + Ring;
    At<void*>(ring, 0) = ring;
    At<void*>(ring, 4) = ring;
    At<unsigned char>(self, Flag) = 1u;
    At<unsigned>(self, 0) = Head.Address();
    At<unsigned>(self, Off) = Value;
    return self;
}

// unsigned bounds check against [this+Low, this+High)
template <unsigned Low, unsigned High>
unsigned NFS_THISCALL InRange(void* self, unsigned char* address) {
    unsigned char* base = static_cast<unsigned char*>(self);
    return address >= base + Low && address < base + High ? 1u : 0u;
}

// either the byte flag or the global is enough
template <unsigned Flag, auto Global>
unsigned NFS_THISCALL FlagOrGlobal(void* self) {
    if (At<unsigned char>(self, Flag) != 0) {
        return 1u;
    }
    return *reinterpret_cast<unsigned*>(Global.Address()) != 0 ? 1u : 0u;
}

// post-increment: the old value goes out, [ecx] moves on by Step
template <unsigned Step>
void* NFS_THISCALL PostAdvance(void* self, void* out, int) {
    unsigned previous = At<unsigned>(self, 0);
    At<unsigned>(self, 0) = previous + Step;
    At<unsigned>(out, 0) = previous;
    return out;
}

// one bit on or off in a byte behind two pointers; both arms leave it in eax
template <unsigned Deep, unsigned Off, unsigned Bit>
void* NFS_THISCALL DeepSetOrClearBit(void* self, unsigned on) {
    void* object = *reinterpret_cast<void**>(At<void*>(self, Deep));
    unsigned char& slot = At<unsigned char>(object, Off);
    slot = static_cast<unsigned char>((on & 0xffu) != 0 ? slot | Bit
                                                        : slot & ~Bit);
    return object;
}

// the half-word count, or one past the last entry of the table it indexes
template <unsigned Table, unsigned Index, unsigned Back>
unsigned NFS_THISCALL TableWordPlusOne(void* self) {
    void* table = At<void*>(self, Table);
    unsigned count = At<unsigned short>(self, Index);
    if (table == nullptr) {
        return count;
    }
    return At<unsigned short>(table, count * 2u - Back) + 1u;
}

// fld of a constant; the argument is taken off the stack and never read
template <auto Global>
float NFS_STDCALL ConstFloat(unsigned) {
    return *reinterpret_cast<const float*>(Global.Address());
}

// setne on a whole word: only al carries the answer
template <unsigned Off>
bool NFS_THISCALL FieldIsSet(void* self) {
    return At<unsigned>(self, Off) != 0;
}

// the store happens only while the global is still clear
template <auto Global, unsigned Field>
void NFS_THISCALL StoreUnlessGlobal(void* self, unsigned value) {
    if (*reinterpret_cast<unsigned*>(Global.Address()) != 0) {
        return;
    }
    At<unsigned>(self, Field) = value;
}

// the head and six words to zero
template <unsigned Head, unsigned O1, unsigned O2, unsigned O3, unsigned O4,
          unsigned O5, unsigned O6>
void* NFS_THISCALL InitHeadSix(void* self) {
    At<unsigned>(self, 0) = Head;
    At<unsigned>(self, O1) = 0u;
    At<unsigned>(self, O2) = 0u;
    At<unsigned>(self, O3) = 0u;
    At<unsigned>(self, O4) = 0u;
    At<unsigned>(self, O5) = 0u;
    At<unsigned>(self, O6) = 0u;
    return self;
}

// like DerefOrSelf, and then back by Back unless the answer came out null
template <unsigned Off, unsigned Back>
void* NFS_THISCALL DerefOrSelfBack(void* self, void* other) {
    unsigned char* found =
        static_cast<unsigned char*>(At<void*>(other, Off));
    if (found == self) {
        found = static_cast<unsigned char*>(At<void*>(self, Off));
    }
    return found == nullptr ? nullptr : found + Back;
}

// [ecx+Base] + (([ecx+Stride] * y + x) * 3 << Shift)
template <unsigned Stride, unsigned Base, unsigned Shift>
void* NFS_THISCALL GridSlot(void* self, unsigned x, unsigned y) {
    unsigned index = At<unsigned>(self, Stride) * y + x;
    return static_cast<unsigned char*>(At<void*>(self, Base))
           + ((index * 3u) << Shift);
}

// scan [first,last) in steps of Step for the word behind `value`
template <unsigned Step>
void* FindPair(void* first, void* last, const unsigned* value) {
    unsigned char* at = static_cast<unsigned char*>(first);
    if (at != last) {
        unsigned want = *value;
        while (At<unsigned>(at, 0) != want) {
            at += Step;
            if (at == last) {
                break;
            }
        }
    }
    return at;
}

// (self[0] - other[0]) / Stride, the shift-by-one spelling
template <unsigned Stride>
int NFS_THISCALL DistanceFrom(void* self, void* other) {
    return (At<int>(self, 0) - At<int>(other, 0)) / static_cast<int>(Stride);
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x00408420, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x00408420, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x00466ce0, nfs::shape2::StoreUnlessGlobal<NFS_COPY_LOCATION(viewStatePublicationGate), 0xb0u>);
NFS_DIAGNOSTIC_CODE(0x00466ce0, nfs::shape2::StoreUnlessGlobal<NFS_COPY_LOCATION(viewStatePublicationGate), 0xb0u>);
NFS_BIND_CODE(0x0046e5d0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x0046e5d0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x00494e40, nfs::shape2::TableWordPlusOne<0x8u, 0x4u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x00494e40, nfs::shape2::TableWordPlusOne<0x8u, 0x4u, 0x4u>);
NFS_BIND_CODE(0x00628df0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x00628df0, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x00676660, nfs::shape2::FindPair<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00676660, nfs::shape2::FindPair<0x8u>);
NFS_BIND_CODE(0x0069a950, nfs::shape2::DeepSetOrClearBit<0x60u, 0x1fu, 0x1u>);
NFS_DIAGNOSTIC_CODE(0x0069a950, nfs::shape2::DeepSetOrClearBit<0x60u, 0x1fu, 0x1u>);
NFS_BIND_CODE(0x006a2a50, nfs::shape2::LessThanGlobal<0xf0u, 0x70u, NFS_COPY_LOCATION(sharedUnitAndBaseInterface)>);
NFS_DIAGNOSTIC_CODE(0x006a2a50, nfs::shape2::LessThanGlobal<0xf0u, 0x70u, NFS_COPY_LOCATION(sharedUnitAndBaseInterface)>);
NFS_BIND_CODE(0x0073e900, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x0073e900, nfs::shape2::ConstFloat<NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x007a7cd0, nfs::shape2::DerefOrSelfBack<0x4u, 0xfffffffcu>);
NFS_DIAGNOSTIC_CODE(0x007a7cd0, nfs::shape2::DerefOrSelfBack<0x4u, 0xfffffffcu>);

}  // namespace
