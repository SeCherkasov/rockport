#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/camera/controllers/camera_state_record.h"
#include "core/hook.h"
#include "game/camera/original_data/objects.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 { void* Relay_45ed30(void*, const void*); }
namespace nfs::math { void NormaliseThree(float*, const float*); }

namespace nfs::camera {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
unsigned LoadRawWord(const void* source) {
    unsigned word;
    __builtin_memcpy(&word, source, sizeof word);
    return word;
}
void StoreRawWord(void* destination, unsigned word) {
    __builtin_memcpy(destination, &word, sizeof word);
    // Keep each forward DWORD read/store distinct when the ranges overlap.
    asm volatile("" : : : "memory");
}
__attribute__((noipa)) CameraKeyedRecord* FindIncoming(
    CameraRecordBanks* owner, const volatile int* incomingKey) {
    return owner->Find(*incomingKey);
}
__attribute__((noipa)) CameraStateRecord* CopyCaptured(
    CameraStateRecord* owner, const CameraStateRecord* source) {
    return owner->CopyFrom(source);
}
} // namespace

void CameraStateRecord::Arm() {
    armed = 1;
    frameStamp = Global<volatile unsigned>(NFS_AT(realTimeTicks));
}

void CameraStateRecord::SetWord(unsigned short value) {
    if (Global<volatile unsigned>(NFS_AT(viewStatePublicationGate)) == 0)
        wordC4 = value;
}

CameraStateRecord* CameraStateRecord::CopyFrom(const CameraStateRecord* source) {
    armed = 0;
    unk_2a4 = source->unk_2a4;
    resetMarker = 0x80000000u;
    frameStamp = Global<volatile unsigned>(NFS_AT(realTimeTicks));
    unk_2b0 = source->unk_2b0;
    CopyPayload(source);
    return this;
}

void CameraStateRecord::CopyPayload(const CameraStateRecord* source) {
    auto* destination = reinterpret_cast<unsigned char*>(this);
    const auto* input = reinterpret_cast<const unsigned char*>(source);
    // Native REP MOVSD runs forward. This is deliberately a word-at-a-time
    // overlapping copy, including source==destination and unaligned ranges.
    for (unsigned offset = 0; offset != 0x2a0; offset += 4)
        StoreRawWord(destination + offset, LoadRawWord(input + offset));
}

CameraKeyedRecord* CameraRecordBanks::Find(const volatile int& incomingKey) {
    const bool mode3 = ::nfs::render::SceneViewLayout::RequestedCameraMode() == 3;
    const int count = mode3 ? mode3Count : normalCount;
    if (count <= 0) return nullptr;
    // A mode callback may change the actual formal. Capture it once, only
    // after the native positive-count test; compare signed-short record keys.
    const int key = incomingKey;
    unsigned record = reinterpret_cast<unsigned>(this) + (mode3 ? 0x10cu : 0x10u);
    for (int index = 0; index < count; ++index, record += 0x24u) {
        auto* candidate = reinterpret_cast<CameraKeyedRecord*>(record);
        if (key == candidate->key) return candidate;
    }
    return nullptr;
}

float* CameraDirectionSnapshot::PublishNormalized() const {
    alignas(16) unsigned char snapshot[0x40];
    sweep06::Relay_45ed30(snapshot, this);
    if ((Global<volatile unsigned char>(NFS_AT(bss_00911210)) & 1u) == 0) {
        const unsigned flags = Global<volatile unsigned>(NFS_AT(bss_00911210));
        Global<volatile unsigned>(NFS_AT(bss_00911210)) = flags | 1u;
    }
    auto* const output = reinterpret_cast<float*>(NFS_AT(bss_00911200));
    math::NormaliseThree(output, reinterpret_cast<const float*>(snapshot + 0x10));
    return output;
}

void NFS_THISCALL ArmCameraState(CameraStateRecord* owner) { owner->Arm(); }
void NFS_THISCALL SetCameraStateWord(CameraStateRecord* owner, unsigned short value) {
    owner->SetWord(value);
}
float* NFS_THISCALL PublishCameraDirection(const CameraDirectionSnapshot* owner) {
    return owner->PublishNormalized();
}

// The mode lookup may write the original key formal; borrow its address.
__attribute__((naked)) CameraKeyedRecord* NFS_THISCALL FindCameraStateRecord(
    CameraRecordBanks*, int) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t"
        ".cfi_offset %%ebp,-8\n\tmovl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\tpopl %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret $4"
        : : [body] "i"(&FindIncoming) : "memory");
}

// Native captures source before its first destination store. Do the capture
// before entering C++ so aliasing destination writes cannot replace that cell.
__attribute__((naked)) CameraStateRecord* NFS_THISCALL CopyCameraStateRecord(
    CameraStateRecord*, const CameraStateRecord*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t"
        ".cfi_offset %%ebp,-8\n\tmovl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\tmovl 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\tpopl %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret $4"
        : : [body] "i"(&CopyCaptured) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00466ca0, nfs::camera::ArmCameraState);
NFS_DIAGNOSTIC_CODE(0x00466ca0, nfs::camera::ArmCameraState);
NFS_BIND_CODE(0x00466d40, nfs::camera::SetCameraStateWord);
NFS_DIAGNOSTIC_CODE(0x00466d40, nfs::camera::SetCameraStateWord);
NFS_BIND_CODE(0x00466f70, nfs::camera::FindCameraStateRecord);
NFS_DIAGNOSTIC_CODE(0x00466f70, nfs::camera::FindCameraStateRecord);
NFS_BIND_CODE(0x00466fe0, nfs::camera::CopyCameraStateRecord);
NFS_DIAGNOSTIC_CODE(0x00466fe0, nfs::camera::CopyCameraStateRecord);
NFS_BIND_CODE(0x00467060, nfs::camera::PublishCameraDirection);
NFS_DIAGNOSTIC_CODE(0x00467060, nfs::camera::PublishCameraDirection);
