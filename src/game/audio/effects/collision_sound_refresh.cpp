#include "game/audio/state/audio_resource_labels.h"
#include "game/audio/legacy/sfxobj_collision.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 {
void* NFS_THISCALL UCrc32_UCrc32(void* self, const char* text);
}
namespace nfs::message {
void* NFS_THISCALL MAudioReflection_MAudioReflection(
    void* self, unsigned level, unsigned zero, unsigned char flag);
}
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using RefreshOwnerFn = void NFS_THISCALL(void* self);
using CrcFn = void* NFS_THISCALL(void* self, const char* name);
using ReflectionFn = void* NFS_THISCALL(
    void* self, unsigned level, unsigned zero, unsigned char flag);
using DeliverFn = void NFS_THISCALL(void* self);

}  // namespace

void SFXObj_Collision::ClearReflectionLevels() {
    At<unsigned>(field_c, 0x0) = 0;
    At<unsigned>(field_c, 0x4) = 0;
    At<unsigned>(field_c, 0x8) = 0;
}

void SFXObj_Collision::AnnounceReflection(void* record) {
    unsigned crc;
    unsigned message[7];
    ::nfs::Named<CrcFn>(&::nfs::sweep06::UCrc32_UCrc32)(
        &crc, FrontBarrierImpactEvent());
    // The record is held across the CRC callback; its level is read afterward.
    const unsigned level = At<unsigned>(record, 0x50);
    void* const built = ::nfs::Named<ReflectionFn>(
        &::nfs::message::MAudioReflection_MAudioReflection)(message, level, 0u, 0);
    At<unsigned>(built, 0x4) = crc;
    ::nfs::Named<DeliverFn>(&::nfs::frontend::Hermes_Message_Deliver)(built);
}

void SFXObj_Collision::UpdateCollisionReflection() {
    if (field_54 != 0 && At<unsigned>(this, 0x38) == 0) {
        const unsigned flags = At<unsigned>(field_2c, 0xec);
        if ((flags & 0x8u) != 0) {
            At<unsigned>(field_c, 0x0) = 0x7fff;
        } else if ((flags & 0x2u) != 0) {
            At<unsigned>(field_c, 0x8) = 0x7fff;
        } else if ((flags & 0x10u) != 0) {
            At<unsigned>(field_c, 0x4) = 0x7fff;
            AnnounceReflection(field_2c);
        }
        At<int>(field_c, 0x10) = At<int>(field_2c, 0xd4) * 0xff;
    }

    void* const record = field_2c;
    const unsigned flags = At<unsigned>(record, 0xec);
    if ((flags & 0x1u) != 0 && (flags & 0x10u) != 0 &&
        (flags & 0x4u) != 0 && At<unsigned>(this, 0x38) != 0) {
        AnnounceReflection(record);
    }
}

void SFXObj_Collision::PublishCollisionPosition() {
    void* const source = field_2c;
    unsigned word;
    __builtin_memcpy(&word, &At<float>(source, 0xa0), sizeof word);
    volatile float second = At<float>(source, 0xa4);
    volatile float third = At<float>(source, 0xa8);
    ::nfs::StoreWord<unsigned>(this, 0x70, word);
    field_74 = second;
    field_78 = third;
}

// 0x004DD330: thiscall, one ignored stack word, RET4.
void NFS_THISCALL SFXObj_Collision::Refresh(float) {
    ClearReflectionLevels();
    if (At<unsigned char>(field_28, 0x38) == 0) {
        return;
    }
    void* const zone = field_30;
    if (zone != nullptr && At<unsigned char>(zone, 0x20) == 0) {
        void* const owner = field_28;
        auto* refresh = At<RefreshOwnerFn*>(*static_cast<void**>(owner), 0x1c);
        refresh(owner);
        return;
    }
    UpdateCollisionReflection();
    PublishCollisionPosition();
}

// Keep the address binding on an ordinary function, not a member pointer.
void NFS_THISCALL RefreshCollisionSound(SFXObj_Collision* self, float unused) {
    self->Refresh(unused);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004dd330, nfs::audio::RefreshCollisionSound);
NFS_DIAGNOSTIC_CODE(0x004dd330, nfs::audio::RefreshCollisionSound);
