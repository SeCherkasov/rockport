#include "game/math/calculation.h"
#include "game/math/sampling/average.h"
#include "game/math/sampling/average_window.h"

#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"

namespace {
using SampleWord = unsigned __attribute__((may_alias));
unsigned ReadBits(const float& value) {
    return *reinterpret_cast<const volatile SampleWord*>(&value);
}
const unsigned& WordSlot(const float& value) {
    return *reinterpret_cast<const SampleWord*>(&value);
}
}  // namespace

// Keep existing physical names and stack-word signatures for finite callers.
namespace nfs::audio {
void* NFS_THISCALL ConstructTaggedRecord_6539a0(void* self) {
    return static_cast<math::Average*>(self)->InitializeEmpty();
}
}  // namespace nfs::audio

namespace nfs::math {
void* NFS_THISCALL Average_Construct(void* self, int capacity) {
    return static_cast<Average*>(self)->Initialize(__builtin_bit_cast(unsigned, capacity));
}
void NFS_THISCALL Average_Init(void* self, int capacity) {
    static_cast<Average*>(self)->Resize(reinterpret_cast<const unsigned&>(capacity));
}
void NFS_THISCALL Average_Destroy(void* self) {
    static_cast<Average*>(self)->Destroy();
}
void NFS_THISCALL Average_Record(void* self, float value) {
    static_cast<Average*>(self)->Record(ReadBits(value));
}
void NFS_THISCALL Average_Flush(void* self, float value) {
    static_cast<Average*>(self)->Flush(ReadBits(value));
}
::nfs::math::Calculation NFS_THISCALL Average_GetLastRecordedValue(const void* self) {
    return static_cast<const Average*>(self)->LastRecordedValue();
}
void* NFS_THISCALL AverageWindow_Construct(void* self, float duration, float rate) {
    return static_cast<AverageWindow*>(self)->Initialize(WordSlot(duration), ReadBits(rate));
}
void NFS_THISCALL Destroy_653c30(void* self) {
    static_cast<AverageWindow*>(self)->Destroy();
}
::nfs::math::Calculation NFS_THISCALL ElementAt10_653cf0(void* self) {
    return static_cast<AverageWindow*>(self)->OldestValue();
}
::nfs::math::Calculation NFS_THISCALL ElementAt30_653d00(void* self) {
    return static_cast<AverageWindow*>(self)->OldestTimestamp();
}
void NFS_THISCALL PushStampedSampleAndAverage(void* self, float value, float stamp) {
    static_cast<AverageWindow*>(self)->Record(ReadBits(value), ReadBits(stamp));
}
}  // namespace nfs::math

namespace nfs::leaf18 {
void NFS_THISCALL FillAndScale_653b70(void* self, float value) {
    static_cast<math::Average*>(self)->Reset(ReadBits(value));
}
}  // namespace nfs::leaf18

namespace nfs::sweep01 {
void NFS_THISCALL Average_653ab0(void* self) {
    static_cast<math::Average*>(self)->Recalculate();
}
void NFS_THISCALL AverageWindow_Reset(void* self, float value) {
    static_cast<math::AverageWindow*>(self)->Reset(ReadBits(value));
}
}  // namespace nfs::sweep01

#if !defined(__x86_64__)
NFS_BIND_CODE(0x006539a0, nfs::audio::ConstructTaggedRecord_6539a0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x006539a0, nfs::audio::ConstructTaggedRecord_6539a0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x006539d0, nfs::math::Average_Init);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x006539d0, nfs::math::Average_Init);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653a40, nfs::math::Average_Destroy);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653a40, nfs::math::Average_Destroy);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653ab0, nfs::sweep01::Average_653ab0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653ab0, nfs::sweep01::Average_653ab0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653b10, nfs::math::Average_Record);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653b10, nfs::math::Average_Record);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653b70, nfs::leaf18::FillAndScale_653b70);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653b70, nfs::leaf18::FillAndScale_653b70);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653bb0, nfs::math::Average_Flush);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653bb0, nfs::math::Average_Flush);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653c00, nfs::math::Average_GetLastRecordedValue);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653c00, nfs::math::Average_GetLastRecordedValue);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653c30, nfs::math::Destroy_653c30);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653c30, nfs::math::Destroy_653c30);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653ca0, nfs::sweep01::AverageWindow_Reset);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653ca0, nfs::sweep01::AverageWindow_Reset);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653cf0, nfs::math::ElementAt10_653cf0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653cf0, nfs::math::ElementAt10_653cf0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653d00, nfs::math::ElementAt30_653d00);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653d00, nfs::math::ElementAt30_653d00);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653d10, nfs::math::PushStampedSampleAndAverage);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653d10, nfs::math::PushStampedSampleAndAverage);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065c540, nfs::math::Average_Construct);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065c540, nfs::math::Average_Construct);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065c5a0, nfs::math::AverageWindow_Construct);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065c5a0, nfs::math::AverageWindow_Construct);
#endif

namespace nfs::math {

void NFS_THISCALL DestroyEmbeddedAverage(void* owner) {
    Average_Destroy(static_cast<char*>(owner) + 0x14);
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x004b0fe0, nfs::math::DestroyEmbeddedAverage);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x004b0fe0, nfs::math::DestroyEmbeddedAverage);
#endif
