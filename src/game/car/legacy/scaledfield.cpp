#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep02 {

// 0x006A9700 (Offset=0xDC), 0x006AC410
// (Offset=0xD0): thiscall, no stack arguments. Each loads a float field and
// multiplies it by the same global at 0x0089095C, returning the result on the
// FPU stack without narrowing it back to float (there is no `fstp` truncating
// it before `ret`), so the declared return type here is double to match.
//
// The constant is four bytes, not eight: the original spells the multiply
// `fmul DWORD PTR ds:0x89095c`, and what lies there is the float 1/360. Read
// as a double it is 1.44e18 -- and the eight bytes it takes reach past the
// constant into the next one.
template <unsigned Offset>
double NFS_THISCALL ScaledField(void* self) {
    float value = *reinterpret_cast<float*>(static_cast<char*>(self) + Offset);
    return static_cast<double>(value) *
           static_cast<double>(*reinterpret_cast<const float*>(NFS_AT_INT(sharedTurnsPerDegree)));
}

// 0x006AE0F0: thiscall, two stack arguments (both single bytes, passed in
// full dword slots as usual for MSVC).
void NFS_THISCALL SetTwoFlagBytes(void* self, unsigned char a, unsigned char b) {
    unsigned char* p = static_cast<unsigned char*>(self);
    p[0x70] = a;
    p[0x71] = b;
}

// 0x006B6350, 0x006B6460 and 0x006B6470: three members of one class, and what
// they have at +0x18 is a *handle* -- a pointer to a slot in the table at
// 0x009384B0, ninety-six of them, each holding the address of a 0x40-byte
// record. So there are two steps, not one: `mov eax,[ecx+0x18]` gets the slot,
// `mov ecx,[eax]` gets the record, and the field is inside the record.
//
// Written with one step, the two setters below wrote their argument straight
// into the table -- `handle + 0x2C` is table[index + 11] -- and put a float
// where a record pointer belongs. Nothing noticed until something else read
// that slot: the game died in 0x006B62C7, three subsystems and a minute and a
// half away, dereferencing 0x40008889. It was found by arming `watch
// 0x009383b0-0x0093862f` in nfsmw_decomp.cfg, which named this function on the
// first run; see platform/win32/crash.cpp.

// 0x006B6350: thiscall, no stack arguments. The constant at 0x0089096C is a
// float 1.0 -- `fld DWORD PTR`, four bytes -- and the divisor is the record's
// field at +0x3C.
double NFS_THISCALL InverseScaledField(void* self) {
    void* handle = *reinterpret_cast<void**>(static_cast<char*>(self) + 0x18);
    void* record = *reinterpret_cast<void**>(handle);
    float divisor = *reinterpret_cast<float*>(static_cast<char*>(record) + 0x3c);
    return static_cast<double>(*reinterpret_cast<const float*>(NFS_AT_INT(sharedUnitAndBaseInterface))) /
           divisor;
}

// 0x006B6460 / 0x006B6470: thiscall, one stack argument. Store into the
// record's field at +0x2C / +0x3C.
void NFS_THISCALL SetIndirectField2c(void* self, unsigned value) {
    void* handle = *reinterpret_cast<void**>(static_cast<char*>(self) + 0x18);
    void* record = *reinterpret_cast<void**>(handle);
    *reinterpret_cast<unsigned*>(static_cast<char*>(record) + 0x2c) = value;
}

void NFS_THISCALL SetIndirectField3c(void* self, unsigned value) {
    void* handle = *reinterpret_cast<void**>(static_cast<char*>(self) + 0x18);
    void* record = *reinterpret_cast<void**>(handle);
    *reinterpret_cast<unsigned*>(static_cast<char*>(record) + 0x3c) = value;
}

}  // namespace nfs::sweep02

NFS_BIND_CODE(0x006a9700, nfs::sweep02::ScaledField<0xdcu>);
NFS_DIAGNOSTIC_CODE(0x006a9700, nfs::sweep02::ScaledField<0xdcu>);
NFS_BIND_CODE(0x006ac410, nfs::sweep02::ScaledField<0xd0u>);
NFS_DIAGNOSTIC_CODE(0x006ac410, nfs::sweep02::ScaledField<0xd0u>);
NFS_BIND_CODE(0x006ae0f0, nfs::sweep02::SetTwoFlagBytes);
NFS_DIAGNOSTIC_CODE(0x006ae0f0, nfs::sweep02::SetTwoFlagBytes);
NFS_BIND_CODE(0x006b6350, nfs::sweep02::InverseScaledField);
NFS_DIAGNOSTIC_CODE(0x006b6350, nfs::sweep02::InverseScaledField);
NFS_BIND_CODE(0x006b6460, nfs::sweep02::SetIndirectField2c);
NFS_DIAGNOSTIC_CODE(0x006b6460, nfs::sweep02::SetIndirectField2c);
NFS_BIND_CODE(0x006b6470, nfs::sweep02::SetIndirectField3c);
NFS_DIAGNOSTIC_CODE(0x006b6470, nfs::sweep02::SetIndirectField3c);
