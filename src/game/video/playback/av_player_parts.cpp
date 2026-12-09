#include "game/memory/runtime_memory.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/playback/av_player.h"
#include "game/video/playback/av_player_member_dispatch.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

namespace nfs::audio {
void NFS_THISCALL Advance_7f8286(void* self);
}
namespace nfs::video {
void* NFS_THISCALL Destruct_7f9f29(void* self);
void NFS_THISCALL Destruct_7fa64e(void* self);
void Init_7fbb31();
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

using DeletePart = void NFS_THISCALL(void* self, unsigned flags);
using PartDestructor = void* NFS_THISCALL(void* self);
using StoreAllocator = void(const void* allocator);
using InitializeCodec = void();
using AllocatePart = void*(unsigned size);
using FreePart = void(void* block);
using OtherPartDestructor = int NFS_THISCALL(void* self);

}  // namespace

AvPlayerMemberPart* AvPlayerMemberPart::Delete(unsigned flags) {
    table = AvPlayerMemberTableAddress();
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}

void AvPlayerClock::SetLevel(unsigned value) {
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::audio::Advance_7f8286)(this);
    level = value;
}

void AvPlayerAttachedPart::Release() {
    void* const held = attached;
    if (held != nullptr) {
        Slot<DeletePart>(held, 0x0)(held, 1u);
        attached = nullptr;
    }
}

AvPlayerCodecPart* AvPlayerCodecPart::Construct() {
    table = NFS_AT(
        rdata_008C27E8, __builtin_offsetof(::nfs::copy::Rdata_008C27E8, field_68));
    firstRingHead = reinterpret_cast<unsigned char*>(this) + 0x24;
    firstRingTail = reinterpret_cast<unsigned char*>(this) + 0x24;
    secondRingHead = reinterpret_cast<unsigned char*>(this) + 0x2c;
    secondRingTail = reinterpret_cast<unsigned char*>(this) + 0x2c;
    elapsed = 0.0f;
    frameCount = 1u;
    At<unsigned>(this, 0x8) = 0u;
    At<unsigned>(this, 0xc) = 0u;
    At<unsigned>(this, 0x10) = 0u;
    At<unsigned>(this, 0x14) = 0u;
    At<unsigned>(this, 0x4) = 0u;
    Global<int>(NFS_AT(bss_009BFE20)) = -1;
    NFS_OBJ(bss_009BFE1C) = 0u;
    ::nfs::CodeAt<StoreAllocator>(0x007fbb7cu)(
        reinterpret_cast<const void*>(NFS_AT(data_00909E60)));
    ::nfs::Named<InitializeCodec>(&::nfs::video::Init_7fbb31)();
    return this;
}

void* AvPlayerCodecPart::Create() {
    void* const block = ::nfs::CodeAt<AllocatePart>(0x007f9d33u)(0x38u);
    if (block == nullptr) {
        return nullptr;
    }
    return static_cast<AvPlayerCodecPart*>(block)->Construct();
}

AvPlayerCodecPart* AvPlayerCodecPart::Delete(unsigned flags) {
    ::nfs::Named<PartDestructor>(&::nfs::video::Destruct_7f9f29)(this);
    if ((flags & 1u) != 0) {
        ::nfs::video::MovieReleaseHook<FreePart>()(this);
    }
    return this;
}

void* AvPlayerCodecPart::DeleteSecondary(void* self, unsigned flags) {
    ::nfs::CodeAt<OtherPartDestructor>(0x007fa4f4u)(self);
    if ((flags & 1u) != 0) {
        ::nfs::video::MovieReleaseHook<FreePart>()(self);
    }
    return self;
}

void* AvPlayerCodecPart::DeleteTertiary(void* self, unsigned flags) {
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::video::Destruct_7fa64e)(self);
    if ((flags & 1u) != 0) {
        ::nfs::video::MovieReleaseHook<FreePart>()(self);
    }
    return self;
}

void* NFS_THISCALL Delete_7f41f3(void* self, unsigned flags) {
    return static_cast<AvPlayerMemberPart*>(self)->Delete(flags);
}

constinit const AvPlayerMemberDispatch kAvPlayerMemberDispatch{&Delete_7f41f3};

void NFS_THISCALL SetLevel_7f82bc(void* self, unsigned level) {
    static_cast<AvPlayerClock*>(self)->SetLevel(level);
}
void NFS_THISCALL Release_7f9a97(void* self) {
    static_cast<AvPlayerAttachedPart*>(self)->Release();
}
void* NFS_THISCALL Construct_7f9ed3(void* self) {
    return static_cast<AvPlayerCodecPart*>(self)->Construct();
}
void* Create_7fa07c() {
    return AvPlayerCodecPart::Create();
}
void* NFS_THISCALL Delete_7fa3b4(void* self, unsigned flags) {
    return static_cast<AvPlayerCodecPart*>(self)->Delete(flags);
}
void* NFS_THISCALL Delete_7faa42(void* self, unsigned flags) {
    return AvPlayerCodecPart::DeleteSecondary(self, flags);
}
void* NFS_THISCALL Delete_7faaa2(void* self, unsigned flags) {
    return AvPlayerCodecPart::DeleteTertiary(self, flags);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f41f3, nfs::video::Delete_7f41f3);
NFS_DIAGNOSTIC_CODE(0x007f41f3, nfs::video::Delete_7f41f3);
NFS_BIND_CODE(0x007f82bc, nfs::video::SetLevel_7f82bc);
NFS_DIAGNOSTIC_CODE(0x007f82bc, nfs::video::SetLevel_7f82bc);
NFS_BIND_CODE(0x007f9a97, nfs::video::Release_7f9a97);
NFS_DIAGNOSTIC_CODE(0x007f9a97, nfs::video::Release_7f9a97);
NFS_BIND_CODE(0x007fa07c, nfs::video::Create_7fa07c);
NFS_DIAGNOSTIC_CODE(0x007fa07c, nfs::video::Create_7fa07c);
NFS_BIND_CODE(0x007fa3b4, nfs::video::Delete_7fa3b4);
NFS_DIAGNOSTIC_CODE(0x007fa3b4, nfs::video::Delete_7fa3b4);
NFS_BIND_CODE(0x007faa42, nfs::video::Delete_7faa42);
NFS_DIAGNOSTIC_CODE(0x007faa42, nfs::video::Delete_7faa42);
NFS_BIND_CODE(0x007faaa2, nfs::video::Delete_7faaa2);
NFS_DIAGNOSTIC_CODE(0x007faaa2, nfs::video::Delete_7faaa2);
NFS_BIND_CODE(0x007f9ed3, nfs::video::Construct_7f9ed3);
NFS_DIAGNOSTIC_CODE(0x007f9ed3, nfs::video::Construct_7f9ed3);
