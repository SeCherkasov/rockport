#include "game/message/original_data/nis_pixelation_gate.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/car/render/nis_car_light_size.h"
#include "game/message/events/nis_visual_state.h"
#include "game/render/postprocess/motion_blur_permission.h"
#include "game/message/events/nis_visual_requests.h"
#include "game/message/events/arena.h"
#include "game/message/legacy/class_008a6f10.h"
#include "game/lua/state/value_stack.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

void NFS_THISCALL NISVisualRequests::PublishCopLights(
    void* self, unsigned first, unsigned second, unsigned third,
    unsigned fourth, unsigned fifth) {
    auto* const obj = static_cast<Class_008A6F10*>(self);
    obj->field_c = second;
    obj->field_10 = third;
    obj->field_8 = first;
    obj->field_14 = fourth;
    obj->field_4 = 0x20u;
    obj->field_0 = NFS_AT(rdata_008A6F00, __builtin_offsetof(::nfs::copy::Rdata_008A6F00, field_10));
    obj->field_18 = fifth;
    Global<unsigned char>(NFS_AT(nisCarLightOverrideStorage)) =
        static_cast<unsigned char>(first != 0u ? 1 : 0);
    if (obj->field_8 == 0u) {
        return;
    }
    ::nfs::car::NisCarLightSizeBits() = obj->field_c;
    Global<unsigned>(NFS_AT(nisCarLightPositionX)) = obj->field_10;
    Global<unsigned>(NFS_AT(nisCarLightPositionY)) = obj->field_14;
    Global<unsigned>(NFS_AT(nisCarLightPositionZ)) = obj->field_18;
}

void NFS_THISCALL NISVisualRequests::PublishPixelate(
    void* self, unsigned first, unsigned second, unsigned third) {
    At<unsigned>(self, 0xc) = second;
    At<unsigned>(self, 0x4) = 0x20u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6FE4, __builtin_offsetof(::nfs::copy::Rdata_008A6FE4, field_14));
    At<unsigned>(self, 0x8) = first;
    ::nfs::StoreWord(self, 0x10, third);
    if (first == 0u) {
        Global<unsigned char>(NFS_AT(nisPixelationEnableStorage)) = 0;
        return;
    }
    Global<unsigned char>(NFS_AT(nisPixelationEnableStorage)) = 1;
    Global<float>(PixelationSecondSizeAddress()) = At<float>(self, 0x10);
    Global<unsigned>(PixelationFirstSizeAddress()) = At<unsigned>(self, 0xc);
}

void NISVisualRequests::RecordCopLights(void* message) {
    void* const entry = EventArena::Allocate(0x20);
    if (entry == nullptr) {
        return;
    }
    PublishCopLights(entry,
        At<unsigned>(message, 0x4),
        At<unsigned>(message, 0x8),
        At<unsigned>(message, 0xc),
        At<unsigned>(message, 0x10),
        At<unsigned>(message, 0x14));
}

void NISVisualRequests::RecordPixelate(void* message) {
    void* const entry = EventArena::Allocate(0x20);
    if (entry == nullptr) {
        return;
    }
    PublishPixelate(entry,
        At<unsigned>(message, 0x4),
        At<unsigned>(message, 0x8),
        At<unsigned>(message, 0xc));
}

void* NFS_THISCALL NISVisualRequests::PublishMotionBlur(void* self, unsigned first) {
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A6F84, __builtin_offsetof(::nfs::copy::Rdata_008A6F84, field_0C));
    At<unsigned>(self, 0x04) = 0x10u;
    At<unsigned>(self, 0x08) = first;
    ::nfs::render::NISMotionBlurPermission() =
        static_cast<unsigned char>(first != 0u ? 1u : 0u);
    return self;
}

void NISVisualRequests::RecordMotionBlur(void* message) {
    void* const entry = EventArena::Allocate(0x10);
    if (entry == nullptr) {
        return;
    }
    const unsigned first = At<unsigned>(message, 0x4);
    At<unsigned>(entry, 0x4) = 0x10;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A6F84, __builtin_offsetof(::nfs::copy::Rdata_008A6F84, field_0C));
    At<unsigned>(entry, 0x8) = first;
    ::nfs::render::NISMotionBlurPermission() =
        static_cast<unsigned char>(first != 0 ? 1 : 0);
}

int NISVisualRequests::RecordMotionBlurFromScript(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    void* const record = EventArena::Allocate(0x10u);
    if (record == nullptr) {
        return 0;
    }
    const int value =
        ::nfs::math::IntegerConversion::ToInt32(static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<int>(record, 0x8) = value;
    At<unsigned>(record, 0x4) = 0x10u;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A6F84, __builtin_offsetof(::nfs::copy::Rdata_008A6F84, field_0C));
    ::nfs::render::NISMotionBlurPermission() = value != 0 ? 1u : 0u;
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00622c20, nfs::message::NISVisualRequests::PublishCopLights);
NFS_DIAGNOSTIC_CODE(0x00622c20, nfs::message::NISVisualRequests::PublishCopLights);
NFS_BIND_CODE(0x006231f0, nfs::message::NISVisualRequests::PublishPixelate);
NFS_DIAGNOSTIC_CODE(0x006231f0, nfs::message::NISVisualRequests::PublishPixelate);
NFS_BIND_CODE(0x0062dc70, nfs::message::NISVisualRequests::RecordCopLights);
NFS_DIAGNOSTIC_CODE(0x0062dc70, nfs::message::NISVisualRequests::RecordCopLights);
NFS_BIND_CODE(0x0062e610, nfs::message::NISVisualRequests::RecordPixelate);
NFS_DIAGNOSTIC_CODE(0x0062e610, nfs::message::NISVisualRequests::RecordPixelate);
NFS_BIND_CODE(0x00622ee0, nfs::message::NISVisualRequests::PublishMotionBlur);
NFS_DIAGNOSTIC_CODE(0x00622ee0, nfs::message::NISVisualRequests::PublishMotionBlur);
NFS_BIND_CODE(0x0062e320, nfs::message::NISVisualRequests::RecordMotionBlur);
NFS_DIAGNOSTIC_CODE(0x0062e320, nfs::message::NISVisualRequests::RecordMotionBlur);
NFS_BIND_CODE(0x0062e360, nfs::message::NISVisualRequests::RecordMotionBlurFromScript);
NFS_DIAGNOSTIC_CODE(0x0062e360, nfs::message::NISVisualRequests::RecordMotionBlurFromScript);
