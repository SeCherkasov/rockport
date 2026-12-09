#include "game/camera/controllers/camera_scene_directory.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/anim/directory/scene_name_directory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
void* RecordAt_445630(int index);
unsigned NFS_THISCALL FindByKey_4455f0(void* self, unsigned key);
}
namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::world {
unsigned CountNodes_727170(const void* key, const void* tag);
void* GetTrackPositionMarker(const void* tag, unsigned index);
}

namespace nfs::camera {
namespace {
const char* MomentName(int moment) {
    return static_cast<const char*>(anim::RecordAt_445630(moment));
}
const void* MarkerTag(const char* name) {
    return reinterpret_cast<const void*>(str::Hash(name));
}
__attribute__((noipa)) void* FindIncomingMarker(CameraMarkerArguments* incoming) {
    const int moment = incoming->moment;
    return CameraMomentMarkers(moment).Find(incoming->index);
}
__attribute__((noipa)) unsigned WriteIncomingSceneName(CameraSceneNameArguments* incoming) {
    return CameraSceneDirectory::WriteSceneName(*incoming);
}
} // namespace

unsigned CameraMomentMarkers::Count() const {
    const char* const name = MomentName(moment_);
    return name != nullptr ? world::CountNodes_727170(nullptr, MarkerTag(name)) : 0u;
}
unsigned CameraMomentMarkers::CountForMoment(int moment) {
    return CameraMomentMarkers(moment).Count();
}
void* CameraMomentMarkers::Find(const volatile int& incomingIndex) const {
    // Native holds the moment across both lookups, but reads the index only
    // after resolving and counting the initial marker name.
    const int moment = moment_;
    const unsigned count = CameraMomentMarkers(moment).Count();
    const int index = incomingIndex;
    if (index < 0 || index >= __builtin_bit_cast(int, count)) {
        return nullptr;
    }
    const char* const name = MomentName(moment);
    return name != nullptr
        ? world::GetTrackPositionMarker(MarkerTag(name), static_cast<unsigned>(index))
        : nullptr;
}
unsigned CameraSceneDirectory::FindMoment(unsigned key) {
    void* const directory = static_cast<void* volatile&>(::nfs::anim::SceneChunk37070());
    return directory != nullptr ? anim::FindByKey_4455f0(directory, key) : 0xffffffffu;
}
unsigned CameraSceneDirectory::WriteSceneName(CameraSceneNameArguments& incoming) {
    char* const output = incoming.output;
    // This byte can alias the original key cell or the directory slot.
    *reinterpret_cast<volatile char*>(output) = '\0';
    void* const directory = static_cast<void* volatile&>(::nfs::anim::SceneChunk37060());
    if (directory == nullptr) {
        return reinterpret_cast<unsigned>(output);
    }
    const unsigned key = incoming.key;
    return anim::AnimationSceneDirectory::CopySceneName(
        static_cast<anim::AnimationSceneDirectory*>(directory), key, output);
}

__attribute__((naked, noipa)) void* FindCameraMomentMarker(int, int) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[find]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [find] "i" (&FindIncomingMarker) : "eax", "ecx", "edx", "memory", "cc");
}
__attribute__((naked, noipa)) unsigned WriteCameraSceneName(unsigned, char*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[write]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [write] "i" (&WriteIncomingSceneName) : "eax", "ecx", "edx", "memory", "cc");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x0046E7D0, nfs::camera::CameraSceneDirectory::FindMoment);
NFS_DIAGNOSTIC_CODE(0x0046E7D0, nfs::camera::CameraSceneDirectory::FindMoment);
NFS_BIND_CODE(0x0046E800, nfs::camera::CameraMomentMarkers::CountForMoment);
NFS_DIAGNOSTIC_CODE(0x0046E800, nfs::camera::CameraMomentMarkers::CountForMoment);
NFS_BIND_CODE(0x0046E830, nfs::camera::FindCameraMomentMarker);
NFS_DIAGNOSTIC_CODE(0x0046E830, nfs::camera::FindCameraMomentMarker);
NFS_BIND_CODE(0x0046E970, nfs::camera::WriteCameraSceneName);
NFS_DIAGNOSTIC_CODE(0x0046E970, nfs::camera::WriteCameraSceneName);
