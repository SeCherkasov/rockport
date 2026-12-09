#include "core/hook.h"
#include "game/audio/banks/aems_manager.h"
#include "core/original.h"
#include "game/audio/legacy/class_00898614.h"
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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace



// 0x004D8EC0. The table at 0x00898614 and thirteen cleared words. The gaps at
// +0x18, +0x1C, +0x28 and +0x38 are the original's own and are left alone.
// The object stays in eax from the first instruction to the last, so it is the
// answer -- `msvc/tiny6.cpp` and `audio/poolfactories.cpp` both read it.
void* NFS_THISCALL MakeListener(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_00898614*>(self);
    obj->field_0 = NFS_AT(rdata_008985D0, 0x44);
    obj->field_4 = 0u;
    obj->field_8 = 0u;
    obj->field_c = 0u;
    obj->field_10 = 0u;
    obj->field_14 = 0u;
    obj->field_20 = 0u;
    obj->field_24 = 0u;
    obj->field_2c = 0u;
    obj->field_30 = 0u;
    obj->field_34 = 0u;
    obj->field_3c = 0u;
    obj->field_40 = 0u;
    return self;
}

// 0x004DDE10. Whether the entry at the given slot stands past the given
// reading -- strictly, and never for one that is not a number.
bool SlotIsPast(float reading, int slot) {
    if (slot >= Global<int>(NFS_AT(data_008EF998))) return false;
    void* const entry = Global<void*>(NFS_AT(bss_009142D0) + static_cast<unsigned>(slot) * 4u);
    if (entry == nullptr) return false;
    return At<float>(At<void*>(entry, 0x34), 0xa4) > reading;
}


}  // namespace nfs::audio

NFS_BIND_CODE(0x004d8ec0, nfs::audio::MakeListener);
NFS_DIAGNOSTIC_CODE(0x004d8ec0, nfs::audio::MakeListener);
NFS_BIND_CODE(0x004dde10, nfs::audio::SlotIsPast);
NFS_DIAGNOSTIC_CODE(0x004dde10, nfs::audio::SlotIsPast);
