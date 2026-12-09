#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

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

}  // namespace

// 0x006FF740. One of three slots pointed at the record, chosen by kind, and
// the object marked. A record that is spent -- byte +0x22 up -- is refused,
// but the mark is laid down all the same, because the original writes it
// before it looks.
void NFS_THISCALL PublishByKind_6ff740(void* self, void* record,
                                       unsigned kind) {
    At<unsigned char>(self, 0x4) = 1u;
    if (record == nullptr) {
        if (kind == 1u) {
            At<void*>(self, 0x44) = nullptr;
        } else if (kind == 5u) {
            At<void*>(self, 0x4c) = nullptr;
        } else if (kind == 6u) {
            At<void*>(self, 0x48) = nullptr;
        }
        return;
    }
    if (At<unsigned char>(record, 0x22) != 0u) {
        return;
    }
    if (kind == 1u) {
        At<void*>(self, 0x44) = record;
    } else if (kind == 5u) {
        At<void*>(self, 0x4c) = record;
    } else if (kind == 6u) {
        At<void*>(self, 0x48) = record;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff740, nfs::audio::PublishByKind_6ff740);
NFS_DIAGNOSTIC_CODE(0x006ff740, nfs::audio::PublishByKind_6ff740);
