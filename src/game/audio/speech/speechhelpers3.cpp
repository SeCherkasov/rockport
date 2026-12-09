#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/containers/linked_list.h"
#include "game/file/async/queued_file_service.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_cache.h"
#include "game/audio/speech/speech_speechsampledata.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "game/audio/legacy/class_008b2598.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL DropEntry_70d1f0(void* self, void* entry);
}  // namespace nfs::attrib
namespace nfs::audio {
void NFS_THISCALL Reserve_7029c0(void* self, unsigned capacity);
}  // namespace nfs::audio
namespace nfs::sweep29 {
long long NFS_STDCALL InterleaveBits_6fff90(int first, int second);
}  // namespace nfs::sweep29



// Construct, Insert, Load, Settle and others, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070B2B0, 59 bytes. thiscall, `ret 0xc`; called from 0x0070F6D0. The
// three words go to 0x00708B70 (thiscall, `ret 0xc`), whose byte is the
// answer; when the flags at +0x0C without bit 0 then exceed 200, the table
// is rebuilt at its own capacity (+0x04, 0x007029C0).
unsigned char NFS_THISCALL Insert_70b2b0(void* self, unsigned first,
                                         unsigned second, void* third) {
    auto* const cache = SpeechCacheFromTable(self);
    using InsertFn = unsigned char NFS_THISCALL(void* self, unsigned,
                                                unsigned, void*);
    using ReserveFn = void NFS_THISCALL(void* self, unsigned capacity);
    const unsigned char answer =
        ::nfs::CodeAt<InsertFn>(0x00708b70u)(self, first, second, third);
    if ((cache->field_28 & ~1u) > 200u) {
        ::nfs::Named<ReserveFn>(&::nfs::audio::Reserve_7029c0)(self, cache->field_20);
    }
    return answer;
}

}  // namespace nfs::audio


namespace nfs::audio {
namespace {

}  // namespace

// 0x0070D680, 36 bytes. Constructor: the base (0x00707900, thiscall,
// `ret 0x10`: first, second, 0x40, 1), then the vtable 0x008B2278; answers
// self. thiscall, `ret 0x8`.
using Base70d680Fn = void* NFS_THISCALL(void* self, int kind, unsigned handle,
                                        int size, int flag);

void* NFS_THISCALL Construct_70d680(void* self, int kind, unsigned handle) {
    auto* const obj = static_cast<::nfs::nis::EAXCop*>(self);
    ::nfs::CodeAt<Base70d680Fn>(0x00707900u)(self, kind, handle, 0x40, 1);
    obj->field_0 = NFS_AT(rdata_008B21EC, 0x8c);
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x0070E680, 34 bytes. When the byte +0x19 of the record is clear, drop it
// from the manager at 0x009922C8 (0x0070D1F0, thiscall, `ret 0x4`) and
// answer true; otherwise answer whether the byte +0x18 is clear. cdecl,
// bare `ret`.
using Drop70e680Fn = void NFS_THISCALL(void* self, void* entry);

bool Settle_70e680(void* record) {
    const auto* const sample = static_cast<Speech_SpeechSampleData*>(record);
    if (sample->field_19 == 0u) {
        ::nfs::Named<Drop70e680Fn>(&::nfs::attrib::DropEntry_70d1f0)(
            &::nfs::audio::SharedSpeechCache(), record);
        return true;
    }
    return sample->field_18 == 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace



}  // namespace nfs::audio

namespace nfs::audio {
// 0x0070F780, 35 bytes. The same over 0x00705820 and the vtable
// 0x008B2598. thiscall, bare `ret`.
void* NFS_THISCALL Construct_70f780(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_008B2598*>(self);
    obj->field_8 = ::nfs::containers::NodeList::CreateSentinel(0x18u);
    obj->field_c = 0u;
    obj->field_0 = NFS_AT(rdata_008B2598);
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070b2b0, nfs::audio::Insert_70b2b0);
NFS_DIAGNOSTIC_CODE(0x0070b2b0, nfs::audio::Insert_70b2b0);
NFS_BIND_CODE(0x0070d680, nfs::audio::Construct_70d680);
NFS_DIAGNOSTIC_CODE(0x0070d680, nfs::audio::Construct_70d680);
NFS_BIND_CODE(0x0070e680, nfs::audio::Settle_70e680);
NFS_DIAGNOSTIC_CODE(0x0070e680, nfs::audio::Settle_70e680);
NFS_BIND_CODE(0x0070f780, nfs::audio::Construct_70f780);
NFS_DIAGNOSTIC_CODE(0x0070f780, nfs::audio::Construct_70f780);
