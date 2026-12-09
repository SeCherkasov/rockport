#include "game/audio/banks/sound_load_record.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {

void NFS_THISCALL ReserveLoadBlocks_4ce420(void* self, unsigned count) {
    static_cast<SoundLoadWords*>(self)->ReserveResidentBlocks(count);
}

void NFS_THISCALL ReserveLoadWords_4ce520(void* self, unsigned count) {
    static_cast<SoundLoadWords*>(self)->ReserveUnk4c(count);
}

void NFS_THISCALL InsertLoadWords_4cdba0(
    void* self, void* where, unsigned count, const unsigned* value) {
    static_cast<SoundLoadWords*>(self)->InsertRepeated(
        static_cast<unsigned char*>(where), count, value);
}

void NFS_THISCALL InsertLoadBlocks_4cde30(
    void* self, void* where, unsigned count, const unsigned* value) {
    static_cast<SoundLoadWords*>(self)->InsertResidentBlocks(
        static_cast<unsigned char*>(where), count, value);
}

void NFS_THISCALL InsertLoadWords_4ce0c0(
    void* self, void* where, unsigned count, const unsigned* value) {
    static_cast<SoundLoadWords*>(self)->InsertUnk4c(
        static_cast<unsigned char*>(where), count, value);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ce420, nfs::audio::ReserveLoadBlocks_4ce420);
NFS_DIAGNOSTIC_CODE(0x004ce420, nfs::audio::ReserveLoadBlocks_4ce420);
NFS_BIND_CODE(0x004ce520, nfs::audio::ReserveLoadWords_4ce520);
NFS_DIAGNOSTIC_CODE(0x004ce520, nfs::audio::ReserveLoadWords_4ce520);
NFS_BIND_CODE(0x004cdba0, nfs::audio::InsertLoadWords_4cdba0);
NFS_DIAGNOSTIC_CODE(0x004cdba0, nfs::audio::InsertLoadWords_4cdba0);
NFS_BIND_CODE(0x004cde30, nfs::audio::InsertLoadBlocks_4cde30);
NFS_DIAGNOSTIC_CODE(0x004cde30, nfs::audio::InsertLoadBlocks_4cde30);
NFS_BIND_CODE(0x004ce0c0, nfs::audio::InsertLoadWords_4ce0c0);
NFS_DIAGNOSTIC_CODE(0x004ce0c0, nfs::audio::InsertLoadWords_4ce0c0);
