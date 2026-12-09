#include "game/array/element_lifetime.h"
#include "game/runtime/exit_registry.h"
#include "game/audio/banks/sound_load_record.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {

constinit SoundLoadRecord SoundLoadListings::records_[SoundLoadListings::kCapacity]{};

void* NFS_THISCALL Construct_4b8a90(void* self) {
    return static_cast<AssetDescription*>(self)->Initialize();
}

void* NFS_THISCALL Construct_4b8af0(void* self) {
    return static_cast<SoundLoadRequest*>(self)->Initialize();
}

void* NFS_THISCALL Construct_4cff40(void* self) {
    return static_cast<SoundLoadRecord*>(self)->Construct();
}

void NFS_THISCALL Clear_4ca1a0(void* self) {
    static_cast<SoundLoadRecord*>(self)->Clear();
}

void NFS_THISCALL DestroyVectors_4cc470(void* self) {
    static_cast<SoundLoadRecord*>(self)->Destroy();
}

void* NFS_THISCALL StealRecord_4cf720(void* self, void* source) {
    return static_cast<SoundLoadRecord*>(self)->TakeFrom(
        static_cast<SoundLoadRecord*>(source));
}

void NFS_THISCALL Clear_4c68d0(void* self) {
    static_cast<AemsLoadTable*>(self)->Clear();
}

void NFS_THISCALL ResizeLoadWords_4ce820(
    void* self, unsigned wanted, unsigned valueWord) {
    static_cast<SoundLoadWords*>(self)->ResizeFill(wanted, valueWord);
}

void NFS_THISCALL AppendLoadWords_4ceeb0(void* self, const unsigned* value) {
    static_cast<SoundLoadWords*>(self)->Append(value);
}

void NFS_THISCALL AppendLoadWords_4cf700(void* self, const unsigned* value) {
    static_cast<SoundLoadWords*>(self)->Append(value);
}

}  // namespace nfs::audio

namespace nfs::stl {

void NFS_THISCALL VectorFree_4ccd90(void* self) {
    static_cast<audio::SoundLoadWords*>(self)->Clear();
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x004b8a90, nfs::audio::Construct_4b8a90);
NFS_DIAGNOSTIC_CODE(0x004b8a90, nfs::audio::Construct_4b8a90);
NFS_BIND_CODE(0x004b8af0, nfs::audio::Construct_4b8af0);
NFS_DIAGNOSTIC_CODE(0x004b8af0, nfs::audio::Construct_4b8af0);
NFS_BIND_CODE(0x004cff40, nfs::audio::Construct_4cff40);
NFS_DIAGNOSTIC_CODE(0x004cff40, nfs::audio::Construct_4cff40);
NFS_BIND_CODE(0x004ca1a0, nfs::audio::Clear_4ca1a0);
NFS_DIAGNOSTIC_CODE(0x004ca1a0, nfs::audio::Clear_4ca1a0);
NFS_BIND_CODE(0x004cc470, nfs::audio::DestroyVectors_4cc470);
NFS_DIAGNOSTIC_CODE(0x004cc470, nfs::audio::DestroyVectors_4cc470);
NFS_BIND_CODE(0x004cf720, nfs::audio::StealRecord_4cf720);
NFS_DIAGNOSTIC_CODE(0x004cf720, nfs::audio::StealRecord_4cf720);
NFS_BIND_CODE(0x004c68d0, nfs::audio::Clear_4c68d0);
NFS_DIAGNOSTIC_CODE(0x004c68d0, nfs::audio::Clear_4c68d0);
NFS_BIND_CODE(0x004ce820, nfs::audio::ResizeLoadWords_4ce820);
NFS_DIAGNOSTIC_CODE(0x004ce820, nfs::audio::ResizeLoadWords_4ce820);
NFS_BIND_CODE(0x004ceeb0, nfs::audio::AppendLoadWords_4ceeb0);
NFS_DIAGNOSTIC_CODE(0x004ceeb0, nfs::audio::AppendLoadWords_4ceeb0);
NFS_BIND_CODE(0x004cf700, nfs::audio::AppendLoadWords_4cf700);
NFS_DIAGNOSTIC_CODE(0x004cf700, nfs::audio::AppendLoadWords_4cf700);
NFS_BIND_CODE(0x004ccd90, nfs::stl::VectorFree_4ccd90);
NFS_DIAGNOSTIC_CODE(0x004ccd90, nfs::stl::VectorFree_4ccd90);

namespace nfs::audio {

namespace {
void NFS_THISCALL InitializeSoundLoadRecord(void* storage) {
    static_cast<SoundLoadRecord*>(storage)->Construct();
}

void DestroySoundLoadRecords() {
    ::nfs::array::DestroyElements(
        SoundLoadListings::Records(), sizeof(SoundLoadRecord), SoundLoadListings::kCapacity,
        DestroyVectors_4cc470);
}
}  // namespace

// Native startup slot 0x00885610 constructs the array before registering cleanup.
int InitializeSoundLoadRecords() {
    ::nfs::array::ConstructElements(
        SoundLoadListings::Records(), sizeof(SoundLoadRecord), SoundLoadListings::kCapacity,
        InitializeSoundLoadRecord, DestroyVectors_4cc470);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroySoundLoadRecords);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00885610, nfs::audio::InitializeSoundLoadRecords);
NFS_DIAGNOSTIC_CODE(0x00885610, nfs::audio::InitializeSoundLoadRecords);
