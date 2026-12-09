#include "game/camera/controllers/camera_binding_access.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::hash {
unsigned long long Hash64String(const char*);
}
namespace nfs {
unsigned HashString(const char*);
}
namespace nfs::math {
struct Matrix44 { float m[16]; };
void SwapBasis(const Matrix44*, Matrix44*);
}

namespace nfs::camera {
namespace {
template<class T> T& Field(void* owner, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(owner) + offset);
}
unsigned LoadWord(const void* source) {
    unsigned word;
    __builtin_memcpy(&word, source, sizeof word);
    return word;
}
void StoreWord(void* destination, unsigned word) {
    __builtin_memcpy(destination, &word, sizeof word);
    asm volatile("" : : : "memory");
}
const char* EmptyText() {
    return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}

// Four action shapes use the same semantic operations but carry the holder
// or validity byte at different offsets. Keep that storage choice at the edge.
__attribute__((noipa)) bool ApplyPair28(void* owner, CameraBindingPairArguments* incoming) {
    CameraBindingHolder* const holder = Field<CameraBindingHolder* volatile>(owner, 0x28);
    return holder != nullptr && holder->ApplyPair(*incoming);
}
__attribute__((noipa)) bool ApplyPair24(void* owner, CameraBindingPairArguments* incoming) {
    CameraBindingHolder* const holder = Field<CameraBindingHolder* volatile>(owner, 0x24);
    return holder != nullptr && holder->ApplyPair(*incoming);
}
void* CopyKey(void* owner, unsigned validityOffset, void* volatile& destination) {
    if (Field<volatile unsigned char>(owner, validityOffset) != 0)
        return Field<CameraBindingKey>(owner, 0x2b0).CopyTo(destination);
    const CameraBindingKey empty = CameraBindingKey::Empty();
    return empty.CopyTo(destination);
}
__attribute__((noipa)) void* CopyKey2E8(void* owner, void* volatile* destination) {
    return CopyKey(owner, 0x2e8, *destination);
}
__attribute__((noipa)) void* CopyKey2C0(void* owner, void* volatile* destination) {
    return CopyKey(owner, 0x2c0, *destination);
}
__attribute__((noipa)) bool PublishFrame(CameraFrameBinding* owner,
                                        CameraFrameOutputArguments* incoming) {
    return owner->Publish(*incoming);
}
} // namespace

CameraBinding* CameraBindingHolder::FindCameraBinding() {
    return static_cast<CameraBinding*>(stl::SortedFindValue8(
        bindings, CodeAddress(0x004039d0u)));
}

bool CameraBindingHolder::ApplyPair(CameraBindingPairArguments& incoming) {
    CameraBinding* const binding = FindCameraBinding();
    return binding != nullptr && binding->ApplyPair(incoming);
}

bool CameraBinding::ApplyPair(CameraBindingPairArguments& incoming) {
    // Lookup can modify either actual formal. The second value and callback
    // table are read again after SetFirst, rather than captured together.
    void* const first = incoming.first;
    callbacks->setFirst(this, first);
    void* const second = incoming.second;
    callbacks->setSecond(this, second);
    return true;
}

CameraBindingKey CameraBindingKey::Empty() {
    const unsigned long long wide = hash::Hash64String(EmptyText());
    CameraBindingKey key;
    key.words[0] = static_cast<unsigned>(wide);
    key.words[1] = static_cast<unsigned>(wide >> 32);
    key.words[2] = HashString(EmptyText());
    key.words[3] = NFS_AT(sharedZeroSentinel);
    return key;
}

void* CameraBindingKey::CopyTo(void* volatile& destination) const {
    // Native reads the first source word before acquiring the output formal,
    // then interleaves each remaining read/store; overlapping keys are valid.
    const unsigned first = words[0];
    auto* const out = static_cast<unsigned char*>(destination);
    StoreWord(out, first);
    StoreWord(out + 4, words[1]);
    StoreWord(out + 8, words[2]);
    StoreWord(out + 12, words[3]);
    return out;
}

bool CameraFrameBinding::Publish(CameraFrameOutputArguments& incoming) {
    const void* const heldBasis = basis;
    if (heldBasis == nullptr) return false;
    math::SwapBasis(static_cast<const math::Matrix44*>(heldBasis),
                    static_cast<math::Matrix44*>(incoming.matrix));
    const float* const point = position;
    unsigned y, z, x;
    // Y alone passes through x87/F32. X/Z remain raw payloads. All three
    // source words are held before output stores, allowing overlapping data.
    asm volatile("flds 4(%[point])\n\tmovl 8(%[point]),%[z]\n\t"
                 "movl (%[point]),%[x]\n\tfchs\n\tfstps %[y]"
        : [y] "=m"(y), [z] "=&r"(z), [x] "=&r"(x)
        : [point] "r"(point)
        : "memory", "st");
    unsigned* const out = incoming.position;
    StoreWord(out, y);
    StoreWord(out + 1, z);
    StoreWord(out + 2, x);
    return true;
}

// These six address-bound fronts pass only original stack-cell addresses to
// ordinary C++ helpers. This is required by callbacks aliasing those cells.
#define CAMERA_BORROWED_FRONT(helper, cleanup) \
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t" \
        ".cfi_offset %%ebp,-8\n\tmovl %%esp,%%ebp\n\t" \
        ".cfi_def_cfa_register %%ebp\n\tleal 8(%%ebp),%%eax\n\t" \
        "pushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t" \
        "addl $8,%%esp\n\tpopl %%ebp\n\t.cfi_restore %%ebp\n\t" \
        ".cfi_def_cfa %%esp,4\n\tret $" cleanup \
        : : [body] "i"(&helper) : "memory")

__attribute__((naked)) unsigned char NFS_THISCALL ApplyCameraPair28(void*, void*, void*) {
    CAMERA_BORROWED_FRONT(ApplyPair28, "8");
}
__attribute__((naked)) unsigned char NFS_THISCALL ApplyCameraPair24(void*, void*, void*) {
    CAMERA_BORROWED_FRONT(ApplyPair24, "8");
}
__attribute__((naked)) unsigned char NFS_THISCALL ApplyCameraPair24Alternate(void*, void*, void*) {
    CAMERA_BORROWED_FRONT(ApplyPair24, "8");
}
__attribute__((naked)) void* NFS_THISCALL CopyCameraKey2E8(void*, void*) {
    CAMERA_BORROWED_FRONT(CopyKey2E8, "4");
}
__attribute__((naked)) void* NFS_THISCALL CopyCameraKey2C0(void*, void*) {
    CAMERA_BORROWED_FRONT(CopyKey2C0, "4");
}
__attribute__((naked)) unsigned char NFS_THISCALL PublishCameraFrameBinding(
    CameraFrameBinding*, void*, unsigned*) {
    CAMERA_BORROWED_FRONT(PublishFrame, "8");
}
#undef CAMERA_BORROWED_FRONT
} // namespace nfs::camera

NFS_BIND_CODE(0x004731d0, nfs::camera::ApplyCameraPair28);
NFS_DIAGNOSTIC_CODE(0x004731d0, nfs::camera::ApplyCameraPair28);
NFS_BIND_CODE(0x00473510, nfs::camera::ApplyCameraPair24);
NFS_DIAGNOSTIC_CODE(0x00473510, nfs::camera::ApplyCameraPair24);
NFS_BIND_CODE(0x00473810, nfs::camera::ApplyCameraPair24Alternate);
NFS_DIAGNOSTIC_CODE(0x00473810, nfs::camera::ApplyCameraPair24Alternate);
NFS_BIND_CODE(0x00473e80, nfs::camera::CopyCameraKey2E8);
NFS_DIAGNOSTIC_CODE(0x00473e80, nfs::camera::CopyCameraKey2E8);
NFS_BIND_CODE(0x00481890, nfs::camera::CopyCameraKey2C0);
NFS_DIAGNOSTIC_CODE(0x00481890, nfs::camera::CopyCameraKey2C0);
NFS_BIND_CODE(0x0047cd70, nfs::camera::PublishCameraFrameBinding);
NFS_DIAGNOSTIC_CODE(0x0047cd70, nfs::camera::PublishCameraFrameBinding);
