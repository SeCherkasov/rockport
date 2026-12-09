#include "game/audio/vehicle/aems_engine_sound_detail.h"
#include "game/audio/legacy/audiomem.h"
namespace nfs::audio {
void NFS_THISCALL Destroy_4f5bc0(void*);
using namespace aemsenginedetail;

AemsEngineSound* AemsEngineSound::Construct() {
    auto& self = *static_cast<volatile AemsEngineSound*>(this);
    self.nodeReading = 0;
    self.owner = nullptr;
    self.source = nullptr;
    self.output = nullptr;
    self.readings = nullptr;
    self.unk_04 = 0;
    self.unk_08 = 0;
    Global<volatile unsigned>(NFS_AT(bss_009142D8)) = 0;
    Global<volatile unsigned>(NFS_AT(bss_009142DC)) = 0;
    self.unk_24 = 0;
    self.reverbNode = nullptr;
    self.sourceNode = nullptr;
    self.parameterSource = nullptr;
    self.record7 = nullptr;
    At<unsigned>(this, 0x3c) = 0;
    self.wantedMode = 0;
    const int advanced = Add(Global<volatile int>(NFS_AT(bss_00914AFC)), 500);
    const int wrapped = advanced % 3000;
    self.vtable = OwnTable();
    Global<volatile int>(NFS_AT(bss_00914AFC)) = wrapped;
    self.pitchOffset = Subtract(wrapped, 1500);
    return this;
}
void AemsEngineSound::Destroy() {
    At<unsigned>(this) = OwnTable();
    Destroy_4f5bc0(this);
}
AemsEngineSound* AemsEngineSound::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0)
        AudioFree(kPool, this);
    return this;
}
AemsEngineSound* AemsEngineSound::Create(unsigned fromBottom) {
    const unsigned flag = fromBottom != 0 ? 1u : 0u;
    const char* const name = Global<const char* volatile>(NFS_AT(data_008EFB30));
    void* const storage = AudioAlloc(kPool, 0x44, name, flag);
    if (storage == nullptr) return nullptr;
    return static_cast<AemsEngineSound*>(storage)->Construct();
}
unsigned AemsEngineSound::TranslateKind(unsigned index) {
    return index == 0 ? 4 : index == 1 ? 7 : 0xffffffffu;
}
unsigned AemsEngineSound::BindRecord(void* record) {
    using Description = void* NFS_THISCALL(void*);
    void* const table = At<void*>(record);
    void* const descriptor = reinterpret_cast<Description*>(At<unsigned>(table, 4))(record);
    const unsigned kind = (At<unsigned>(descriptor) >> 4) & 0xfffu;
    if (kind == 4) At<void*>(this, 0x38) = record;
    else if (kind == 7) At<void*>(this, 0x34) = record;
    return kind;
}
}
