#include "game/world/vehicles/car_state_record.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::math {
void TransformVector_401670(const void*, const void*, void*);
using TransformVector_401670Fn = void(const void*, const void*, void*);
}

namespace nfs::world {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
long double Wide(float value) { return value; }
using FindInterfaceFn = void* NFS_THISCALL(void* list, unsigned id);
using QueryFn = void* NFS_THISCALL(void* self);
using WideQueryFn = long double NFS_THISCALL(void* self);
using IntQueryFn = int NFS_THISCALL(void* self);
using TestFn = bool NFS_THISCALL(void* self);
using TensorFn = void NFS_THISCALL(const float* tensor,
                                              const float* orientation,
                                              float* out);

using AxisFn = float*(const void* quaternion, float* result);
using ReceiveAxisFn = void NFS_THISCALL(void* receiver, void* source, const float* axis);
} // namespace

// 7407C0,616 bytes: native4, void thiscall2/RET8. Publish timing after capture.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CarStateRecord::CaptureFrom(CarStateRecord* record,
    void* simable, float now) {
    record->CaptureDescription(simable);
    record->CaptureStatus(simable);
    record->CaptureMotion(simable);
    record->unk_64 = 0x41555555u;
    record->unk_68 = 0x3f800000u;
    ::nfs::CopyWords(&record->stampBits, &now, 1);
}

void CarStateRecord::CaptureDescription(void* simable) {
    void* const found = ::nfs::Named<FindInterfaceFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(simable, 0x4), CodeAddress(0x00403f90u));
    if (found != nullptr) {
        unsigned char* const info = static_cast<unsigned char*>(
            Slot<QueryFn>(found, 0x8)(found));
        unk_0cBits = At<unsigned>(info, 0x4);
        unk_1cBits = At<unsigned>(info, 0x14);
        unk_2cBits = At<unsigned>(info, 0x18);
        unk_60Bits = At<unsigned>(info, 0x1c);
        void* const engine = ::nfs::Named<FindInterfaceFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(simable, 0x4), CodeAddress(0x00404020u));
        unsigned char flag = 0;
        if (engine != nullptr &&
            Slot<WideQueryFn>(engine, 0x1c)(engine) >
                NFS_OBJ(sharedFloatZero)) {
            flag = At<unsigned char>(info, 0x21);
        }
        unk_71 = flag;
    }
}

void CarStateRecord::CaptureStatus(void* simable) {
    void* const gear = ::nfs::Named<FindInterfaceFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(simable, 0x4), CodeAddress(0x00404010u));
    if (gear != nullptr) {
        int value = Slot<IntQueryFn>(gear, 0x4)(gear);
        if (value < 0) {
            value = 0;
        } else if (value > 7) {
            value = 7;
        }
        unk_72 = static_cast<unsigned char>(value);
    }
    unk_70 = 0;
    void* const list = ::nfs::Named<FindInterfaceFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(simable, 0x4), CodeAddress(0x00404040u));
    if (list != nullptr) {
        if (Slot<IntQueryFn>(list, 0x8)(list) == 0) {
            unk_70 = 1;
        } else {
            const int index = Slot<IntQueryFn>(list, 0x4c)(list);
            if (index < Slot<IntQueryFn>(list, 0x8)(list)) {
                unk_70 = 1;
            }
        }
    }

}

void CarStateRecord::CaptureMotion(void* simable) {
    void* const mover = Slot<QueryFn>(simable, 0x50)(simable);
    ::nfs::CopyWords(position, Slot<QueryFn>(mover, 0x20)(mover),
                     3);
    ::nfs::CopyWords(velocity, Slot<QueryFn>(mover, 0x24)(mover),
                     3);
    ::nfs::CopyWords(orientation, Slot<QueryFn>(mover, 0x44)(mover),
                     4);
    ::nfs::CopyWords(unk_40, Slot<QueryFn>(mover, 0x28)(mover),
                     3);
    void* const body = ::nfs::Named<FindInterfaceFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(simable, 0x4), CodeAddress(0x004039c0u));
    if (body != nullptr) {
        const float x = velocity[0];
        const float y = velocity[1];
        const float z = velocity[2];
        if (Wide(x) * x + Wide(y) * y + Wide(z) * z >
                NFS_OBJ(sharedUnitAndBaseInterface, .unity) &&
            !Slot<TestFn>(body, 0x40)(body)) {
            volatile float scale =
                Slot<WideQueryFn>(mover, 0x1c)(mover);
            const float* const axis = static_cast<const float*>(
                Slot<QueryFn>(body, 0x8c)(body));
            acceleration[0] = Wide(scale) * axis[0];
            acceleration[1] = Wide(scale) * axis[1];
            acceleration[2] = Wide(scale) * axis[2];
        } else {
            acceleration[0] = 0.0f;
            acceleration[1] = 0.0f;
            acceleration[2] = 0.0f;
        }
        float spin[3];
        ::nfs::CopyWords(spin, Slot<QueryFn>(body, 0x70)(body), 3);
        alignas(4) float inverse[16];
        const float* const orientation = static_cast<const float*>(
            Slot<QueryFn>(body, 0xa4)(body));
        ::nfs::CodeAt<TensorFn>(0x00486bd0u)(spin, orientation, inverse);
        const float* const angular = static_cast<const float*>(
            Slot<QueryFn>(body, 0x90)(body));
        ::nfs::Named<::nfs::math::TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(angular, inverse, spin);
        ::nfs::CopyWords(unk_50, spin, 3);
    }
}

// 734B60,45 bytes: native4, void thiscall1/RET4; axis is borrowed for this call.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CarStateRecord::ExportAxisZ(CarStateRecord* record, void* receiver) {
    float axis[3];
    ::nfs::CodeAt<AxisFn>(0x005ca870u)(record->orientation,
                                            axis);
    Slot<ReceiveAxisFn>(receiver, 0x68)(receiver, record, axis);
}

} // namespace nfs::world

NFS_BIND_CODE(0x007407c0, nfs::world::CarStateRecord::CaptureFrom);
NFS_DIAGNOSTIC_CODE(0x007407c0, nfs::world::CarStateRecord::CaptureFrom);
NFS_BIND_CODE(0x00734b60, nfs::world::CarStateRecord::ExportAxisZ);
NFS_DIAGNOSTIC_CODE(0x00734b60, nfs::world::CarStateRecord::ExportAxisZ);
