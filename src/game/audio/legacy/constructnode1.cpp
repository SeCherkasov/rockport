#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/math/vectors/vector_constants.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/speech/speech_target_state.h"
#include "game/nis/eaxcop.h"
#include "game/audio/legacy/class_008b2598.h"
#include "game/audio/speech/speech_speechflow.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"


// ConstructNode1, ConstructNode4, Dispatch, Forget and others, zSpeech.obj.

namespace nfs::sweep03 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
// ---------------------------------------------------------------------------
// POD constructors that share one vtable-const/global-triad idiom: fields
// 0x1c/0x20/0x24 are copied from the same three globals in every one of them.

void CopyGlobalTriad(void* self) {
    At<unsigned>(self, 0x1C) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(self, 0x20) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(self, 0x24) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
}

}  // namespace

// 0x00700370: one base sub-object, then the derived vtable overwrites it --
// the classic inlined-ctor-chain shape.
void* NFS_THISCALL ConstructNode1(void* self, void* a1) {
    auto* const obj = static_cast<::nfs::audio::SpeechTargetState*>(self);
    At<void*>(self, 0xC) = a1;
    At<unsigned>(self, 0) = NFS_AT(rdata_008B1D98);
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    CopyGlobalTriad(self);
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2C) = 0;
    At<unsigned>(self, 0x30) = 0x3f800000u;
    obj->unk_34 = 0;
    obj->hasTarget = 0;
    obj->targetUpdated = 0;
    At<unsigned>(self, 0) = NFS_AT(rdata_008B1D98, 0x80);
    return self;
}

}  // namespace nfs::sweep03

namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using AnswerFn = unsigned NFS_THISCALL(void* self);
using TakeFn = void NFS_THISCALL(void* self, unsigned value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x007003E0, 92 bytes. thiscall, `ret 0x4`; slot 232 of 0x008B1D98 (137
// of the merged listing at 0x008B21EC). The other object's slots +0x34,
// +0x38 and +0x30 are read first; our +0x0C, +0x14 and +0x18 then go to
// its slots +0x44, +0x3C and +0x40, and what was read comes back to +0x14,
// +0x18 and +0x0C.
void NFS_THISCALL Swap_7003e0(void* self, void* other) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    const unsigned second = Slot<AnswerFn>(other, 0x34)(other);
    const unsigned third = Slot<AnswerFn>(other, 0x38)(other);
    const unsigned first = Slot<AnswerFn>(other, 0x30)(other);
    Slot<TakeFn>(other, 0x44)(other, cop->field_c);
    Slot<TakeFn>(other, 0x3c)(other, cop->field_14);
    Slot<TakeFn>(other, 0x40)(other, cop->field_18);
    cop->field_14 = second;
    cop->field_18 = third;
    cop->field_c = first;
}

}  // namespace nfs::audio

namespace nfs::sweep03 {

// 0x00700470: same field block, no vtable write of its own.
void NFS_THISCALL ResetNodeFields(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    cop->field_3c = 0;
    cop->field_3d = 0;
    At<unsigned>(self, 0x40) = 0x3f800000u;
    cop->field_44 = 0;
    cop->field_48 = 0;
    cop->field_4c = 0;
    cop->field_50 = 0;
    cop->field_54 = 0;
    cop->field_58 = 0;
    cop->field_5c = 0;
    cop->field_35 = 0;
    cop->field_34 = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x2C) = 0;
    CopyGlobalTriad(self);
    At<unsigned>(self, 0x28) = 0;
    cop->field_36 = 0;
}

}  // namespace nfs::sweep03

namespace nfs::audio {

namespace {

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// ---------------------------------------------------------------------------
// 0x007004D0, 160 bytes. thiscall, `ret 0xc`, the third word unused; slot
// 174 of 0x008B1D98 (79 of the merged listing). The level is 2 when the
// value is above 0x00891050 and 1 otherwise (`test ah,0x41` with `je`).
// The events 5 to 17 go through the table at 0x00700570 to our own slots;
// 7, 15, 16 and 17 take the level, and 6, 8 and 9 do nothing, as does any
// event outside the table.
void NFS_THISCALL Dispatch_7004d0(void* self, unsigned event, float value,
                                  unsigned) {
    const unsigned level =
        value > *reinterpret_cast<const float*>(NFS_AT(sharedFloatThreeQuarters)) ? 2u : 1u;
    switch (event) {
    case 5:
        Slot<PlainFn>(self, 0x1ec)(self);
        break;
    case 7:
        Slot<TakeFn>(self, 0x204)(self, level);
        break;
    case 10:
        Slot<PlainFn>(self, 0x1f8)(self);
        break;
    case 11:
        Slot<PlainFn>(self, 0x1f4)(self);
        break;
    case 12:
        Slot<PlainFn>(self, 0x1f0)(self);
        break;
    case 13:
        Slot<PlainFn>(self, 0x1fc)(self);
        break;
    case 14:
        Slot<PlainFn>(self, 0x200)(self);
        break;
    case 15:
        Slot<TakeFn>(self, 0x190)(self, level);
        break;
    case 16:
        Slot<TakeFn>(self, 0x18c)(self, level);
        break;
    case 17:
        Slot<TakeFn>(self, 0x188)(self, level);
        break;
    default:
        break;
    }
}
// ---------------------------------------------------------------------------
// 0x00700750, 43 bytes. thiscall, `ret 0x4`; slot 81 of 0x008B1D98. The
// object held at +0x14 is let go when its slot +0x28 answers what the
// other object's slot +0x28 answers.
void NFS_THISCALL Forget_700750(void* self, void* other) {
    void* const held = At<void*>(self, 0x14);
    if (held == nullptr) {
        return;
    }
    using AnswerFn = unsigned NFS_THISCALL(void* self);
    const unsigned mine = Slot<AnswerFn>(held, 0x28)(held);
    if (mine == Slot<AnswerFn>(other, 0x28)(other)) {
        At<void*>(self, 0x14) = nullptr;
    }
}
// ---------------------------------------------------------------------------
// 0x00700940, 87 bytes. thiscall, `ret 0x4`; called from 0x00707EB0. For
// an event whose payload holder (+0x10) is of kind 0x43 or 0x49, the
// payload (0x004B1D60, thiscall on the holder, `ret 0x4`, with null) gives
// its +0x08 to our +0x38, and +0x34 takes the tick. Anything else, or no
// payload, changes nothing.
void NFS_THISCALL Note_700940(void* self, void* event) {
    void* const holder = At<void*>(event, 0x10);
    if (holder == nullptr) {
        return;
    }
    const unsigned kind = At<unsigned>(holder, 0x8);
    if (kind != 0x43u && kind != 0x49u) {
        return;
    }
    using PayloadFn = void* NFS_THISCALL(void* self, void* size);
    void* const payload =
        ::nfs::CodeAt<PayloadFn>(0x004b1d60u)(holder, nullptr);
    if (payload == nullptr) {
        return;
    }
    At<unsigned>(self, 0x38) = At<unsigned>(payload, 0x8);
    At<unsigned>(self, 0x34) = *reinterpret_cast<const unsigned*>(NFS_AT(publishedWorldClockTicks));
}
// ---------------------------------------------------------------------------
// 0x007009E0, 157 bytes. thiscall, bare `ret`; slot 6 of 0x008B2598. Slot
// +0x0C gets -1, the words +0x0C, +0x28..+0x50, +0x60..+0x68 and the bytes
// +0x58, +0x59 are cleared, +0x54 becomes 2, and the three-word vector at
// 0x008A2FB4 is copied to +0x6C, +0x78 and +0x84.
void NFS_THISCALL Reset_7009e0(void* self) {
    auto* const flow = static_cast<::nfs::audio::Speech_SpeechFlow*>(self);
    auto* const object = static_cast<::nfs::audio::Class_008B2598*>(self);
    using ResetFn = void NFS_THISCALL(void* self, int value);
    Slot<ResetFn>(self, 0xc)(self, -1);
    flow->field_c = 0u;
    object->field_28 = 0u;
    object->field_2c = 0u;
    object->field_30 = 0u;
    object->field_34 = 0u;
    object->field_38 = 0u;
    object->field_3c = 0u;
    object->field_50 = 0u;
    object->field_40 = 0u;
    object->field_44 = 0u;
    object->field_4c = 0u;
    object->field_58 = 0;
    object->field_59 = 0;
    object->field_60 = 0u;
    object->field_64 = 0u;
    object->field_68 = 0u;
    object->field_54 = 2u;
    for (unsigned offset = 0x6c; offset <= 0x84; offset += 0xc) {
        At<unsigned>(self, offset) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        At<unsigned>(self, offset + 4) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        At<unsigned>(self, offset + 8) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00700370, nfs::sweep03::ConstructNode1);
NFS_DIAGNOSTIC_CODE(0x00700370, nfs::sweep03::ConstructNode1);
NFS_BIND_CODE(0x007003e0, nfs::audio::Swap_7003e0);
NFS_DIAGNOSTIC_CODE(0x007003e0, nfs::audio::Swap_7003e0);
NFS_BIND_CODE(0x00700470, nfs::sweep03::ResetNodeFields);
NFS_DIAGNOSTIC_CODE(0x00700470, nfs::sweep03::ResetNodeFields);
NFS_BIND_CODE(0x007004d0, nfs::audio::Dispatch_7004d0);
NFS_DIAGNOSTIC_CODE(0x007004d0, nfs::audio::Dispatch_7004d0);
NFS_BIND_CODE(0x00700750, nfs::audio::Forget_700750);
NFS_DIAGNOSTIC_CODE(0x00700750, nfs::audio::Forget_700750);
NFS_BIND_CODE(0x00700940, nfs::audio::Note_700940);
NFS_DIAGNOSTIC_CODE(0x00700940, nfs::audio::Note_700940);
NFS_BIND_CODE(0x007009e0, nfs::audio::Reset_7009e0);
NFS_DIAGNOSTIC_CODE(0x007009e0, nfs::audio::Reset_7009e0);
