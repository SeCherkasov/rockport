#include "core/hook.h"
#include "game/audio/state/collection_key_pin.h"
#include "core/original.h"
#include "game/audio/legacy/class_00898740.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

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

// 0x004D9DD0. A source of one kind: its table, a cleared body, the count at
// +0x1C set to one and the reading at +0x20 to 135. The global byte at
// 0x008EFA38 is raised with it.
void NFS_THISCALL MakeSourceOfOne(void* self) {
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned char>(self, 0x18) = 0;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008985D0, 0x150);
    At<unsigned>(self, 0x1c) = 1u;
    At<unsigned>(self, 0x20) = 0x43070000u;
    Global<unsigned char>(CollectionKeyPinAddress()) = 1;
}

// 0x004D9E30. The same for a source of two, with a further cleared word at
// +0x24 and its own table. The object opens the body in eax (`mov eax,ecx`)
// and is never written over, so it is the answer; 0x004CC06F reads it right
// after the call.
void* NFS_THISCALL MakeSourceOfTwo(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_00898740*>(self);
    obj->field_c = 0u;
    obj->field_14 = 0u;
    obj->field_4 = 0u;
    obj->field_8 = 0u;
    obj->field_18 = 0;
    At<unsigned>(self, 0x10) = 0u;
    Global<unsigned char>(CollectionKeyPinAddress()) = 1;
    obj->field_0 = NFS_AT(rdata_008985D0, 0x170);
    At<unsigned>(self, 0x24) = 0u;
    obj->field_1c = 2u;
    obj->field_20 = 0x43070000u;
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d9dd0, nfs::audio::MakeSourceOfOne);
NFS_DIAGNOSTIC_CODE(0x004d9dd0, nfs::audio::MakeSourceOfOne);
NFS_BIND_CODE(0x004d9e30, nfs::audio::MakeSourceOfTwo);
NFS_DIAGNOSTIC_CODE(0x004d9e30, nfs::audio::MakeSourceOfTwo);
