#include "game/world/roads/current_track.h"
#include "game/runtime/flow/manager.h"
#include "game/frontend/manager/resources.h"
#include "game/string/shared_string_pool.h"
#include "game/audio/effects/audio_system.h"
#include "game/file/archives/resource_file.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/streaming/regionloader.h"
#include "game/world/weather/time_of_day.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void LoadPrecullerBooBooScripts();
}  // namespace nfs::world



// RegionLoader_LoadHandler, zMisc.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Cdecl0Fn = void();
using Cdecl1Fn = void* (unsigned);
using Cdecl2Fn = void(unsigned, unsigned);
using This0Fn = void NFS_THISCALL(void* self);


}  // namespace

// ---------------------------------------------------------------------------
// 0x00666AA0 -- `RegionLoader::LoadHandler` in the database, 575 bytes,
// thiscall with no stack words and a plain `ret`. Reached both directly and
// through the two-instruction relay at 0x0064B390, which moves its only stack
// word into ecx and jumps here.
//
// The object's +0x04 is a cursor into something the three 100-byte helpers at
// 0x00666390, 0x00666400 and 0x006661D0 read. The body loops: it advances the
// cursor past 0x1974FF09, publishes a trace triple (the flag at 0x00925E84,
// the name of this function at 0x00925E88 and the word 0x00666400 answered at
// 0x00925E8C), and then asks four questions of the cursor in turn. The answer
// 0x9B35FE3A means "this one"; the first three that answer otherwise each have
// their own tail, and the fourth answering otherwise starts the loop again.
//
// The three tails, in the original's order:
//
//   0x1974FF09 elsewhere -- the in-game bundle: 0x0056B950 first, then
//     `Global\InGameA.bun` at level 3 kept at +0x08 with 0x2000 at its +0x28
//     and the name's own word at +0x24; then, when the settings word at
//     0x0091CF90 has bit 2 and its first byte is 2, `Global\InGameSplitScreen`
//     at +0x10; then `GLOBAL\INGAMEB.LZC` at +0x0C, whose +0x1C is exchanged
//     for `GLOBAL\INGAMEB.BUN`.
//   0xCDA340F8 elsewhere -- the track bundle: `TRACKS\%s.BUN` over the text at
//     0x009A3A20 + 0x40, put through 0x00768CA0 and 0x0064B3B0, opened at
//     level 4 and kept at +0x14.
//   0xEFF164CB elsewhere -- 0x00728BF0 and 0x004D1A10 with the relay address
//     and this object.
//
// The frame is 0x48 bytes and holds exactly three things: the two-word request
// whose second word is 0x3B65DB35, and the two 0x20-byte texts.
void NFS_THISCALL RegionLoader_LoadHandler(void* self) {
    auto* const regionloader = static_cast<::nfs::world::RegionLoader*>(self);
    unsigned request[2];
    char name[0x20];
    char converted[0x20];

    for (;;) {
        regionloader->field_4 = CodeAt<unsigned(unsigned, unsigned)>(
            0x00666390u)(regionloader->field_4, 0x1974ff09u);
        if (Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) != 0u) {
            Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) = 0u;
        }

        const unsigned cursor = regionloader->field_4;
        const unsigned marked =
            CodeAt<unsigned(unsigned, unsigned)>(0x00666400u)(cursor, cursor);
        if (Global<unsigned>(NFS_AT(publishedGameFlow)) != 0u) {
            Global<unsigned>(NFS_AT(publishedGameFlow)) = 0u;
        }
        Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) = 1u;
        Global<unsigned>(NFS_AT(publishedGameFlow, 0x18)) = NFS_AT(rdata_008A91D8);
        Global<unsigned>(NFS_AT(publishedGameFlow, 0x1c)) = marked;

        if (CodeAt<unsigned(unsigned, unsigned)>(0x006661d0u)(
                regionloader->field_4, 0x1974ff09u) != 0x9b35fe3au) {
            ::nfs::frontend::FrontendResources::SynchronizeLanguageChunks(
                1, 0, 1, 0);

            void* bundle = ::nfs::file::ResourceFile::Create(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A91C4)), 3u, 0u, 0u, 0u);
            regionloader->field_8 = bundle;
            At<unsigned>(bundle, 0x28) = 0x2000u;
            At<unsigned>(bundle, 0x24) =
                reinterpret_cast<unsigned>(::nfs::str::SharedStringPool::Current().Allocate(
                    reinterpret_cast<const char*>(NFS_AT(rdata_008A91C4))));
            static_cast<::nfs::file::ResourceFile*>(regionloader->field_8)->BeginLoad(
            nullptr, 0u);
            ::nfs::StoreWord(self, 0x10u, 0u);

            void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
            if ((At<unsigned char>(settings, 0x12c) & 4u) != 0u &&
                At<unsigned char>(settings, 0x00) == 2u) {
                void* const split =
                    ::nfs::file::ResourceFile::Create(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A91A4)), 3u, 0u, 0u, 0u);
                static_cast<::nfs::file::ResourceFile*>(split)->BeginLoad(
            nullptr, 0u);
                regionloader->field_10 = split;
            }

            void* const packed =
                ::nfs::file::ResourceFile::Create(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A9190)), 3u, 9u, 0u, 0u);
            static_cast<::nfs::file::ResourceFile*>(packed)->BeginLoad(
            reinterpret_cast<::nfs::file::ResourceFile::Completion*>(CodeAddress(0x0064b390u)), reinterpret_cast<unsigned>(self));
            regionloader->field_c = packed;
            ::nfs::str::SharedStringPool::Current().Release(At<const char*>(packed, 0x1c));
            At<unsigned>(packed, 0x1c) =
                reinterpret_cast<unsigned>(::nfs::str::SharedStringPool::Current().Allocate(
                    reinterpret_cast<const char*>(NFS_AT(rdata_008A917C))));
            ::nfs::CodeAt<Cdecl0Fn>(0x006de200u)();
            return;
        }

        if (CodeAt<unsigned(unsigned, unsigned)>(0x006661d0u)(
                regionloader->field_4, 0xcda340f8u) != 0x9b35fe3au) {
            ::nfs::CodeAt<void(char*, const char*, unsigned)>(0x004647c0u)(
                name, reinterpret_cast<const char*>(NFS_AT(rdata_008A916C)),
                reinterpret_cast<unsigned>(::nfs::world::CurrentTrackRecord()->Name()));
            const unsigned held = TimeOfDay::Current();
            ::nfs::CodeAt<void(unsigned, char*, char*)>(0x0064b3b0u)(held, name,
                                                              converted);
            void* const track =
                ::nfs::file::ResourceFile::Create(
            converted, 4u, 1u, 0u, 0u);
            static_cast<::nfs::file::ResourceFile*>(track)->BeginLoad(
            reinterpret_cast<::nfs::file::ResourceFile::Completion*>(CodeAddress(0x0064b390u)), reinterpret_cast<unsigned>(self));
            regionloader->field_14 = track;
            return;
        }

        if (CodeAt<unsigned(unsigned, unsigned)>(0x006661d0u)(
                regionloader->field_4, 0xeff164cbu) != 0x9b35fe3au) {
            ::nfs::Named<Cdecl0Fn>(&::nfs::world::LoadPrecullerBooBooScripts)();
            audio::AudioSystem::LoadInGame(CodeAddress<unsigned>(0x0064b390u),
                                             reinterpret_cast<unsigned>(self));
            return;
        }

        if (CodeAt<unsigned(unsigned, unsigned)>(0x006661d0u)(
                regionloader->field_4, 0x98667b3eu) == 0x9b35fe3au) {
            break;
        }
    }

    request[1] = 0x3b65db35u;
    if (CodeAt<unsigned char NFS_THISCALL(void*, unsigned*)>(0x006667c0u)(
            self, request) != 0u) {
        if (Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) != 0u) {
            Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) = 0u;
        }
        ::nfs::CodeAt<This0Fn>(0x00659530u)(self);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00666aa0, nfs::world::RegionLoader_LoadHandler);
NFS_DIAGNOSTIC_CODE(0x00666aa0, nfs::world::RegionLoader_LoadHandler);
