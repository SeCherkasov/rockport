#include "game/anim/scenes/scene_dispatch_tables.h"
#include "game/car/parts/draw_vehicle_interface_tables.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "game/ai/original_data/objects.h"

namespace nfs::shape {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// cmp [esp+8],Key / jne / ds:Global -> [+Deep] -> [+Field] = Value / ret 0x14
template <unsigned Key, auto Global, unsigned Deep, unsigned Field,
          unsigned Value>
void NFS_STDCALL GlobalFieldSet(unsigned, unsigned key, unsigned, unsigned,
                                unsigned) {
    if (key != Key) {
        return;
    }
    void* object = *reinterpret_cast<void**>(Global.Address());
    At<unsigned>(At<void*>(object, Deep), Field) = Value;
}

// mov eax,ecx / test / je / lea ecx,[eax-Back] / ds:Global = ecx : = 0
template <unsigned Back, auto Global>
void* NFS_THISCALL SetGlobalBack(void* self) {
    *reinterpret_cast<void**>(Global.Address()) =
        self == nullptr ? nullptr : static_cast<unsigned char*>(self) - Back;
    return self;
}

// repz cmpsd over Count words, sete al
template <unsigned Count>
unsigned NFS_THISCALL EqualWords(const unsigned* self, const unsigned* other) {
    for (unsigned i = 0; i < Count; ++i) {
        if (self[i] != other[i]) {
            return 0u;
        }
    }
    return 1u;
}

// read ds:Global, store the argument there, hand back the previous value
template <auto Global>
unsigned ExchangeGlobal(unsigned value) {
    unsigned* slot = reinterpret_cast<unsigned*>(Global.Address());
    unsigned previous = *slot;
    *slot = value;
    return previous;
}

// [ecx+Deep] -> fld [eax+Off] / fcomp ds:Global / one when greater
template <unsigned Deep, unsigned Off, auto Global>
unsigned NFS_THISCALL GreaterThanGlobal(void* self) {
    void* object = At<void*>(self, Deep);
    return At<float>(object, Off) > *reinterpret_cast<const float*>(Global.Address()) ? 1u
                                                                           : 0u;
}

// three fields out through the pointer argument, which stays in eax
template <unsigned F1, unsigned F2, unsigned F3>
void* NFS_THISCALL CopyThreeOut(void* self, void* out) {
    At<unsigned>(out, 0) = At<unsigned>(self, F1);
    At<unsigned>(out, 4) = At<unsigned>(self, F2);
    At<unsigned>(out, 8) = At<unsigned>(self, F3);
    return out;
}

// the head and two arguments, ret 0x8
template <unsigned Head, unsigned O1, unsigned O2>
void* NFS_THISCALL InitVtableTwo(void* self, unsigned first, unsigned second) {
    At<unsigned>(self, 0) = []() -> unsigned {
        if constexpr (Head == 0x0089371cu) {
            return NFS_AT(scenePropertyDispatch);
        } else if constexpr (Head == 0x008ab338u) {
            return ::nfs::car::kSoundHeliServicePacket.Address();
        } else {
            static_assert(Head == 0x00000000u);
            return Head;
        }
    }();
    At<unsigned>(self, O1) = first;
    At<unsigned>(self, O2) = second;
    return self;
}

// three words from [ecx+Base] out through the pointer argument
template <unsigned Base>
void* NFS_THISCALL CopyThreeFrom(void* self, void* out) {
    At<unsigned>(out, 0) = At<unsigned>(self, Base);
    At<unsigned>(out, 4) = At<unsigned>(self, Base + 4u);
    At<unsigned>(out, 8) = At<unsigned>(self, Base + 8u);
    return out;
}

// link self into the head of a global list, ret 0x8
template <unsigned O1, unsigned O2, auto Global>
void* NFS_THISCALL LinkIntoGlobal(void* self, const unsigned* first,
                                  unsigned second) {
    At<unsigned>(self, 0) = first[0];
    At<unsigned>(self, O1) = second;
    At<unsigned>(self, O2) = *reinterpret_cast<unsigned*>(Global.Address());
    *reinterpret_cast<void**>(Global.Address()) = self;
    return self;
}

// check the tag and clear two global words, cdecl
template <unsigned Magic, auto First, auto Second>
unsigned CheckMagicClear(const unsigned* tag) {
    if (*tag != Magic) {
        return 0u;
    }
    *reinterpret_cast<unsigned*>(First.Address()) = 0u;
    *reinterpret_cast<unsigned*>(Second.Address()) = 0u;
    return 1u;
}

// other->Off, and self->Off instead when that turns out to be self
template <unsigned Off>
void* NFS_THISCALL DerefOrSelf(void* self, void* other) {
    void* found = At<void*>(other, Off);
    return found == self ? At<void*>(self, Off) : found;
}

// (end - begin) / Stride, and zero while begin is still null. The divisor is
// read back out of the magic constant and the shift the original divides by.
template <unsigned Begin, unsigned End, unsigned Stride>
int NFS_THISCALL SizeOfRange(void* self) {
    int begin = At<int>(self, Begin);
    if (begin == 0) {
        return 0;
    }
    return (At<int>(self, End) - begin) / static_cast<int>(Stride);
}

// (self[0] - other[0]) / Stride
template <unsigned Stride>
int NFS_THISCALL DistanceFrom(void* self, void* other) {
    return (At<int>(self, 0) - At<int>(other, 0)) / static_cast<int>(Stride);
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x0040dff0, nfs::shape::SetGlobalBack<0x8u, NFS_COPY_LOCATION(bss_0092C67C)>);
NFS_DIAGNOSTIC_CODE(0x0040dff0, nfs::shape::SetGlobalBack<0x8u, NFS_COPY_LOCATION(bss_0092C67C)>);
NFS_BIND_CODE(0x0046c340, nfs::shape::CopyThreeOut<0x8u, 0x34u, 0x60u>);
NFS_DIAGNOSTIC_CODE(0x0046c340, nfs::shape::CopyThreeOut<0x8u, 0x34u, 0x60u>);
NFS_BIND_CODE(0x0050f120, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x7u>);
NFS_DIAGNOSTIC_CODE(0x0050f120, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x7u>);
NFS_BIND_CODE(0x006a2a70, nfs::shape::GreaterThanGlobal<0xf0u, 0x70u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a2a70, nfs::shape::GreaterThanGlobal<0xf0u, 0x70u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006cc1f0, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x18u>);
NFS_DIAGNOSTIC_CODE(0x006cc1f0, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x18u>);
NFS_BIND_CODE(0x007e3f20, nfs::shape::ExchangeGlobal<NFS_COPY_LOCATION(bss_009BAF48)>);
NFS_DIAGNOSTIC_CODE(0x007e3f20, nfs::shape::ExchangeGlobal<NFS_COPY_LOCATION(bss_009BAF48)>);

}  // namespace
