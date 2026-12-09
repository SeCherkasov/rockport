#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/anim/original_data/objects.h"
#include "game/attrib/original_data/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/file/original_data/objects.h"
#include "game/message/original_data/objects.h"
#include "game/text/original_data/objects.h"

namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov eax,[esp+4] / mov eax,[eax*4+Base] / ret
template <auto Base>
unsigned TableWord(unsigned index) {
    return reinterpret_cast<const unsigned*>(Base.Address())[index];
}

// mov eax,[ecx+Off] / mov eax,[eax] / add eax,Add / ret
template <unsigned Off, unsigned Add>
unsigned NFS_THISCALL DerefPlus(void* self) {
    return *At<unsigned*>(self, Off) + Add;
}

// mov al,[esp+4] / mov ds:G,al / ret
template <auto G>
void SetGlobalByte(unsigned value) {
    *reinterpret_cast<unsigned char*>(G.Address()) = static_cast<unsigned char>(value);
}

// mov eax,[esp+Slot] / ret 8 -- answers one of the two arguments
template <unsigned Slot>
unsigned NFS_STDCALL PickArg(unsigned first, unsigned second) {
    return Slot == 4u ? first : second;
}

// push ebp / mov eax,[ebp+8] / mov [ecx+Off],eax / ret 4
template <unsigned Off>
void NFS_THISCALL SetField(void* self, unsigned value) {
    At<unsigned>(self, Off) = value;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00578810, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x00578810, nfs::leaf::PickArg<8u>);
NFS_BIND_CODE(0x005e0ef0, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x005e0ef0, nfs::leaf::PickArg<8u>);

// Копии, найденные `make twins` 7 сентября 2026: те же байты по другому
// адресу, каждая проверена на то, что ни один относительный переход не
// уходит за пределы своего тела.
NFS_BIND_CODE(0x007ecfbf, nfs::leaf::SetField<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x007ecfbf, nfs::leaf::SetField<0x1cu>);
NFS_BIND_CODE(0x007f88a1, nfs::leaf::SetField<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x007f88a1, nfs::leaf::SetField<0x1cu>);
NFS_BIND_CODE(0x007f7829, nfs::leaf::SetField<0x4u>);
NFS_DIAGNOSTIC_CODE(0x007f7829, nfs::leaf::SetField<0x4u>);
NFS_BIND_CODE(0x007f8853, nfs::leaf::SetField<0x4u>);
NFS_DIAGNOSTIC_CODE(0x007f8853, nfs::leaf::SetField<0x4u>);
NFS_BIND_CODE(0x007f887a, nfs::leaf::SetField<0x10u>);
NFS_DIAGNOSTIC_CODE(0x007f887a, nfs::leaf::SetField<0x10u>);
NFS_BIND_CODE(0x007f8887, nfs::leaf::SetField<0x14u>);
NFS_DIAGNOSTIC_CODE(0x007f8887, nfs::leaf::SetField<0x14u>);
NFS_BIND_CODE(0x007f8894, nfs::leaf::SetField<0x18u>);
NFS_DIAGNOSTIC_CODE(0x007f8894, nfs::leaf::SetField<0x18u>);
NFS_BIND_CODE(0x007f886d, nfs::leaf::SetField<0xcu>);
NFS_DIAGNOSTIC_CODE(0x007f886d, nfs::leaf::SetField<0xcu>);
