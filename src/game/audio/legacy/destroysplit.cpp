#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/original_data/location.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895868.h"
#include "game/anim/legacy/class_008958b8.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "game/audio/legacy/sound_audioeventparams.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
void ReleaseItems_48f6d0(void* record);
}  // namespace nfs::anim
namespace nfs::sweep39 {
void SignatureCodesToReaders_49dc20(void* signature);
}  // namespace nfs::sweep39



namespace nfs::audio {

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

}  // namespace

using Remove4922f0ReleaseFn = void(void* block, unsigned bytes);

// Shared one-word manager packet, still used by the unrelated destructors.
using Destroy4a11d0ReleaseFn = void NFS_THISCALL(void* manager, void* item);

// 0x004A1390 and 0x004A19C0, 103 bytes each. Destructors that differ only in
// their own vtable (0x00895F80, 0x00895F30): each of the words +0x14 and
// +0x1C that is set goes to slot +0x18 of the manager at 0x009117F4 (thiscall,
// one word); ends on base vtable 0x00895520. Thiscall, `ret`.
template <auto Vtable>
[[gnu::always_inline]] inline void DestroyPair_4a1390(void* self) {
    At<unsigned>(self, 0x0) = Vtable.Address();
    if (void* const first = At<void*>(self, 0x14); first != nullptr) {
        void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
        Slot<Destroy4a11d0ReleaseFn>(manager, 0x18)(manager, first);
    }
    if (void* const second = At<void*>(self, 0x1c); second != nullptr) {
        void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
        Slot<Destroy4a11d0ReleaseFn>(manager, 0x18)(manager, second);
    }
    At<unsigned>(self, 0x0) = NFS_AT(animationChannelDispatch);
}

void NFS_THISCALL Destroy_4a1390(void* self) {
    DestroyPair_4a1390<NFS_COPY_LOCATION(rdata_00895F80)>(self);
}

void NFS_THISCALL Destroy_4a19c0(void* self) {
    DestroyPair_4a1390<NFS_COPY_LOCATION(rdata_00895F30)>(self);
}

// 0x004A3060, 121 bytes. Splits a packed block into its parts: the first
// out word gets self + 0x12, the second that plus 12 bytes per channel (the
// byte +0x6), the third the start of the tail, and the fourth what 0x00494B10
// (thiscall, no words; the end of the block) answers. The tail offset uses
// the word +0x4 split by 1 << byte +0x10 into whole groups and a signed
// remainder. Thiscall, `ret 0x10`.
using Split4a3060EndFn = unsigned char* NFS_THISCALL(void* block);

void NFS_THISCALL Split_4a3060(void* self, unsigned char** header,
                               unsigned char** channels,
                               unsigned char** tail, unsigned char** end) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    *header = base + 0x12;
    *channels = base + 0x12 + At<unsigned char>(self, 0x6) * 12u;
    const unsigned group = 1u << At<unsigned char>(self, 0x10);
    const unsigned count = At<unsigned short>(self, 0x4);
    const unsigned width = At<unsigned char>(self, 0x6);
    const unsigned whole = count / group;
    const int rest = static_cast<int>(count % group);
    unsigned char* position =
        base + (((group + 1u) * width * 3u + 1u) & ~1u) * whole +
        width * 12u + 0x12;
    if (rest > 0) {
        const unsigned extra =
            (static_cast<unsigned>(rest) + 1u) * At<unsigned char>(self, 0x6);
        position += extra * 3u;
    }
    *tail = position;
    *end = ::nfs::CodeAt<Split4a3060EndFn>(0x00494b10u)(self);
}

// 0x004A3110 and 0x004A3810, 117 bytes each. Destructors that differ only in
// their own vtable (0x008957C8, 0x00895818): when the word +0x18 is set, the
// words +0x14, +0x20 and +0x2C go to slot +0x18 of the manager at 0x009117F4
// (thiscall, one word) unchecked; ends on base vtable 0x00895520. Thiscall,
// `ret`.
template <auto Vtable>
[[gnu::always_inline]] inline void DestroyTriple_4a3110(void* self) {
    At<unsigned>(self, 0x0) = Vtable.Address();
    if (At<void*>(self, 0x18) != nullptr) {
        void* manager = ::nfs::anim::CurrentAnimationChannelManager();
        Slot<Destroy4a11d0ReleaseFn>(manager, 0x18)(
            manager, At<void*>(self, 0x14));
        manager = ::nfs::anim::CurrentAnimationChannelManager();
        Slot<Destroy4a11d0ReleaseFn>(manager, 0x18)(
            manager, At<void*>(self, 0x20));
        manager = ::nfs::anim::CurrentAnimationChannelManager();
        Slot<Destroy4a11d0ReleaseFn>(manager, 0x18)(
            manager, At<void*>(self, 0x2c));
    }
    At<unsigned>(self, 0x0) = NFS_AT(animationChannelDispatch);
}

void NFS_THISCALL Destroy_4a3110(void* self) {
    DestroyTriple_4a3110<NFS_COPY_LOCATION(animationKind15Dispatch)>(self);
}

void NFS_THISCALL Destroy_4a3810(void* self) {
    DestroyTriple_4a3110<NFS_COPY_LOCATION(animationKind14Dispatch)>(self);
}

// 0x004A4250, 109 bytes. Unless the word +0x14 is already set, splits the
// block at +0xC by 0x004A3060 into a local header, +0x14, +0x28 and +0x2C,
// stores the group stride ((1 << byte +0x10) + 1) * channels * 3 rounded up
// to even at +0x18, and when there are channels (byte +0x6) takes channels
// * 16 bytes from slot +0x14 of the manager at 0x009117F4 (thiscall, one
// word) into +0x20 and +0x24 and the header into +0x10. Thiscall, `ret`.
using Open4a4250AllocFn = void* NFS_THISCALL(void* manager, unsigned bytes);
using Open4a4250SplitFn = decltype(Split_4a3060);

void NFS_THISCALL Open_4a4250(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_00895868*>(self);
    if (At<void*>(self, 0x14) != nullptr) {
        return;
    }
    void* const block = obj->field_c;
    unsigned char* header;
    ::nfs::Named<Open4a4250SplitFn>(&::nfs::audio::Split_4a3060)(
        block, &header, &obj->field_14,
        &obj->field_28, &obj->field_2c);
    const unsigned group = 1u << At<unsigned char>(block, 0x10);
    At<unsigned>(self, 0x18) =
        ((group + 1u) * At<unsigned char>(block, 0x6) * 3u + 1u) & ~1u;
    const unsigned char channels = At<unsigned char>(block, 0x6);
    if (channels == 0) {
        return;
    }
    void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
    void* const memory = Slot<Open4a4250AllocFn>(manager, 0x14)(
        manager, static_cast<unsigned>(channels) << 4);
    At<void*>(self, 0x20) = memory;
    At<void*>(self, 0x24) = memory;
    obj->field_10 = header;
}

// 0x004A5740, 116 bytes. The 0x004A3060 split for the second block kind,
// with 16 bytes per channel instead of 12, and the end from 0x00497000
// (thiscall, no words). Thiscall, `ret 0x10`.
void NFS_THISCALL Split_4a5740(void* self, unsigned char** header,
                               unsigned char** channels,
                               unsigned char** tail, unsigned char** end) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    *header = base + 0x12;
    *channels = base + 0x12 + At<unsigned char>(self, 0x6) * 16u;
    const unsigned group = 1u << At<unsigned char>(self, 0x10);
    const unsigned count = At<unsigned short>(self, 0x4);
    const unsigned width = At<unsigned char>(self, 0x6);
    const unsigned whole = count / group;
    const int rest = static_cast<int>(count % group);
    unsigned char* position =
        base + (((group + 1u) * width * 3u + 1u) & ~1u) * whole +
        width * 16u + 0x12;
    if (rest > 0) {
        const unsigned extra =
            (static_cast<unsigned>(rest) + 1u) * At<unsigned char>(self, 0x6);
        position += extra * 3u;
    }
    *tail = position;
    *end = ::nfs::CodeAt<Split4a3060EndFn>(0x00497000u)(self);
}

// 0x004A57F0, 180 bytes. The 0x004A4250 opening for the second block kind,
// done unconditionally: splits by 0x004A5740 into a local header, +0x14,
// +0x34 and +0x38, stores the group stride at +0x18, and when there are
// channels takes channels * 64 bytes from the manager's slot +0x14: +0x10 the
// start, +0x20 and +0x24 after 32 bytes per channel, +0x2C and +0x30 after 16
// more. Each channel's 16-byte header record is then unpacked by 0x00496CC0
// (thiscall on the record, `ret 0x4`) into its 32-byte slot. Thiscall, `ret`.
using Open4a57f0UnpackFn = void NFS_THISCALL(void* record, void* out);

void NFS_THISCALL Open_4a57f0(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_008958B8*>(self);
    void* const block = obj->field_c;
    unsigned char* header;
    ::nfs::Named<Open4a4250SplitFn>(&::nfs::audio::Split_4a5740)(
        block, &header, &obj->field_14,
        &obj->field_34, &obj->field_38);
    const unsigned group = 1u << At<unsigned char>(block, 0x10);
    At<unsigned>(self, 0x18) =
        ((group + 1u) * At<unsigned char>(block, 0x6) * 3u + 1u) & ~1u;
    const unsigned char channels = At<unsigned char>(block, 0x6);
    if (channels == 0) {
        return;
    }
    const unsigned wide = static_cast<unsigned>(channels) << 5;
    const unsigned narrow = static_cast<unsigned>(channels) << 4;
    void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
    unsigned char* const memory = static_cast<unsigned char*>(
        Slot<Open4a4250AllocFn>(manager, 0x14)(manager, wide + narrow * 2u));
    At<unsigned char*>(self, 0x10) = memory;
    At<unsigned char*>(self, 0x2c) = memory + wide + narrow;
    At<unsigned char*>(self, 0x30) = memory + wide + narrow;
    At<unsigned char*>(self, 0x20) = memory + wide;
    At<unsigned char*>(self, 0x24) = memory + wide;
    for (int index = 0; index < static_cast<int>(At<unsigned char>(block, 0x6));
         ++index) {
        ::nfs::CodeAt<Open4a57f0UnpackFn>(0x00496cc0u)(
            header, At<unsigned char*>(self, 0x10) +
                        static_cast<unsigned>(index) * 0x20u);
        header += 0x10;
    }
}

// Drops one user of a shared scratch buffer: the count word goes down
// unconditionally, and when a buffer is held and no user is left, it is
// released with its size word through 0x008EE4D4 and the pointer cleared.
[[gnu::always_inline]] inline void DropShared_4a67c0(anim::AnimationScratchBuffer& scratch) {
    const int users = scratch.users - 1;
    scratch.users = users;
    void* const buffer = scratch.memory;
    if (buffer != nullptr && users <= 0) {
        ::nfs::anim::ReadAnimationReleaser<Remove4922f0ReleaseFn>()(buffer, scratch.bytes);
        scratch.memory = nullptr;
    }
}

// 0x004A67C0, 279 bytes. Destructor: puts vtable 0x00895B20; the words
// +0x18, +0x1C, +0x20 and +0x24 that are set go to slot +0x2C of the manager
// at 0x009117F4; when +0x2C is set, drops a user of the scratch buffer
// 0x00911800 (size 0x00911804, users 0x00911808); then +0xC, +0x10, +0x14
// and +0x7C that are set go to the manager's slot +0x18; ends on base vtable
// 0x00895520. Thiscall, `ret`.
void NFS_THISCALL Destroy_4a67c0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(animationKind08Dispatch);
    for (unsigned offset = 0x18; offset <= 0x24; offset += 4) {
        if (void* const item = At<void*>(self, offset); item != nullptr) {
            void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
            Slot<Destroy4a11d0ReleaseFn>(manager, 0x2c)(manager, item);
        }
    }
    if (At<void*>(self, 0x2c) != nullptr) {
        DropShared_4a67c0(anim::AnimationScratchBuffers()[0]);
    }
    const auto release = [self](unsigned offset) {
        if (void* const item = At<void*>(self, offset); item != nullptr) {
            void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
            Slot<Destroy4a11d0ReleaseFn>(manager, 0x18)(manager, item);
        }
    };
    release(0xc);
    release(0x10);
    release(0x14);
    release(0x7c);
    At<unsigned>(self, 0x0) = NFS_AT(animationChannelDispatch);
}

// 0x004A7B60, 146 bytes. Destructor: puts vtable 0x00895C00; when +0x1C is
// set, drops a user of the scratch buffer 0x0091180C (size 0x00911810, users
// 0x00911814); +0xC, when set, goes to slot +0x18 of the manager at
// 0x009117F4; ends on base vtable 0x00895520. Thiscall, `ret`.
void NFS_THISCALL Destroy_4a7b60(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(cyclicPosePairDispatch);
    if (At<void*>(self, 0x1c) != nullptr) {
        DropShared_4a67c0(anim::AnimationScratchBuffers()[1]);
    }
    if (void* const item = At<void*>(self, 0xc); item != nullptr) {
        void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
        Slot<Destroy4a11d0ReleaseFn>(manager, 0x18)(manager, item);
    }
    At<unsigned>(self, 0x0) = NFS_AT(animationChannelDispatch);
}

// 0x004AA6D0, 112 bytes (slot 28 of vtable 0x00895528). Reads the record's
// kind word through 0x0048D4D0 (thiscall on the record, the out word; the
// word comes back by pointer) and fixes the record up by kind, each by a
// cdecl call on one word: 0 by 0x0049DC20, 15 by 0x0048F6D0, 22 by
// 0x004A85C0, 23 by 0x004A07C0 on the record less 0x18, 25 by 0x004A8700 on
// the record less 0x10; every other kind is left alone. The original keeps
// the word in its own argument slot. Stdcall, `ret 0x4`.
using Fix4aa6d0KindFn = unsigned short* NFS_THISCALL(void* record, void* out);
using Fix4aa6d0ByKindFn = void(void* record);

void NFS_STDCALL FixUp_4aa6d0(void* record) {
    unsigned short word;
    const unsigned kind =
        *::nfs::CodeAt<Fix4aa6d0KindFn>(0x0048d4d0u)(record, &word);
    unsigned char* const bytes = static_cast<unsigned char*>(record);
    switch (kind) {
    case 0:
        ::nfs::Named<Fix4aa6d0ByKindFn>(&::nfs::sweep39::SignatureCodesToReaders_49dc20)(record);
        break;
    case 15:
        ::nfs::Named<Fix4aa6d0ByKindFn>(&::nfs::anim::ReleaseItems_48f6d0)(record);
        break;
    case 22:
        ::nfs::CodeAt<Fix4aa6d0ByKindFn>(0x004a85c0u)(record);
        break;
    case 23:
        ::nfs::CodeAt<Fix4aa6d0ByKindFn>(0x004a07c0u)(bytes - 0x18);
        break;
    case 25:
        ::nfs::CodeAt<Fix4aa6d0ByKindFn>(0x004a8700u)(bytes - 0x10);
        break;
    default:
        break;
    }
}

// 0x004AAEE0, 103 bytes. Sound::AudioEventParams copy constructor: words
// +0x0, +0x10, +0x20, +0x30, +0x40 and +0x44 are moved as words, the pairs
// +0x4/+0x8, +0x14/+0x18 and +0x24/+0x28 pass through the coprocessor
// (fld/fstp), and the RefSpec at +0x34 is copied by 0x00452950 (thiscall,
// `ret 0x4`). Answers this. Thiscall, `ret 0x4`.

[[gnu::always_inline]] inline void CopyPair_4aaee0(void* to, const void* from,
                                                   unsigned offset) {
    void* const source = const_cast<void*>(from);
    const volatile float first = At<float>(source, offset);
    const volatile float second = At<float>(source, offset + 4u);
    At<float>(to, offset) = first;
    At<float>(to, offset + 4u) = second;
}

void* NFS_THISCALL CopyParams_4aaee0(void* self, const void* from) {
    auto* const audioeventparams = static_cast<Sound_AudioEventParams*>(self);
    void* const source = const_cast<void*>(from);
    audioeventparams->field_0 = At<unsigned>(source, 0x0);
    CopyPair_4aaee0(self, from, 0x4);
    audioeventparams->field_10 = At<unsigned>(source, 0x10);
    CopyPair_4aaee0(self, from, 0x14);
    audioeventparams->field_20 = At<unsigned>(source, 0x20);
    CopyPair_4aaee0(self, from, 0x24);
    audioeventparams->field_30 = At<unsigned>(source, 0x30);
    reinterpret_cast<::nfs::attrib::CollectionRef*>(
        static_cast<unsigned char*>(self) + 0x34)->CopyFrom(
            reinterpret_cast<const ::nfs::attrib::CollectionRef*>(
                static_cast<const unsigned char*>(from) + 0x34));
    audioeventparams->field_40 = At<unsigned>(source, 0x40);
    audioeventparams->field_44 = At<unsigned>(source, 0x44);
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a1390, nfs::audio::Destroy_4a1390);
NFS_DIAGNOSTIC_CODE(0x004a1390, nfs::audio::Destroy_4a1390);
NFS_BIND_CODE(0x004a19c0, nfs::audio::Destroy_4a19c0);
NFS_DIAGNOSTIC_CODE(0x004a19c0, nfs::audio::Destroy_4a19c0);
NFS_BIND_CODE(0x004a3060, nfs::audio::Split_4a3060);
NFS_DIAGNOSTIC_CODE(0x004a3060, nfs::audio::Split_4a3060);
NFS_BIND_CODE(0x004a3110, nfs::audio::Destroy_4a3110);
NFS_DIAGNOSTIC_CODE(0x004a3110, nfs::audio::Destroy_4a3110);
NFS_BIND_CODE(0x004a3810, nfs::audio::Destroy_4a3810);
NFS_DIAGNOSTIC_CODE(0x004a3810, nfs::audio::Destroy_4a3810);
NFS_BIND_CODE(0x004a4250, nfs::audio::Open_4a4250);
NFS_DIAGNOSTIC_CODE(0x004a4250, nfs::audio::Open_4a4250);
NFS_BIND_CODE(0x004a5740, nfs::audio::Split_4a5740);
NFS_DIAGNOSTIC_CODE(0x004a5740, nfs::audio::Split_4a5740);
NFS_BIND_CODE(0x004a57f0, nfs::audio::Open_4a57f0);
NFS_DIAGNOSTIC_CODE(0x004a57f0, nfs::audio::Open_4a57f0);
NFS_BIND_CODE(0x004a67c0, nfs::audio::Destroy_4a67c0);
NFS_DIAGNOSTIC_CODE(0x004a67c0, nfs::audio::Destroy_4a67c0);
NFS_BIND_CODE(0x004a7b60, nfs::audio::Destroy_4a7b60);
NFS_DIAGNOSTIC_CODE(0x004a7b60, nfs::audio::Destroy_4a7b60);
NFS_BIND_CODE(0x004aa6d0, nfs::audio::FixUp_4aa6d0);
NFS_DIAGNOSTIC_CODE(0x004aa6d0, nfs::audio::FixUp_4aa6d0);
NFS_BIND_CODE(0x004aaee0, nfs::audio::CopyParams_4aaee0);
NFS_DIAGNOSTIC_CODE(0x004aaee0, nfs::audio::CopyParams_4aaee0);
