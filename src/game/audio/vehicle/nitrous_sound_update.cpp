#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_nitrous.h"
namespace nfs::audio {
void NitrousSound::UpdateState() { UpdateNitrousState(*this); }
void NitrousSound::UpdateVoiceParameters() { UpdateNitrousVoiceParameters(*this); }
}
#else
#include "game/sim/cinematic_storage.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/carsfx_nitrous.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::audio {
int NFS_THISCALL Guarded_83179c(void*, void*);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void ReadClaims(void* inner, volatile int& claims) {
    MessageBankNodeLists::ReadReferenceCount(inner, &claims);
}
void Publish(void* node) {
    void* const inner = Field<void*>(node);
    if (inner != nullptr)
        Guarded_83179c(inner, reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) + 4));
}
}
void NitrousSound::UpdateState() {
    auto* const fields = static_cast<volatile NitrousSound*>(this);
    if (fields->outputMode != 2 || fields->enabled == 0) return;
    str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008991A4)));
    const int current = fields->state;
    if (current == 0) {
        void* const record = fields->eligibleCar;
        void* const carState = Field<void*>(record, 0x34);
        if (Field<int>(carState, 0x1d4) != 0) {
            fields->state = 1;
            const unsigned kind = Field<unsigned>(record, 0xcc);
            BeginEffect(kind);
            fade.Initialize(0, 0x3f800000, 0x190, 0);
        }
    } else if (current == 1) {
        void* const record = fields->eligibleCar;
        void* const carState = Field<void*>(record, 0x34);
        if (Field<int>(carState, 0x1d4) == 0) {
            if (fields->effectVoice != nullptr) StopEffect();
            const unsigned from = Field<unsigned>(this, 0x58);
            fade.Initialize(from, 0, 0x3e8, 0);
            fields->state = 0;
        }
    }
    void* const carState = Field<void*>(fields->car, 0x34);
    if (Field<unsigned char>(carState, 0xb0) != 0 && fields->engineVoice == nullptr)
        CreateEngineVoice();
}
void NitrousSound::UpdateVoiceParameters() {
    auto* const fields = static_cast<volatile NitrousSound*>(this);
    // Both native claims calls borrow the same local output cell.
    volatile int claims;
    if (fields->effectVoice != nullptr) {
        if (*reinterpret_cast<volatile int*>(::nfs::sim::CinematicDirectorAddress()) != 0) {
            Field<unsigned>(fields->levels, 4) = 0;
            Field<unsigned>(fields->levels, 8) = 0;
        }
        void* const node = fields->effectVoice;
        void* const inner = Field<void*>(node);
        claims = 0;
        if (inner != nullptr) ReadClaims(inner, claims);
        if (inner == nullptr || claims <= 1) {
            void* const current = fields->effectVoice;
            if (current != nullptr) ReleaseNode(current);
            fields->effectVoice = nullptr;
        } else {
            void* packed = fields->packedParameters;
            int value = packed != nullptr ? (Field<unsigned>(packed) >> 16) & 0x7fff : 0;
            Field<int>(fields->effectVoice, 8) = Clamp(value, 0x7fff);
            packed = fields->packedParameters;
            value = GatedLowHalf(packed);
            Field<int>(fields->effectVoice, 0xc) = Clamp(value, 0xffff);
            packed = fields->packedParameters;
            value = packed != nullptr ? CodeAt<int(int)>(0x004ea620u)(
                (Field<unsigned>(packed, 4) >> 16) & 0xffff) : 0;
            Field<int>(fields->effectVoice, 0x14) = Clamp(value, 0x4000);
            packed = fields->packedParameters;
            value = packed != nullptr ? Field<unsigned>(packed, 8) & 0x7fff : 0;
            Field<int>(fields->effectVoice, 0x18) = Clamp(value, 0x61a8);
            Publish(fields->effectVoice);
        }
    }
    void* const node = fields->engineVoice;
    if (node == nullptr) return;
    void* const inner = Field<void*>(node);
    claims = 0;
    if (inner != nullptr) ReadClaims(inner, claims);
    if (inner == nullptr || claims <= 1) {
        void* const current = fields->engineVoice;
        if (current != nullptr) ReleaseNode(current);
        fields->engineVoice = nullptr;
        return;
    }
    void* packed = fields->packedParameters;
    int value = packed != nullptr ? Field<unsigned>(packed, 4) & 0x7fff : 0;
    Field<int>(fields->engineVoice, 4) = Clamp(value, 0x7fff);
    packed = fields->packedParameters;
    value = GatedLowHalf(packed);
    Field<int>(fields->engineVoice, 8) = Clamp(value, 0xffff);
    Field<unsigned>(fields->engineVoice, 0x10) = 0x1000;
    Publish(fields->engineVoice);
}
}  // namespace nfs::audio

#endif
