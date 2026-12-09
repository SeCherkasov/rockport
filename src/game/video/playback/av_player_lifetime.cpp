#include "game/video/original_data/legacy_av_player_slot.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/text/localized_text.h"
#include "game/video/playback/av_player.h"
#include "game/video/playback/av_player_member_dispatch.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

namespace nfs::net {
void* Alloc_7f3b06(unsigned size);
}

namespace nfs::video {
void NFS_THISCALL Destroy_7f75f3(void* self);
void* NFS_THISCALL ClearObject_7f5ac3(void* self);
}

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using SlotCall = void NFS_THISCALL(void* self);
using SlotAnswer = unsigned NFS_THISCALL(void* self);
using FreeSized = int(void* block, unsigned size);
using FreePlayer = void(void* block, unsigned size);
using ClearPlayerMember = void* NFS_THISCALL(void* self);
using PlayerDelete = void* NFS_THISCALL(void* self, unsigned flags);

}  // namespace

void AvPlayerInterfaceSet::RestorePureBaseTable() {
    table = NFS_AT(rdata_008C2510);
}

int AvPlayerInterfaceSet::AddReference() {
    ++referenceCount;
    return referenceCount;
}

int AvPlayerInterfaceSet::Release() {
    Slot<SlotCall>(this, 0x6c)(this);
    if (--referenceCount == 0) {
        if (this == NFS_OBJ(legacyAvPlayerSlot, .player)) {
            NFS_OBJ(legacyAvPlayerSlot, .player) = nullptr;
        }
        Slot<PlayerDelete>(this, 0x68)(this, 1u);
    }
    return *static_cast<volatile int*>(&referenceCount);
}

AvPlayerInterfaceSet* AvPlayerInterfaceSet::Construct(const void* interfaces) {
    table = NFS_AT(
        rdata_008C2510, __builtin_offsetof(::nfs::copy::Rdata_008C2510, field_70));
    ::nfs::CopyWords(reinterpret_cast<unsigned char*>(this) + 0x4, interfaces, 4);
    fifthInterface = 0;
    referenceCount = 1;
    void* const first = firstInterface;
    Slot<SlotCall>(first, 0x8)(first);
    void* const third = thirdInterface;
    Slot<SlotCall>(third, 0x4)(third);
    void* const second = secondInterface;
    Slot<SlotCall>(second, 0x4)(second);
    text::LocalizedTextFormatter::SetLookupCallback(reinterpret_cast<void*>(fourthInterface));
    void* const again = thirdInterface;
    fifthInterface = reinterpret_cast<void*>(Slot<SlotAnswer>(again, 0x0)(again));
    return this;
}

void AvPlayerInterfaceSet::Destroy() {
    table = NFS_AT(
        rdata_008C2510, __builtin_offsetof(::nfs::copy::Rdata_008C2510, field_70));
    void* const fifth = fifthInterface;
    Slot<SlotCall>(fifth, 0x8)(fifth);
    void* const second = secondInterface;
    Slot<SlotCall>(second, 0x8)(second);
    void* const third = thirdInterface;
    Slot<SlotCall>(third, 0x8)(third);
    void* const first = firstInterface;
    Slot<SlotCall>(first, 0xc)(first);
    table = NFS_AT(rdata_008C2510);
}

AvPlayerInterfaceSet* AvPlayerInterfaceSet::RestoreTable(unsigned tableAddress) {
    if (tableAddress == 0x008c2510u) {
        table = NFS_AT(rdata_008C2510);
    } else {
        table = NFS_AT(rdata_008C2588, 0x68);
    }
    return this;
}

AvPlayerInterfaceSet* AvPlayerInterfaceSet::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1u) != 0) {
        ::nfs::CodeAt<FreeSized>(0x007f4093u)(this, 0x1cu);
    }
    return this;
}

GlobalAvPlayer* GlobalAvPlayer::Construct(void* interfaces) {
    AvPlayerInterfaceSet::Construct(interfaces);
    table = NFS_AT(
        rdata_008C2664, __builtin_offsetof(::nfs::copy::Rdata_008C2664, field_0C));
    ::nfs::Named<ClearPlayerMember>(&::nfs::video::ClearObject_7f5ac3)(
        reinterpret_cast<unsigned char*>(this) + 0x1c);
    return this;
}

void GlobalAvPlayer::Destroy() {
    table = NFS_AT(
        rdata_008C2664, __builtin_offsetof(::nfs::copy::Rdata_008C2664, field_0C));
    *reinterpret_cast<unsigned*>(embeddedPart) = AvPlayerMemberTableAddress();
    AvPlayerInterfaceSet::Destroy();
}

GlobalAvPlayer* GlobalAvPlayer::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1u) != 0) {
        ::nfs::CodeAt<FreePlayer>(0x007f4093u)(this, 0x84u);
    }
    return this;
}

unsigned GlobalAvPlayer::ResetPart() {
    const unsigned base = reinterpret_cast<unsigned>(this);
    const unsigned part = base + 0x1cu;
    ::nfs::FillWords(reinterpret_cast<void*>(part), 0u, 0x1au);
    return part != 0u ? base + 0x20u : 0u;
}

void* NFS_THISCALL Construct_7f7232(void* self, const void* words) {
    return static_cast<AvPlayerInterfaceSet*>(self)->Construct(words);
}
void NFS_THISCALL Destroy_7f71d0(void* self) {
    static_cast<AvPlayerInterfaceSet*>(self)->Destroy();
}
void* NFS_THISCALL ResetVtable_7f7293(void* self) {
    return static_cast<AvPlayerInterfaceSet*>(self)->RestoreTable(0x008c2510u);
}
void* NFS_THISCALL ResetVtable_7f72be(void* self) {
    return static_cast<AvPlayerInterfaceSet*>(self)->RestoreTable(0x008c25f0u);
}
void* NFS_THISCALL Delete_7f729c(void* self, unsigned flags) {
    return static_cast<AvPlayerInterfaceSet*>(self)->Delete(flags);
}
void NFS_THISCALL BaseTable_7f7159(void* self) {
    static_cast<AvPlayerInterfaceSet*>(self)->RestorePureBaseTable();
}
int NFS_THISCALL AddRef_7f7201(void* self) {
    return static_cast<AvPlayerInterfaceSet*>(self)->AddReference();
}
int NFS_THISCALL Release_7f7208(void* self) {
    return static_cast<AvPlayerInterfaceSet*>(self)->Release();
}
unsigned NFS_THISCALL ResetPart_7f76f9(void* self, unsigned) {
    return static_cast<GlobalAvPlayer*>(self)->ResetPart();
}
void* NFS_THISCALL Construct_7f7654(void* self, void* interfaces) {
    return static_cast<GlobalAvPlayer*>(self)->Construct(interfaces);
}
void NFS_THISCALL Destroy_7f75f3(void* self) {
    static_cast<GlobalAvPlayer*>(self)->Destroy();
}
void* NFS_THISCALL Delete_7f772a(void* self, unsigned flags) {
    return static_cast<GlobalAvPlayer*>(self)->Delete(flags);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f71d0, nfs::video::Destroy_7f71d0);
NFS_DIAGNOSTIC_CODE(0x007f71d0, nfs::video::Destroy_7f71d0);
NFS_BIND_CODE(0x007f7232, nfs::video::Construct_7f7232);
NFS_DIAGNOSTIC_CODE(0x007f7232, nfs::video::Construct_7f7232);
NFS_BIND_CODE(0x007f7293, nfs::video::ResetVtable_7f7293);
NFS_DIAGNOSTIC_CODE(0x007f7293, nfs::video::ResetVtable_7f7293);
NFS_BIND_CODE(0x007f72be, nfs::video::ResetVtable_7f72be);
NFS_DIAGNOSTIC_CODE(0x007f72be, nfs::video::ResetVtable_7f72be);
NFS_BIND_CODE(0x007f729c, nfs::video::Delete_7f729c);
NFS_DIAGNOSTIC_CODE(0x007f729c, nfs::video::Delete_7f729c);
NFS_BIND_CODE(0x007f7159, nfs::video::BaseTable_7f7159);
NFS_DIAGNOSTIC_CODE(0x007f7159, nfs::video::BaseTable_7f7159);
NFS_BIND_CODE(0x007f728c, nfs::video::BaseTable_7f7159);
NFS_DIAGNOSTIC_CODE(0x007f728c, nfs::video::BaseTable_7f7159);
NFS_BIND_CODE(0x007f7201, nfs::video::AddRef_7f7201);
NFS_DIAGNOSTIC_CODE(0x007f7201, nfs::video::AddRef_7f7201);
NFS_BIND_CODE(0x007f7208, nfs::video::Release_7f7208);
NFS_DIAGNOSTIC_CODE(0x007f7208, nfs::video::Release_7f7208);
NFS_BIND_CODE(0x007f76f9, nfs::video::ResetPart_7f76f9);
NFS_DIAGNOSTIC_CODE(0x007f76f9, nfs::video::ResetPart_7f76f9);
NFS_BIND_CODE(0x007f7654, nfs::video::Construct_7f7654);
NFS_DIAGNOSTIC_CODE(0x007f7654, nfs::video::Construct_7f7654);
NFS_BIND_CODE(0x007f75f3, nfs::video::Destroy_7f75f3);
NFS_DIAGNOSTIC_CODE(0x007f75f3, nfs::video::Destroy_7f75f3);
NFS_BIND_CODE(0x007f772a, nfs::video::Delete_7f772a);
NFS_DIAGNOSTIC_CODE(0x007f772a, nfs::video::Delete_7f772a);
NFS_BIND_CODE(0x007f75dd, nfs::net::Alloc_7f3b06);
NFS_DIAGNOSTIC_CODE(0x007f75dd, nfs::net::Alloc_7f3b06);
