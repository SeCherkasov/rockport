#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/controllers/sound_object_base.h"
#include "core/field.h"
#include "game/stl/algorithms/fillrecords.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void* self, void* block);
}  // namespace nfs::memory

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A deleting destructor whose block goes back not to the heap but to a pool
// hanging off a global that may not be there yet.
void* ReleaseThenSelf(void* self, unsigned flags) {
    if ((flags & 1u) != 0) {
        unsigned char* const owner =
            *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        if (owner != nullptr) {
            ::nfs::memory::Release_45f2e0(
                *reinterpret_cast<void**>(owner + 0x238), self);
        }
    }
    return self;
}

template <unsigned Destructor>
void* NFS_THISCALL DestroyThenRelease(void* self, unsigned flags) {
    CodeAt<void NFS_THISCALL(void*)>(Destructor)(self);
    return ReleaseThenSelf(self, flags);
}

void* NFS_THISCALL DestroySoundObjectThenRelease(void* self, unsigned flags) {
    static_cast<audio::SoundObjectBase*>(self)->RestoreDispatch();
    return ReleaseThenSelf(self, flags);
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0070d6e0, nfs::shape21::DestroyThenRelease<0x709fc0u>);
NFS_DIAGNOSTIC_CODE(0x0070d6e0, nfs::shape21::DestroyThenRelease<0x709fc0u>);
NFS_BIND_CODE(0x0070e970, nfs::shape21::DestroyThenRelease<0x70d6c0u>);
NFS_DIAGNOSTIC_CODE(0x0070e970, nfs::shape21::DestroyThenRelease<0x70d6c0u>);
NFS_BIND_CODE(0x00704680, nfs::shape21::DestroySoundObjectThenRelease);
NFS_DIAGNOSTIC_CODE(0x00704680, nfs::shape21::DestroySoundObjectThenRelease);
NFS_BIND_CODE(0x00707730, nfs::shape21::DestroySoundObjectThenRelease);
NFS_DIAGNOSTIC_CODE(0x00707730, nfs::shape21::DestroySoundObjectThenRelease);
namespace nfs::shape21 {

void* NFS_STDCALL FillRecordsOurs(void* dest, unsigned count, void* value) {
    ::nfs::stl::FillElevenWordRecords(dest, count, value);
    return static_cast<unsigned char*>(dest) + count * 0x2cu;
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0070b5b0, nfs::shape21::FillRecordsOurs);
NFS_DIAGNOSTIC_CODE(0x0070b5b0, nfs::shape21::FillRecordsOurs);
namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape22

namespace nfs::shape23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape23

namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape24

namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The attached record is flagged before the message goes out, and only if
// there is one attached.
template <unsigned Code>
void NFS_THISCALL MarkThenPost(void* self) {
    void* const record = At<void*>(self, 0x10);
    if (record != nullptr) { At<unsigned>(record, 0x3c) = 1u; }
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, unsigned, unsigned, unsigned)>(0x004b8f80u)(*reinterpret_cast<void**>(NFS_AT_INT(bss_00911FA8)), self, 0u, Code, 0u);
}

}  // namespace nfs::shape25

NFS_BIND_CODE(0x004ddaf0, nfs::shape25::MarkThenPost<0x2u>);
NFS_DIAGNOSTIC_CODE(0x004ddaf0, nfs::shape25::MarkThenPost<0x2u>);
NFS_BIND_CODE(0x004ddda0, nfs::shape25::MarkThenPost<0x7u>);
NFS_DIAGNOSTIC_CODE(0x004ddda0, nfs::shape25::MarkThenPost<0x7u>);
namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The second argument is handed on by address, which is why the original
// writes it back into the caller's own slot first -- a copy of itself onto
// itself, and nothing more.
template <unsigned Target>
void* NFS_THISCALL ForwardWithAddress(void* self, void* first,
                                      unsigned second) {
    CodeAt<void NFS_THISCALL(void*, void*, unsigned, unsigned*)>(Target)(
        self, first, 1u, &second);
    return first;
}

}  // namespace nfs::shape26

NFS_BIND_CODE(0x004c6400, nfs::shape26::ForwardWithAddress<0x4c1020u>);
NFS_DIAGNOSTIC_CODE(0x004c6400, nfs::shape26::ForwardWithAddress<0x4c1020u>);
namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape27
