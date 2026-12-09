#include <string.h>
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00700BC0, 0x00700D90 and 0x00700FD0. Three one-word settings taken from
// +0x10 of the message.
void NFS_THISCALL AdoptWithFlags_700bc0(void* self, const void* message) {
    At<unsigned>(self, 0x24) |= 0x10000100u;
    At<unsigned>(self, 0x28) = At<unsigned>(message, 0x10);
}

void NFS_THISCALL AdoptAsFlag_700d90(void* self, const void* message) {
    At<unsigned char>(self, 0x4d) =
        static_cast<int>(At<unsigned>(message, 0x10)) > 0 ? 1u : 0u;
}

void NFS_THISCALL AdoptWord_700fd0(void* self, const void* message) {
    At<unsigned>(self, 0x1e8) = At<unsigned>(message, 0x10);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00700bc0, nfs::audio::AdoptWithFlags_700bc0);
NFS_DIAGNOSTIC_CODE(0x00700bc0, nfs::audio::AdoptWithFlags_700bc0);
NFS_BIND_CODE(0x00700d90, nfs::audio::AdoptAsFlag_700d90);
NFS_DIAGNOSTIC_CODE(0x00700d90, nfs::audio::AdoptAsFlag_700d90);
NFS_BIND_CODE(0x00700fd0, nfs::audio::AdoptWord_700fd0);
NFS_DIAGNOSTIC_CODE(0x00700fd0, nfs::audio::AdoptWord_700fd0);
