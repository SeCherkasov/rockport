#include "game/net/sessions/online_manager_storage.h"
#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"




// A fifty-second slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x00733F40, called from 0x00734C40 and from WriteStateTree_754A80
// (statetree.cpp), which already declares it at the same shape.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}



// 0x0078A700, `ret 4` -- thiscall, one stack argument.  The same clamp on
// floats, then `(value - low) / table+0x13C + 0.5` through the truncation at
// 0x007C4B80.  The argument is declared as a word rather than a float on
// purpose: the original never puts these values through the FPU before pushing
// them, and neither does this, so the bits reach `fld DWORD PTR [esp+4]`
// exactly as they lay in the record.
using QuantiseFloatFn = int NFS_THISCALL(const void* table, unsigned bits);


// 0x005CB5D0 -- cdecl, two stack arguments, bare `ret`, answers a float in
// st0.  An arc tangent of two components, each first flushed to zero when its
// magnitude is under 0x008A2F9C.  Its arguments are words here for the same
// reason as above.
using AngleFn = float(unsigned first, unsigned second);

void WriteBits(void* writer, unsigned value, unsigned bits) {
    ::nfs::net::BitStreamRecord::Write(writer, value, bits);
}

// One quantised field: the width is read out of its global first, exactly as
// the original reads it before the call -- MSVC pushes the width, lets the
// quantiser pop only its own argument, and reuses the width that is left on
// the stack as the writer's second argument.
void PackFloat(void* writer, unsigned table, unsigned widthAddress,
               unsigned bits) {
    const unsigned width = Global<unsigned>(widthAddress);
    const int packed = ::nfs::CodeAt<QuantiseFloatFn>(0x0078a700u)(
        reinterpret_cast<const void*>(table), bits);
    WriteBits(writer, static_cast<unsigned>(packed), width);
}

void PackInt(void* writer, unsigned table, unsigned widthAddress, int value) {
    const unsigned width = Global<unsigned>(widthAddress);
    const int packed = reinterpret_cast<const ::nfs::net::IntQuantizerDescriptor144*>(
        table)->Encode(value);
    WriteBits(writer, static_cast<unsigned>(packed), width);
}

unsigned WordOf(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

float FloatOf(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

// The clamp the original spells out three times over 0x00733FC9..0x007340C4.
// The upper test is `fcom` with `test ah,0x5; jnp`, which keeps the value only
// on an ordered less-than, so a NaN takes the upper bound; the lower test is
// `fcom` with `test ah,0x41; jne`, which replaces only on an ordered
// greater-than, so a NaN keeps what it has.  Both bounds are handed back as
// the words they were read as: the original moves the bound's word rather than
// storing it from the stack.
unsigned ClampWord(unsigned value, unsigned lowerBits, unsigned upperBits) {
    unsigned held = value;
    if (!(FloatOf(value) < FloatOf(upperBits))) {
        held = upperBits;
    }
    if (FloatOf(lowerBits) > FloatOf(held)) {
        return lowerBits;
    }
    return held;
}

}  // namespace

// 0x00733F40, thiscall, `ret 0xc` -- three stack arguments.  Both callers
// overwrite eax straight after the call, so nothing is returned.
//
// Packs one state record into a bit writer.  Which parts go out is decided by
// the mask, which is also stamped into the record's own +0x73 before anything
// is written:
//
//     bit 0    the three clamped floats at +0x20, +0x24, +0x28, and, under the
//              condition below, the float at +0x54
//     bit 1    the floats at +0x40, +0x48 (conditionally), +0x44, and always
//              +0x10, +0x14, +0x18
//     bit 2    either the four raw quaternion components at +0x30..+0x3C or a
//              single heading angle derived from them, and always the three
//              floats at +0x00, +0x04, +0x08
//     bit 3    +0x0C, +0x60, +0x1C, +0x2C, the byte at +0x72 and the single
//              bit at +0x71
//
// Bit 5 of the mask, together with the byte at +0x70, gates three places, and
// the three do not agree with each other -- that is the original's and not a
// misreading:
//
//     bit 0's extra float goes out when +0x70 is zero **or** bit 5 is set
//     bit 1's two extra floats go out when +0x70 is **not** zero or bit 5 is
//     bit 2 takes the cheap single-angle form only when +0x70 is zero **and**
//         bit 5 is clear, and the four-component form otherwise
//
// The angle form turns the quaternion into a matrix and answers the arc
// tangent of the matrix's [0x28] against the negated [0x20] -- a heading with
// pitch and roll thrown away, which is why it is the cheap one.  The matrix is
// sixty-four bytes even though two of them are read.
//
// Before any of that, the whole word at +0x6C goes out in thirty-two bits, the
// third argument goes out quantised as an integer, and the byte at +0x70 goes
// out in one bit.
void NFS_THISCALL PackStateRecord_733f40(void* self, void* writer,
                                         int mask, unsigned level) {
    const unsigned char parts = static_cast<unsigned char>(mask);
    At<unsigned char>(self, 0x73u) = parts;

    ::nfs::net::BitStreamRecord::Write(writer, At<unsigned>(self, 0x6cu), 32);
    PackInt(writer, NFS_AT(onlineManagerStorage, 0x4e8), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[89].field_00[1])),
            static_cast<int>(static_cast<unsigned char>(level)));
    WriteBits(writer, At<unsigned char>(self, 0x70u), 1u);

    if ((parts & 0x01u) != 0) {
        if (At<unsigned char>(self, 0x70u) == 0 || (parts & 0x20u) != 0) {
            PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[297].field_00[1])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[316].field_00[0])),
                      At<unsigned>(self, 0x54u));
        }

        const unsigned upper = Global<unsigned>(NFS_AT(onlineManagerStorage, 0x1448));
        const unsigned lower = Global<unsigned>(NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[316].field_00[1])));

        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[297].field_00[1])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[316].field_00[0])),
                  ClampWord(At<unsigned>(self, 0x20u), lower, upper));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[297].field_00[1])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[316].field_00[0])),
                  ClampWord(At<unsigned>(self, 0x24u), lower, upper));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[297].field_00[1])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[316].field_00[0])),
                  ClampWord(At<unsigned>(self, 0x28u), lower, upper));
    }

    if ((parts & 0x02u) != 0) {
        if (At<unsigned char>(self, 0x70u) != 0 || (parts & 0x20u) != 0) {
            PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[318].field_00[0])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[336].field_0C)),
                      At<unsigned>(self, 0x40u));
            PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[318].field_00[0])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[336].field_0C)),
                      At<unsigned>(self, 0x48u));
        }
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[318].field_00[0])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[336].field_0C)), At<unsigned>(self, 0x44u));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[235].field_00[0])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[253].field_0C)), At<unsigned>(self, 0x10u));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[235].field_00[0])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[253].field_0C)), At<unsigned>(self, 0x14u));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[235].field_00[0])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[253].field_0C)), At<unsigned>(self, 0x18u));
    }

    if ((parts & 0x04u) != 0) {
        if (At<unsigned char>(self, 0x70u) == 0 && (parts & 0x20u) == 0) {
            alignas(16) float matrix[16];
            ::nfs::math::QuaternionToAffine(
                reinterpret_cast<const float*>(
                    static_cast<unsigned char*>(self) + 0x30u),
                matrix);

            const unsigned turned = WordOf(-matrix[8]);
            const float angle = ::nfs::CodeAt<AngleFn>(0x005cb5d0u)(
                WordOf(matrix[10]), turned);
            PackFloat(writer, NFS_AT(onlineManagerStorage, 0x11c8), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[295].field_00[1])), WordOf(angle));
        } else {
            PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)), NFS_AT(onlineManagerStorage, 0x11a8),
                      At<unsigned>(self, 0x30u));
            PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)), NFS_AT(onlineManagerStorage, 0x11a8),
                      At<unsigned>(self, 0x34u));
            PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)), NFS_AT(onlineManagerStorage, 0x11a8),
                      At<unsigned>(self, 0x38u));
            PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)), NFS_AT(onlineManagerStorage, 0x11a8),
                      At<unsigned>(self, 0x3cu));
        }

        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[172].field_0C)), NFS_AT(onlineManagerStorage, 0xc78), At<unsigned>(self, 0x00u));
        PackFloat(writer, NFS_AT(onlineManagerStorage, 0xc98), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[212].field_00[1])), At<unsigned>(self, 0x04u));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[214].field_00[1])), NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[233].field_00[0])), At<unsigned>(self, 0x08u));
    }

    if ((parts & 0x08u) != 0) {
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)), NFS_AT(onlineManagerStorage, 0x11a8), At<unsigned>(self, 0x0cu));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[338].field_0C)), NFS_AT(onlineManagerStorage, 0x16d8), At<unsigned>(self, 0x60u));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[338].field_0C)), NFS_AT(onlineManagerStorage, 0x16d8), At<unsigned>(self, 0x1cu));
        PackFloat(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[338].field_0C)), NFS_AT(onlineManagerStorage, 0x16d8), At<unsigned>(self, 0x2cu));
        PackInt(writer, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[90].field_0C)), NFS_AT(onlineManagerStorage, 0x758),
                static_cast<int>(At<unsigned char>(self, 0x72u)));
        WriteBits(writer, At<unsigned char>(self, 0x71u), 1u);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00733f40, nfs::net::PackStateRecord_733f40);
NFS_DIAGNOSTIC_CODE(0x00733f40, nfs::net::PackStateRecord_733f40);
