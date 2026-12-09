#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/math/scalar/rounding.h"
#include "game/world/vehicles/car_state_record.h"
#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void MakeTurnAboutSecondAxis(float* matrix, float turns);
}  // namespace nfs::math
namespace nfs::world {
void NFS_THISCALL ReadFloat_732f20(void* self, float* out, void* quantiser);
}  // namespace nfs::world

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0078A750 -- thiscall on a quantiser, `ret 0x4`, answer in st(0) as the
// original leaves it (wide unless clamped). Ours (math/fields.cpp).
using DecodeRangeFn = long double NFS_THISCALL(void* quantiser,
                                               unsigned code);
// 0x00732F20 -- thiscall on the bit reader, `ret 0x8`: reads one float
// through the quantiser given second. Ours (world00744800.cpp).
using ReadFloatFn = void NFS_THISCALL(void* reader, float* out,
                                        void* quantiser);
// 0x005CB420 -- cdecl: a 4x4 turn about the second axis. Ours.
using MakeTurnFn = void(float* matrix, float turns);
// 0x005D06A0 -- cdecl: the quaternion of a 4x4 matrix. Ours.
using MakeQuaternionFn = void(const float* matrix, float* result);

void* QuantizerAt(unsigned address) {
    return reinterpret_cast<void*>(address);
}

// One code read with the width the quantiser keeps at +0x12C, into a zeroed
// word, and mapped to a number through it.
long double ReadQuantized(void* reader, unsigned address) {
    void* const quantiser = QuantizerAt(address);
    unsigned code = 0;
    ::nfs::net::BitStreamRecord::Read(reader, &code,
        At<int>(quantiser, 0x12c));
    return ::nfs::CodeAt<DecodeRangeFn>(0x0078a750u)(quantiser, code);
}

// A component read into `destination` and put back to nought when its size is
// under `threshold`. `fcom` against 0.0 then `fst`: the store rounds, the
// size is taken of the wide value -- mask 0x5 with jp, so only "less than
// nought" is negated -- and compared with mask 0x5 with jp again: only a
// strictly smaller size is cleared.
void ReadDampedComponent(float& destination, void* reader,
                      unsigned address, long double threshold) {
    const long double value = ReadQuantized(reader, address);
    destination = value;
    const long double size =
        value < NFS_OBJ(sharedFloatZero) ? -value : value;
    if (size < threshold) {
        destination = 0.0f;
    }
}

}  // namespace

// 0x007343C0 (1505 bytes): native4, thiscall3/RET0C, AL reply.
// Stamp is a raw float word. The group gates use the captured flags byte;
// The first three stages reread unk_70 after preceding readers.
__attribute__((force_align_arg_pointer))
unsigned char NFS_THISCALL CarStateRecord::Decode(CarStateRecord* record,
    unsigned stampBits, void* reader, unsigned flags) {
    record->flags = static_cast<unsigned char>(flags);
    record->stampBits = stampBits;
    unsigned code = 0;
    ::nfs::net::BitStreamRecord::Read(
        reader, &code, At<int>(QuantizerAt(NFS_AT(onlineManagerStorage, 0x4e8)), 0x12c));
    const unsigned answer =
        reinterpret_cast<const ::nfs::net::IntQuantizerDescriptor144*>(
            QuantizerAt(NFS_AT(onlineManagerStorage, 0x4e8)))->Decode(code);
    unsigned bit = 0;
    ::nfs::net::BitStreamRecord::Read(reader, &bit, 1);
    record->unk_70 = bit != 0;
    const unsigned char mode = static_cast<unsigned char>(flags);
    if ((mode & 0x1) != 0) record->DecodeAcceleration(reader, mode);
    if ((mode & 0x2) != 0) record->DecodeSpin(reader, mode);
    if ((mode & 0x4) != 0) record->DecodePose(reader, mode);
    if ((mode & 0x8) != 0) record->DecodeExtras(reader);
    record->unk_68 = 0;
    record->unk_64 = 0xbf800000u;
    return static_cast<unsigned char>(answer);
}

void CarStateRecord::DecodeAcceleration(void* reader, unsigned char mode) {
    // fstp at 0x00734445.
    volatile float threshold =
        static_cast<long double>(NFS_OBJ(onlineManagerStorage, .field_80[316].field_0C)) +
        NFS_OBJ(onlineManagerStorage, .field_80[316].field_0C);
    unk_50[0] = 0.0f;
    unk_50[1] = 0.0f;
    unk_50[2] = 0.0f;
    unk_50[3] = 0.0f;
    // 0x00734449: read unless the flag is set and 0x20 is clear.
    if (unk_70 == 0 || (mode & 0x20) != 0) {
        ReadDampedComponent(unk_50[1], reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[297].field_00[1])), threshold);
    }
    acceleration[0] = 0.0f;
    acceleration[1] = 0.0f;
    acceleration[2] = 0.0f;
    ReadDampedComponent(acceleration[0], reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[297].field_00[1])), threshold);
    ReadDampedComponent(acceleration[1], reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[297].field_00[1])), threshold);
    ReadDampedComponent(acceleration[2], reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[297].field_00[1])), threshold);
}

void CarStateRecord::DecodeSpin(void* reader, unsigned char mode) {
    unk_40[0] = 0.0f;
    unk_40[1] = 0.0f;
    unk_40[2] = 0.0f;
    unk_40[3] = 0.0f;
    // 0x0073458A: read when the flag is set or 0x20 is.
    if (unk_70 != 0 || (mode & 0x20) != 0) {
        unk_40[0] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[318].field_00[0])));
        unk_40[2] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[318].field_00[0])));
    }
    // 0x0073461D: the threshold here stays wide (fadd, no store).
    ReadDampedComponent(
        unk_40[1], reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[318].field_00[0])),
        static_cast<long double>(Global<float>(NFS_AT(onlineManagerStorage, 0x1598))) +
            Global<float>(NFS_AT(onlineManagerStorage, 0x1598)));
    // fstp at 0x00734649.
    volatile float threshold =
        static_cast<long double>(Global<float>(NFS_AT(onlineManagerStorage, 0x1068))) +
        Global<float>(NFS_AT(onlineManagerStorage, 0x1068));
    ReadDampedComponent(velocity[0], reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[235].field_00[0])), threshold);
    ReadDampedComponent(velocity[1], reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[235].field_00[0])), threshold);
    ReadDampedComponent(velocity[2], reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[235].field_00[0])), threshold);
}

void CarStateRecord::DecodePose(void* reader, unsigned char mode) {
    // 0x0073471D: the short form when the flag and 0x20 are both clear.
    if (unk_70 == 0 && (mode & 0x20) == 0) {
        float heading;
        ::nfs::Named<ReadFloatFn>(&::nfs::world::ReadFloat_732f20)(
            reader, &heading, QuantizerAt(NFS_AT(onlineManagerStorage, 0x11c8)));
        const long double shifted =
            static_cast<long double>(heading) -
            NFS_OBJ(sharedFloatQuarter);
        // fst at 0x00734744.
        volatile float rounded = shifted;
        const double centred = shifted + NFS_OBJ(sharedGeneralHalf);
        const long double whole =
            math::RoundDown(centred);
        // fstp at 0x0073475E.
        volatile float turns = rounded - whole;
        float matrix[16];
        ::nfs::Named<MakeTurnFn>(&::nfs::math::MakeTurnAboutSecondAxis)(matrix, turns);
        ::nfs::CodeAt<MakeQuaternionFn>(0x005d06a0u)(
            matrix, &orientation[0]);
    } else {
        orientation[0] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)));
        orientation[1] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)));
        orientation[2] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)));
        orientation[3] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)));
    }
    position[0] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[172].field_0C)));
    position[1] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, 0xc98));
    position[2] = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[214].field_00[1])));
}

void CarStateRecord::DecodeExtras(void* reader) {
    unk_0c = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[255].field_0C)));
    unk_60 = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[338].field_0C)));
    unk_1c = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[338].field_0C)));
    unk_2c = ReadQuantized(reader, NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[338].field_0C)));
    unsigned kind = 0;
    ::nfs::net::BitStreamRecord::Read(
        reader, &kind, At<int>(QuantizerAt(NFS_AT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[90].field_0C))), 0x12c));
    unk_72 = static_cast<unsigned char>(
        reinterpret_cast<const ::nfs::net::IntQuantizerDescriptor144*>(
            QuantizerAt(NFS_AT(
                onlineManagerStorage,
                __builtin_offsetof(::nfs::copy::Bss_009B0FA0,
                    field_80[90].field_0C))))->Decode(kind));
    unsigned last = 0;
    ::nfs::net::BitStreamRecord::Read(reader, &last, 1);
    unk_71 = last != 0;
}

} // namespace nfs::world

NFS_BIND_CODE(0x007343c0, nfs::world::CarStateRecord::Decode);
NFS_DIAGNOSTIC_CODE(0x007343c0, nfs::world::CarStateRecord::Decode);
