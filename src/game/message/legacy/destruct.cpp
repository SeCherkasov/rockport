#include "game/audio/original_data/rev_event_names.h"
#include "game/sim/interface_list_storage.h"
#include "game/runtime/flow/manager.h"
#include "game/sim/cinematic_storage.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/message/events/arena_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/message/names/message_resource_names.h"
#include "game/message/events/original_event_tables.h"
#include "game/frontend/screens/tutorial_movie_names.h"
#include "game/message/events/event_scratch.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/sim/registered_interface.h"
#include "platform/debug_break.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/string/string.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/car/legacy/tirestate.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/messages/sms_inbox.h"
#include "game/frontend/loading/events.h"
#include "game/sim/world.h"
#include "game/camera/controllers/camera_registry.h"
#include "game/text/game_language.h"
#include "game/message/events/arena.h"
#include "game/message/events/event_list_traversal.h"
#include "game/message/events/visual_look_event.h"
#include "game/anim/world_scene/world_animation_event.h"
#include "game/anim/world_scene/entity_collection.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/lua/state/value_stack.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "game/race/database/race_bin.h"
#include "game/frontend/widescreen.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/message/legacy/eenterbin.h"
#include "game/message/legacy/class_008a69c0.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"

using nfs::message::EventScratch;

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
unsigned NFS_THISCALL ResetSixSubobjects(void* self);;
using ResetSixSubobjectsFn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::render
namespace nfs::sweepK {
unsigned MiscSpeech_SMSCellCall(int value);;
using MiscSpeech_SMSCellCallFn = unsigned(int value);;
}  // namespace nfs::sweepK


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void RedistributeRequests_714410();
void* NFS_THISCALL ConstructKeyedRecord_62aa90(void* self, unsigned collection_key);
}  // namespace nfs::attrib
namespace nfs::file {
void ResetCameraShakers();
}  // namespace nfs::file
namespace nfs::frontend {
unsigned char AskPhotoAllowed_542670(int slot, unsigned char allow, unsigned char forced);
unsigned BitOfIndex_573020(unsigned index);
void NFS_THISCALL Hermes_Message_Deliver(void* self);
void RequestLoading_57e470(const char* name);
}  // namespace nfs::frontend
namespace nfs::message {
unsigned* MAIEngineRev__GetKind(unsigned* out);
}  // namespace nfs::message
namespace nfs::render {
void CleanParticlesOnRaceRestart_509b20();
}  // namespace nfs::render
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::straight {
void* NFS_THISCALL StoreTwenty_6254b0(void* self, unsigned v0, unsigned v1, unsigned v2, unsigned v3, unsigned v4, unsigned v5, unsigned v6, unsigned v7, unsigned v8, unsigned v9, unsigned v10, unsigned v11, unsigned v12, unsigned v13, unsigned v14, unsigned v15, unsigned v16, unsigned v17, unsigned v18, unsigned v19);
}  // namespace nfs::straight
namespace nfs::sweep08 {
void FillMarkerBytes_577740();
}  // namespace nfs::sweep08
namespace nfs::sweep09 {
}  // namespace nfs::sweep09
namespace nfs::world {
void Reset_480ce0();
void World_RestoreProps_74d320();
}  // namespace nfs::world



namespace nfs::message {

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

// The record cursor shared by the event bindings.
constexpr auto kCursor62b180 = [] { return ::nfs::message::EventArenaCursorAddress(); };
// cFEng, the front end engine.
constexpr auto kEngine62b180 = NFS_DATA_LOCATION(publishedFrontendController);
// The holder whose +0x10 carries the career settings and +0x0C the port.
constexpr auto kHolder62b180 = NFS_DATA_LOCATION(bss_0091CF90);

// Takes the next record of the given size from the cursor.
unsigned char* Take62b180(unsigned size) {
    unsigned char* const record = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kCursor62b180));
    Global<unsigned char*>(NFS_LOCATION_ADDRESS(kCursor62b180)) = record + size;
    return record;
}

// 0x0056BB20 GetCurrentLanguage: cdecl, no stack words.
// 0x0071D860 MiscSpeech::SMSCellCall: cdecl, one stack word.
using CellCall62b180Fn = unsigned (int message);
// 0x00714410: cdecl, no stack words (its frame reads are its own locals).
using Speech62b180Fn = void();
// 0x005257F0 cFEng::QueuePackagePush: thiscall, ret 0x10.
using Push62b180Fn = void NFS_THISCALL(void* engine, const char* name,
                                       void* value, int joy, int extra);

// 0x0060B060: cdecl, two stack words, answers a float loaded from memory.

// 0x00629A90: cdecl, two stack words (the record, the text): copies the
// text to the cursor and grows the record's size word by it.

}  // namespace

// 0x0062B180, 354 bytes. Destructor: with vtable 0x008A691C in place,
// for languages other than 5, 7, 0xD, 0xC and 6 plays the SMS cell call
// for +0x08 and runs 0x00714410. Otherwise, when 0x00542670(0, 1, 0)
// allows it: marks byte +1 of the SMS record for +0x08 with 2, takes a
// 0x10-byte record (vtable 0x008A7590, size 0x10, +0x08 = 8, byte +0x0C
// = 1), maps the port, and unless 0x0089F1C0 is already pushed pushes it
// with the SMS record for +0x08 (zero when +0x08 is negative, jle at
// 0x0062B25D). The base vtable 0x008A66F8 goes back last. The SEH frame
// is not reproduced. thiscall with no stack words, bare ret.
void NFS_THISCALL Destroy_62b180(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A690C, __builtin_offsetof(::nfs::copy::Rdata_008A690C, field_10));
    const int language =
        __builtin_bit_cast(int, ::nfs::text::GameLanguage::Current());
    if (language != 5 && language != 7 && language != 0xd &&
        language != 0xc && language != 6) {
        ::nfs::Named<::nfs::sweepK::MiscSpeech_SMSCellCallFn>(&::nfs::sweepK::MiscSpeech_SMSCellCall)(At<int>(self, 0x8));
        ::nfs::Named<Speech62b180Fn>(&::nfs::attrib::RedistributeRequests_714410)();
    } else if (::nfs::frontend::AskPhotoAllowed_542670(0, 1, 0) != 0) {
        const unsigned initialIndex = At<volatile unsigned>(self, 0x8);
        auto* const inbox = reinterpret_cast<::nfs::frontend::SmsInbox*>(
            static_cast<unsigned char*>(
                At<void* volatile>(
                    Global<void* volatile>(NFS_LOCATION_ADDRESS(kHolder62b180)), 0x10)) + 0xa8);
        auto* const sms = inbox->Find(initialIndex);
        if (sms != nullptr) {
            sms->status = 2;
        }
        unsigned char* const record = Take62b180(0x10);
        if (record != nullptr) {
            At<unsigned>(record, 0x4) = 0x10;
            At<unsigned>(record, 0x0) = NFS_AT(rdata_008A7584, __builtin_offsetof(::nfs::copy::Rdata_008A7584, field_0C));
            At<unsigned>(record, 0x8) = 8;
            At<unsigned char>(record, 0xc) = 1;
        }
        const int joy = ::nfs::frontend::BitOfIndex_573020(static_cast<unsigned>(
            At<signed char>(Global<void*>(NFS_LOCATION_ADDRESS(kHolder62b180)), 0xc)));
        const int index = At<int>(self, 0x8);
        const char* const name = ::nfs::message::resource_names::SmsMailboxesPackage();
        if (index > -1) {
            auto* const currentInbox = reinterpret_cast<::nfs::frontend::SmsInbox*>(
                static_cast<unsigned char*>(At<void*>(
                    Global<void*>(NFS_LOCATION_ADDRESS(kHolder62b180)), 0x10)) + 0xa8);
            auto* const message = currentInbox->Find(static_cast<unsigned>(index));
            if (!::nfs::frontend::NameExists_516b50(
                    Global<void*>(NFS_LOCATION_ADDRESS(kEngine62b180)), name)) {
                ::nfs::frontend::ScreenPackageStack::PushAs<Push62b180Fn>(
                    Global<void*>(NFS_LOCATION_ADDRESS(kEngine62b180)), name, message, joy, 0);
            }
        } else if (!::nfs::frontend::NameExists_516b50(
                       Global<void*>(NFS_LOCATION_ADDRESS(kEngine62b180)), name)) {
            ::nfs::frontend::ScreenPackageStack::PushAs<Push62b180Fn>(
                Global<void*>(NFS_LOCATION_ADDRESS(kEngine62b180)), name, nullptr, joy, 0);
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x0062B470, 118 bytes. Lua binding: with exactly three arguments takes
// a 0x20-byte record and fills it -- +0x10 the third argument as a float
// (fstp at 0x0062B4A3), +0x0C the second and +0x08 the first as strings,
// read in that order, size 0x20, vtable 0x008A6958. Answers zero. cdecl,
// bare ret.
int Bind_62b470(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 3) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x20);
    if (record == nullptr) {
        return 0;
    }
    volatile float third =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(3);
    const char* const second =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 2);
    const char* const first =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 1);
    At<const char*>(record, 0x8) = first;
    At<const char*>(record, 0xc) = second;
    At<float>(record, 0x10) = third;
    At<unsigned>(record, 0x4) = 0x20;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A6948, __builtin_offsetof(::nfs::copy::Rdata_008A6948, field_10));
    return 0;
}
namespace {

// 0x00577740: cdecl, no stack words (fills a global table).
using Reset62c2d0Fn = void();

// Slot 0x20 of the argument of 0x0062D060: thiscall, no stack words.
using Owner62d060Fn = void* NFS_THISCALL(void* object);
// 0x005D59F0 UTL::COM::Object::_IList::Find: thiscall, ret 0x4.
using Find62d060Fn = void* NFS_THISCALL(void* list, unsigned type);
// Slot 0x08 of the found interface: thiscall, no stack words.
using Call62d060Fn = void NFS_THISCALL(void* object);

// 0x00516B90 cFEng::IsPackageInControl: thiscall, ret 0x4, answers in al.
using InControl62d450Fn = bool NFS_THISCALL(void* engine, const char* name);
// 0x005258B0 cFEng::QueuePackagePop: thiscall, ret 0x4.
using Pop62d450Fn = void NFS_THISCALL(void* engine, int count);

// Slots 0x30, 0x34 and 0x4C of the object at 0x009885C8: thiscall, no
// stack words.
using Call62df40Fn = void NFS_THISCALL(void* object);
using Get62e0d0Fn = void* NFS_THISCALL(void* object);
// 0x0044B130: thiscall, ret 0x4.
// 0x00460C50 bStrLen: cdecl, one stack word.

}  // namespace

// 0x0062C2D0, 356 bytes. EEnterBin constructor: size 0x10, vtable
// 0x008A7AB4, +0x08 the bin. Then for every bin from byte +0xB0 of the
// career settings minus one down to the argument (unsigned, `jb` at
// 0x0062C320, `jae` at 0x0062C408): stores it back into +0xB0, selects
// it twice on 0x0091E00C, and unless that answers the flag, looks the bin
// up on 0x0091E004; for a bin found it touches the +0x14 object when set
// and empty, resets 0x00577740, and for every entry that is set builds a
// 0x10-byte unlock event on the cursor. Last, marks 0x0091E000 when set.
// Answers self. The SEH frame is not reproduced. thiscall, ret 0x4.
void* NFS_THISCALL Construct_62c2d0(void* self, unsigned bin) {
    auto* const event = static_cast<::nfs::message::EEnterBin*>(self);
    event->field_4 = 0x10;
    event->field_0 = NFS_AT(rdata_008A7A9C, 0x18);
    event->field_8 = bin;
    unsigned index = static_cast<unsigned>(At<unsigned char>(
        At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kHolder62b180)), 0x10), 0xb0)) - 1;
    if (index >= bin) {
        do {
            At<unsigned char>(
                At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kHolder62b180)), 0x10), 0xb0) =
                static_cast<unsigned char>(index);
            reinterpret_cast<::nfs::attrib::GameplayManager*>(
                static_cast<void*>(::nfs::attrib::GameplayManager::Current()))->BeginMilestoneTracking(index);
            reinterpret_cast<::nfs::attrib::GameplayManager*>(
                static_cast<void*>(::nfs::attrib::GameplayManager::Current()))->EnableSpeedTraps(index);
            if (!reinterpret_cast<const volatile ::nfs::attrib::GameplayManager*>(
                    static_cast<void*>(::nfs::attrib::GameplayManager::Current()))->HasActiveSession()) {
                auto* const found = reinterpret_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address()))->FindBin(index);
                if (found != nullptr) {
                    found->RegisterVaultWithoutImage();
                    ::nfs::Named<Reset62c2d0Fn>(&::nfs::sweep08::FillMarkerBytes_577740)();
                    for (unsigned entry = 0;
                         entry < found->BaselineUnlockCount();
                         ++entry) {
                        const unsigned key = found->BaselineUnlockKey(entry);
                        if (key != 0) {
                            unsigned char* const record = Take62b180(0x10);
                            if (record != nullptr) {
                                ::nfs::attrib::ConstructKeyedRecord_62aa90(record, key);
                            }
                        }
                    }
                }
            }
            --index;
        } while (index >= bin);
    }
    void* const owner = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (owner != nullptr) {
        ::nfs::race::RaceStatus::RequestBinEntry(static_cast<::nfs::race::RaceStatus*>(owner));
    }
    return self;
}

// 0x0062D060, 106 bytes. Event constructor: size 0x10, vtable 0x008A7AC4,
// +0x08 the argument; asks the argument's slot 0x20 for its owner, finds
// the interface 0x00565040 in the owner's +0x04 list and, when found,
// calls its slot 0x08. Answers self. The SEH frame is not reproduced.
// thiscall, ret 0x4.
void* NFS_THISCALL Construct_62d060(void* self, void* object) {
    At<unsigned>(self, 0x4) = 0x10;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7A9C, 0x28);
    At<void*>(self, 0x8) = object;
    void* const owner = Slot<Owner62d060Fn>(object, 0x20)(object);
    void* const found = ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(owner, 0x4), CodeAddress(0x00565040u));
    if (found != nullptr) {
        Slot<Call62d060Fn>(found, 0x8)(found);
    }
    return self;
}

// 0x0062D450, 152 bytes. ELoadingScreenOff constructor: size 0x10,
// vtable 0x008A6DE4; when the package named by 0x005705D0 is in control
// (the engine word is read before that call), queues a pop of zero and,
// in game state 6 (0x00925E90), builds a fade-on event with zero on the
// cursor. Answers self. The SEH frame is not reproduced. thiscall, bare
// ret.
void* NFS_THISCALL Construct_62d450(void* self) {
    ::nfs::frontend::widescreen::InLoadingScreen = false;
    At<unsigned>(self, 0x4) = 0x10;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6DD4, __builtin_offsetof(::nfs::copy::Rdata_008A6DD4, field_10));
    void* const engine = Global<void*>(NFS_LOCATION_ADDRESS(kEngine62b180));
    const char* const name = ::nfs::frontend::LoadingScreenEvent::CurrentPackageName();
    if (::nfs::CodeAt<InControl62d450Fn>(0x00516b90u)(engine, name)) {
        ::nfs::frontend::ScreenPackageStack::PopAs<Pop62d450Fn>(
            Global<void*>(NFS_LOCATION_ADDRESS(kEngine62b180)), 0);
        if (static_cast<int>(NFS_OBJ(publishedGameFlow, .state)) == 6) {
            unsigned char* const record = Take62b180(0x10);
            if (record != nullptr) {
                ::nfs::frontend::FadeScreenEvent::Construct(record, 0u);
            }
        }
    }
    return self;
}

// 0x0062DF40, 121 bytes. ENISFreeze constructor: size 0x10, vtable
// 0x008A7B08, +0x08 the flag; when 0x009885C8 is set calls its slot 0x30
// for a set flag and slot 0x34 otherwise. Answers self. The SEH frame is
// not reproduced. thiscall, ret 0x4.
void* NFS_THISCALL Construct_62df40(void* self, int freeze) {
    At<unsigned>(self, 0x4) = 0x10;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7B00, 0x8);
    At<int>(self, 0x8) = freeze;
    void* const nis = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (nis != nullptr) {
        if (freeze != 0) {
            Slot<Call62df40Fn>(nis, 0x30)(nis);
        } else {
            Slot<Call62df40Fn>(nis, 0x34)(nis);
        }
    }
    return self;
}

// 0x0062E0D0, 226 bytes. ENISHideCharacter constructor: size 0x10,
// vtable 0x008A7B10, +0x08 the name, +0x0C the flag. For a non-empty name
// with 0x009885C8 set and its slot 0x4C answering, asks slot 0x4C again
// (re-reading the global) and finds the name there with 0x0044B130; for a
// character whose slot 0x20 answers, stores whether +0x0C is set (read
// before the second slot call) into byte +0x28 of what slot 0x20 answers
// again. Answers self. The SEH frame is not reproduced. thiscall, ret 0x8.
void* NFS_THISCALL Construct_62e0d0(void* self, const char* name,
                                   int hide) {
    At<unsigned>(self, 0x4) = 0x10;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7B00, 0x10);
    At<const char*>(self, 0x8) = name;
    At<int>(self, 0xc) = hide;
    if (name == nullptr ||
        static_cast<int>(::nfs::str::Length(name)) == 0) {
        return self;
    }
    void* const nis = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (nis == nullptr || Slot<Get62e0d0Fn>(nis, 0x4c)(nis) == nullptr) {
        return self;
    }
    void* const again = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    void* const manager = Slot<Get62e0d0Fn>(again, 0x4c)(again);
    void* const character = static_cast<::nfs::anim::AnimationEntityCollection*>(manager)->FindByModelName(
        At<const char*>(self, 0x8));
    if (character == nullptr ||
        Slot<Get62e0d0Fn>(character, 0x20)(character) == nullptr) {
        return self;
    }
    const bool hidden = At<int>(self, 0xc) != 0;
    At<bool>(Slot<Get62e0d0Fn>(character, 0x20)(character), 0x28) = hidden;
    return self;
}
namespace {

// 0x006233D0: thiscall, ret 0x4.
using Construct6233d0Fn = void* NFS_THISCALL(void* self, float value);

}  // namespace

// 0x0062E890, 132 bytes. Lua binding: with exactly one argument takes a
// 0x10-byte record and constructs it with 0x006233D0 from the argument as
// a float (fstp at 0x0062E8E1). Answers zero. The SEH frame is not
// reproduced. cdecl, bare ret.
int Bind_62e890(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x10);
    if (record == nullptr) {
        return 0;
    }
    volatile float value =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1);
    ::nfs::CodeAt<Construct6233d0Fn>(0x006233d0u)(record, value);
    return 0;
}

// 0x0062EDB0: borrow the actual incoming cell until allocation has completed.
__attribute__((naked, noinline))
void* Make_62edb0(void*) {
    __asm__ volatile("lea 4(%%esp), %%eax\n\t"
                     "push %%eax\n\t"
                     "call %P0\n\t"
                     "lea 4(%%esp), %%esp\n\t"
                     "ret"
                     : : "i"(&VisualLookEvent::FromMessage) : "memory");
}
// 0x0062F160: cdecl Lua factory, full EAX zero on every normal path.
int Bind_62f160(void* state) {
    return ::nfs::anim::WorldAnimationEvent::FromLua(
        static_cast<::nfs::lua::ValueStack*>(state));
}
namespace {

// 0x00623C40: thiscall, ret 0x2C: seven words, then a sixteen-byte value
// copied into +0x24..+0x30 (passed here as its four words).
using Construct623c40Fn = void* NFS_THISCALL(void* self, unsigned a,
                                             unsigned b, unsigned c,
                                             unsigned d, unsigned e,
                                             unsigned f, unsigned g,
                                             unsigned h0, unsigned h1,
                                             unsigned h2, unsigned h3);
// 0x005CC240 stringhash32: cdecl, one stack word.
using Hash62f690Fn = unsigned(const char* text);

// 0x00460DD0 bStrICmp: cdecl, two stack words.
using StrICmp62f820Fn = int(const char* left, const char* right);
// 0x0057E470: cdecl, one stack word.
using Play62f820Fn = void(const char* name);
// 0x0057E5B0: cdecl, two stack words.
using PlayWith62f820Fn = void(const char* name, int flag);

}  // namespace

// 0x0062F610, 117 bytes. EPlayObjectEffect MakeEvent callback: takes a
// 0x40-byte record and constructs it with 0x00623C40 from words +0x04 to
// +0x18 of the message, the word at 0x0091F1C4 and the sixteen bytes at
// 0x0091F190. Answers the record as the constructor does (on a null
// record the original leaves the advanced cursor in eax). cdecl, bare
// ret.
void* Make_62f610(void* message) {
    unsigned char* const record = Take62b180(0x40);
    if (record == nullptr) {
        return nullptr;
    }
    return ::nfs::CodeAt<Construct623c40Fn>(0x00623c40u)(
        record, At<unsigned>(message, 0x4), At<unsigned>(message, 0x8),
        At<unsigned>(message, 0xc), At<unsigned>(message, 0x10),
        At<unsigned>(message, 0x14), At<unsigned>(message, 0x18),
        EventScratch::Word(EventScratch::Slot::AuxiliaryKey), EventScratch::Word(EventScratch::Slot::ThirdQuad0),
        EventScratch::Word(EventScratch::Slot::ThirdQuad1), EventScratch::Word(EventScratch::Slot::ThirdQuad2),
        EventScratch::Word(EventScratch::Slot::ThirdQuad3));
}

// 0x0062F820, 278 bytes. EPlayRaceMovie constructor: size 0x10, vtable
// 0x008A7B28, +0x08 the name copied to the cursor by 0x00629A90; builds a
// fade-on event with zero on the cursor; then a name equal (bStrICmp,
// ignoring case) to any of 0x0089B650, 0x0089B63C, 0x0089B628,
// 0x0089B028 or 0x0089B018 goes to 0x0057E5B0 with zero, any other to
// 0x0057E470. Answers self. The SEH frame is not reproduced. thiscall,
// ret 0x4.
void* NFS_THISCALL Construct_62f820(void* self, const char* name) {
    At<unsigned>(self, 0x4) = 0x10;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7B00, 0x28);
    At<char*>(self, 0x8) =
        ::nfs::message::EventArena::CopyText(self, name);
    unsigned char* const record = Take62b180(0x10);
    if (record != nullptr) {
        ::nfs::frontend::FadeScreenEvent::Construct(record, 0u);
    }
    const auto same = [self](const char* text) {
        return ::nfs::Named<StrICmp62f820Fn>(&::nfs::str::CompareNoCase)(
                   text,
                   At<const char*>(self, 0x8)) == 0;
    };
    if (same(frontend::kTutorialMovieNames->drag) ||
        same(frontend::kTutorialMovieNames->speedtrap) ||
        same(frontend::kTutorialMovieNames->tollbooth) ||
        same(reinterpret_cast<const char*>(NFS_AT(rdata_0089B028))) ||
        same(reinterpret_cast<const char*>(NFS_AT(rdata_0089B018)))) {
        ::nfs::CodeAt<PlayWith62f820Fn>(0x0057e5b0u)(
            At<const char*>(self, 0x8), 0);
    } else {
        ::nfs::Named<Play62f820Fn>(&::nfs::frontend::RequestLoading_57e470)(
            At<const char*>(self, 0x8));
    }
    return self;
}

// 0x006304A0, 100 bytes. Lua binding: with exactly two arguments takes a
// 0x10-byte record and fills it -- +0x0C the second argument as a string,
// +0x08 the first truncated by _ftol, read in that order, size 0x10,
// vtable 0x008A732C. Answers zero. cdecl, bare ret.
int Bind_6304a0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x10);
    if (record == nullptr) {
        return 0;
    }
    const char* const second =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 2);
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<const char*>(record, 0xc) = second;
    At<int>(record, 0x8) = first;
    At<unsigned>(record, 0x4) = 0x10;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A7314, __builtin_offsetof(::nfs::copy::Rdata_008A7314, field_18));
    return 0;
}
// 0x00630C50, 100 bytes. Lua binding: with exactly two arguments takes a
// 0x10-byte record and fills it -- +0x0C the second argument as a string,
// +0x08 the first truncated by _ftol, read in that order, size 0x10,
// vtable 0x008A7430. Answers zero. cdecl, bare ret.
int Bind_630c50(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x10);
    if (record == nullptr) {
        return 0;
    }
    const char* const second =
        ::nfs::lua::ScalarTextConversion::Text(static_cast<::nfs::lua::ValueStack*>(state), 2);
    const int first = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<const char*>(record, 0xc) = second;
    At<int>(record, 0x8) = first;
    At<unsigned>(record, 0x4) = 0x10;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A7418, __builtin_offsetof(::nfs::copy::Rdata_008A7418, field_18));
    return 0;
}
namespace {

// The interfaces found with 0x005D59F0 below: thiscall, their stack words
// as the original pushes them before `call [edx+off]`.
using Call631100Fn = void NFS_THISCALL(void* object);
using Pass631200Fn = void NFS_THISCALL(void* object, void* subject);
using Pass631660Fn = void NFS_THISCALL(void* object, void* subject,
                                       unsigned value);
// Slot 0x04 of the +0x08 object in 0x00631200: thiscall, no stack words,
// answers the racer handle.
using Handle631200Fn = void* NFS_THISCALL(void* object);
// 0x005E8B20 GRaceStatus::GetRacerInfo: thiscall, ret 0x4.
using Info631200Fn = unsigned char* NFS_THISCALL(void* status,
                                                 void* handle);

}  // namespace

// 0x00631100, 139 bytes. Destructor: with vtable 0x008A74F8 in place,
// for every element of the table at 0x0092D87C (count 0x0092D884, both
// read again after each element) asks the element's slot 0x20 for its
// owner, finds interface 0x004B4380 in the owner's +0x04 list and calls
// its slot 0x04 when found; then the base vtable 0x008A66F8 goes back.
// The SEH frame is not reproduced. thiscall with no stack words, bare
// ret.
void NFS_THISCALL Destroy_631100(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A74E8, __builtin_offsetof(::nfs::copy::Rdata_008A74E8, field_10));
    for (void** it = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
         it != Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) + Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset));
         ++it) {
        void* const element = *it;
        void* const owner = Slot<Owner62d060Fn>(element, 0x20)(element);
        void* const found = ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(owner, 0x4),
                sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::Countdown>());
        if (found != nullptr) {
            Slot<Call631100Fn>(found, 0x4)(found);
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x00631200, 153 bytes. Destructor: with vtable 0x008A7514 in place and
// the simulation existing: when the racer info of the +0x08 object's
// handle (slot 0x04, looked up on 0x0091E000 read before that call) has
// byte +0x1D set, drops the object with 0x00479F20; then finds interface
// 0x00565040 in its owner's list (slot 0x20, +0x04) and hands the object
// to that interface's slot 0x04. The base vtable 0x008A66F8 goes back
// last. The SEH frame is not reproduced. thiscall with no stack words,
// bare ret.
void NFS_THISCALL Destroy_631200(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A7500, __builtin_offsetof(::nfs::copy::Rdata_008A7500, field_14));
    if (::nfs::sim::SimulationWorld::Exists()) {
        void* const object = At<void*>(self, 0x8);
        void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        void* const handle = Slot<Handle631200Fn>(object, 0x4)(object);
        if (::nfs::CodeAt<Info631200Fn>(0x005e8b20u)(status, handle)[0x1d] !=
            0) {
            ::nfs::camera::StartCameraDirectorsForVehicle(At<void*>(self, 0x8));
        }
        void* const again = At<void*>(self, 0x8);
        void* const owner = Slot<Owner62d060Fn>(again, 0x20)(again);
        void* const found = ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(owner, 0x4), CodeAddress(0x00565040u));
        if (found != nullptr) {
            Slot<Pass631200Fn>(found, 0x4)(found, At<void*>(self, 0x8));
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x00631660, 105 bytes. Destructor: with vtable 0x008A7560 in place
// finds interface 0x00565660 in the owner's list of the +0x08 object
// (slot 0x20, +0x04) and hands it +0x08 and +0x0C through its slot 0x08;
// then the base vtable 0x008A66F8 goes back. The SEH frame is not
// reproduced. thiscall with no stack words, bare ret.
void NFS_THISCALL Destroy_631660(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A7554, __builtin_offsetof(::nfs::copy::Rdata_008A7554, field_0C));
    void* const object = At<void*>(self, 0x8);
    void* const owner = Slot<Owner62d060Fn>(object, 0x20)(object);
    void* const found = ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(owner, 0x4), CodeAddress(0x00565660u));
    if (found != nullptr) {
        Slot<Pass631660Fn>(found, 0x8)(found, At<void*>(self, 0x8),
                                       At<unsigned>(self, 0xc));
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}
namespace {

// 0x006254B0: thiscall, ret 0x50: twelve words, then two sixteen-byte
// values copied into +0x38 and +0x48 (passed here as their words).
using Construct6254b0Fn = void* NFS_THISCALL(
    void* self, unsigned w1, unsigned w2, unsigned w3, unsigned w4,
    unsigned w5, unsigned w6, unsigned w7, unsigned w8, unsigned w9,
    unsigned w10, unsigned w11, unsigned w12, unsigned a0, unsigned a1,
    unsigned a2, unsigned a3, unsigned b0, unsigned b1, unsigned b2,
    unsigned b3);

}  // namespace

// 0x00631A50, 197 bytes. ESpawnFragment MakeEvent callback: takes a
// 0x60-byte record and constructs it with 0x006254B0 from words +0x04 to
// +0x2C of the message, the word at 0x0091F1C4 and the sixteen bytes at
// 0x0091F190 and at 0x0091F1A0. Answers the record as the constructor
// does (on a null record the original leaves the advanced cursor in eax).
// cdecl, bare ret.
void* Make_631a50(void* message) {
    unsigned char* const record = Take62b180(0x60);
    if (record == nullptr) {
        return nullptr;
    }
    const auto word = [message](unsigned offset) {
        return At<unsigned>(message, offset);
    };
    return ::nfs::Named<Construct6254b0Fn>(&::nfs::straight::StoreTwenty_6254b0)(
        record, word(0x4), word(0x8), word(0xc), word(0x10), word(0x14),
        word(0x18), word(0x1c), word(0x20), word(0x24), word(0x28),
        word(0x2c), EventScratch::Word(EventScratch::Slot::AuxiliaryKey),
        EventScratch::Word(EventScratch::Slot::ThirdQuad0), EventScratch::Word(EventScratch::Slot::ThirdQuad1),
        EventScratch::Word(EventScratch::Slot::ThirdQuad2), EventScratch::Word(EventScratch::Slot::ThirdQuad3),
        EventScratch::Word(EventScratch::Slot::FourthQuad0), EventScratch::Word(EventScratch::Slot::FourthQuad1),
        EventScratch::Word(EventScratch::Slot::FourthQuad2), EventScratch::Word(EventScratch::Slot::FourthQuad3));
}
// 0x00633F40, 127 bytes. EventManager::FireEventList: saves byte
// 0x009203A0 and clears it; then, while it stays clear, for each of the
// list's +0x00 events (sixteen bytes each from +0x10) looks the event's
// first word up in the 0xA1-entry key tree at 0x008A5418 (child 2i+1,
// plus one when the key there is below, unsigned `sbb` at 0x00633F7B)
// and, for a key found with a callback in 0x008F5F40, calls it with the
// event plus its +0x08 offset. The flag is restored last. cdecl, bare
// ret.
void FireEventList_633f40(void* list) {
    const unsigned char saved = Global<unsigned char>(NFS_AT(bss_009203A0));
    Global<unsigned char>(NFS_AT(bss_009203A0)) = 0;
    EventListTraversal::Run(list);
    Global<unsigned char>(NFS_AT(bss_009203A0)) = saved;
}
namespace {

// EventManager::FireEventList as 0x00634130 calls it: cdecl, two words
// (the second unused by the callee).

// UTL::Collections::_KeyedNode::Search (0x005D51F0): cdecl.
using Search637a80Fn = void*(const void* first, const void* last,
                             unsigned key);
// Slot 0x70 of the found object: thiscall, no stack words.
using Key637a80Fn = unsigned NFS_THISCALL(void* self);
// The message kind at 0x004B0E60: cdecl, writes the kind into `out`.
using Kind637a80Fn = unsigned*(unsigned* out);
// Hermes::Message::Deliver (0x0065FAF0): thiscall, bare ret.
using Deliver637a80Fn = void NFS_THISCALL(void* message);

}  // namespace

// 0x00637A80, 274 bytes. Constructor of a message object (vtable
// 0x008A7C10, size 0x20 at +0x04) with the three arguments at +0x08,
// +0x0C, +0x10. When the first is set, finds it among the keyed pairs at
// 0x0092FEB4 (0x0092FEBC of them), its object's slot 0x70 key in
// EAX_CarState, and for a car delivers the 0x20-byte message {kind of
// 0x004B0E60, stringhash32 of 0x008970D0, 0x20, 0, +0x08, +0x0C, car,
// +0x10}. The SEH frame is not reproduced. thiscall, ret 0xc, answers
// self.
void* NFS_THISCALL Construct_637a80(void* self, unsigned subject,
                                    unsigned second, unsigned third) {
    At<unsigned>(self, 0x4) = 0x20;
    At<unsigned>(self, 0) = NFS_AT(aiEngineRevEventDispatch);
    At<unsigned>(self, 0x8) = subject;
    At<unsigned>(self, 0xc) = second;
    At<unsigned>(self, 0x10) = third;
    if (subject == 0) {
        return self;
    }
    const unsigned char* const first =
        Global<const unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
    void* const node = ::nfs::Named<Search637a80Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8, subject);
    if (node == nullptr) {
        return self;
    }
    void* const object = At<void*>(node, 0x4);
    if (object == nullptr) {
        return self;
    }
    void* const car = ::nfs::audio::VehicleSoundState::Find(reinterpret_cast<void*>(
        Slot<Key637a80Fn>(object, 0x70)(object)));
    if (car == nullptr) {
        return self;
    }
    const unsigned tag = ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(quickRevEventName)));
    const unsigned c = At<unsigned>(self, 0x10);
    const unsigned b = At<unsigned>(self, 0xc);
    const unsigned a = At<unsigned>(self, 0x8);
    unsigned kind = 0;
    ::nfs::Named<Kind637a80Fn>(&::nfs::message::MAIEngineRev__GetKind)(&kind);
    alignas(4) unsigned char message[0x20];
    At<unsigned>(message, 0x0) = kind;
    At<unsigned>(message, 0x4) = tag;
    At<unsigned>(message, 0x8) = 0x20;
    At<unsigned>(message, 0xc) = 0;
    At<unsigned>(message, 0x10) = a;
    At<unsigned>(message, 0x14) = b;
    At<void*>(message, 0x18) = car;
    At<unsigned>(message, 0x1c) = c;
    ::nfs::Named<Deliver637a80Fn>(&::nfs::frontend::Hermes_Message_Deliver)(message);
    return self;
}
namespace {

// 0x00637A80 (Construct above) as its bindings call it: thiscall, ret 0xc.
using Message637c30Fn = void* NFS_THISCALL(void* self, unsigned subject,
                                           int second, int third);

}  // namespace

// 0x00637C30, 157 bytes. Lua binding (vtable 0x008F6594): with exactly
// two arguments takes a 0x20-byte record and constructs it with
// 0x00637A80 from the word at 0x0091F1B8 and both arguments truncated by
// _ftol (the second read first). Answers zero. The SEH frame is not
// reproduced. cdecl, bare ret.
int Bind_637c30(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    unsigned char* const record = Take62b180(0x20);
    if (record == nullptr) {
        return 0;
    }
    const int third = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const int second = static_cast<int>(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    ::nfs::CodeAt<Message637c30Fn>(0x00637a80u)(
        record, EventScratch::Word(EventScratch::Slot::SourceKey), second, third);
    return 0;
}
namespace {

// 0x0073E540: the object of a handle, the handle by value; cdecl.
using Resolve637e70Fn = void*(unsigned handle);
// Slot 0x08 of the interface found under 0x00620FD0: thiscall, two words.
using Release637e70Fn = void NFS_THISCALL(void* self, void* object,
                                          int flag);
// 0x0045CD20, the debug break (`int3; ret`): cdecl, no arguments.

}  // namespace

// 0x00637E70, 172 bytes. Destructor (vtable 0x008A69C0): when +0x0C names
// a keyed pair at 0x0092FEB4 whose object has the 0x00620FD0 interface,
// resolves the +0x08 handle with 0x0073E540 and hands the result to the
// interface's slot 0x08 with 1, or breaks (0x0045CD20) when nothing
// resolves; then the base vtable 0x008A66F8. The SEH frame is not
// reproduced. thiscall, bare ret.
void NFS_THISCALL Destruct_637e70(void* self) {
    auto* const obj = static_cast<::nfs::message::Class_008A69C0*>(self);
    obj->field_0 = NFS_AT(rdata_008A69AC, __builtin_offsetof(::nfs::copy::Rdata_008A69AC, field_14));
    const unsigned key = obj->field_c;
    if (key != 0) {
        const unsigned char* const first =
            Global<const unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        void* const node = ::nfs::Named<Search637a80Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8, key);
        void* const object =
            node != nullptr ? At<void*>(node, 0x4) : nullptr;
        if (object != nullptr) {
            void* const face = ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(object, 0x4), CodeAddress(0x00620fd0u));
            if (face != nullptr) {
                void* const target =
                    ::nfs::CodeAt<Resolve637e70Fn>(0x0073e540u)(
                        obj->field_8);
                if (target != nullptr) {
                    Slot<Release637e70Fn>(face, 0x8)(face, target, 1);
                } else {
                    ::nfs::platform::BreakIntoDebugger();
                }
            }
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

// 0x00637F20, 132 bytes, and 0x00637FB0, 132 bytes. Destructors of two
// twins (vtables 0x008A6A24 and 0x008A6A3C): when +0x08 names a keyed pair
// at 0x0092FEB4 whose object has the interface `kFace` (0x00405000,
// 0x004038E0), call its slot `kSlot` (0x1C, 0x08; thiscall, no stack
// words); then the base vtable 0x008A66F8. The SEH frame is not
// reproduced. thiscall, bare ret.
template <auto kVtable, unsigned kFace, unsigned kSlot>
void NFS_THISCALL Destruct_637f20(void* self) {
    At<unsigned>(self, 0) = kVtable.Address();
    const unsigned key = At<unsigned>(self, 0x8);
    if (key != 0) {
        const unsigned char* const first =
            Global<const unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        void* const node = ::nfs::Named<Search637a80Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8, key);
        void* const object =
            node != nullptr ? At<void*>(node, 0x4) : nullptr;
        if (object != nullptr) {
            void* const face = ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(object, 0x4), CodeAddress(kFace));
            if (face != nullptr) {
                Slot<Call62d060Fn>(face, kSlot)(face);
            }
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}
namespace {

// Slot 0x10 of the 0x004040E0 interface: thiscall, two words by value
// (the world at 0x0092C658 and a hashed name).
using Two638040Fn = void NFS_THISCALL(void* self, unsigned world,
                                      unsigned name);
// Slots 0x14 of the same interface, 0x70 of 0x00404040 and 0x18 of
// 0x00404020: thiscall, one word.
using One638040Fn = void NFS_THISCALL(void* self, unsigned word);

}  // namespace

// 0x00638040, 278 bytes. Destructor (vtable 0x008A6AA4): when +0x08 names
// a keyed pair at 0x0092FEB4 whose object has the 0x004040E0 interface,
// calls its slot 0x10 with the world word at 0x0092C658 and stringhash32
// "SuspensionSimple" when +0x10 is set (hash taken first), else slot 0x14
// with the world word; then its slot 0x18, and hands +0x0C to slot 0x70
// of its 0x00404040 and slot 0x18 of its 0x00404020 interfaces. Then the
// base vtable 0x008A66F8. The SEH frame is not reproduced. thiscall, bare
// ret.
void NFS_THISCALL Destruct_638040(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A6A94, __builtin_offsetof(::nfs::copy::Rdata_008A6A94, field_10));
    const unsigned key = At<unsigned>(self, 0x8);
    if (key != 0) {
        const unsigned char* const first =
            Global<const unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        void* const node = ::nfs::Named<Search637a80Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8, key);
        void* const object =
            node != nullptr ? At<void*>(node, 0x4) : nullptr;
        void* const face =
            object != nullptr
                ? ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
                      At<void*>(object, 0x4), CodeAddress(0x004040e0u))
                : nullptr;
        if (face != nullptr) {
            if (At<unsigned>(self, 0x10) != 0) {
                const unsigned name =
                    ::nfs::Named<Hash62f690Fn>(&::nfs::HashString)(
                        reinterpret_cast<const char*>(NFS_AT(suspensionSimpleFactoryName)));
                Slot<Two638040Fn>(face, 0x10)(
                    face, NFS_OBJ(bss_0092C658), name);
            } else {
                Slot<One638040Fn>(face, 0x14)(
                    face, NFS_OBJ(bss_0092C658));
            }
            Slot<Call62d060Fn>(face, 0x18)(face);
            void* const other = ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(face, 0x4), CodeAddress(0x00404040u));
            if (other != nullptr) {
                Slot<One638040Fn>(other, 0x70)(other,
                                               At<unsigned>(self, 0xc));
            }
            void* const last = ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(face, 0x4), CodeAddress(0x00404020u));
            if (last != nullptr) {
                Slot<One638040Fn>(last, 0x18)(last,
                                              At<unsigned>(self, 0xc));
            }
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}
namespace {

// The interface `type` of the object whose keyed pair at 0x0092FEB4 is
// `key`, or null (UTL::Collections::_KeyedNode::Search, then
// UTL::COM::Object::_IList::Find on the object's +0x04 list).
void* FindFace638160(unsigned key, unsigned type) {
    const unsigned char* const first =
        Global<const unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
    void* const node = ::nfs::Named<Search637a80Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8, key);
    if (node == nullptr) {
        return nullptr;
    }
    void* const object = At<void*>(node, 0x4);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<Find62d060Fn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4),
                                                    type);
}

}  // namespace

// 0x00638160, 146 bytes. Destructor (vtable 0x008A6AE0): when +0x0C names
// an object with the 0x004039C0 interface, calls its slot 0x24 when +0x08
// is set, else slot 0x20 (thiscall, no stack words); then the base vtable
// 0x008A66F8. The SEH frame is not reproduced. thiscall, bare ret.
void NFS_THISCALL Destruct_638160(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A6AC8, __builtin_offsetof(::nfs::copy::Rdata_008A6AC8, field_18));
    const unsigned key = At<unsigned>(self, 0xc);
    if (key != 0) {
        void* const face = FindFace638160(key, CodeAddress(0x004039c0u));
        if (face != nullptr) {
            if (At<unsigned>(self, 0x8) != 0) {
                Slot<Call62d060Fn>(face, 0x24)(face);
            } else {
                Slot<Call62d060Fn>(face, 0x20)(face);
            }
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x00638200, 134 bytes. Destructor (vtable 0x008A6B10): when +0x0C names
// an object with the 0x004040E0 interface, calls its slot 0x70 with 3
// (thiscall, one word); then the base vtable 0x008A66F8. The SEH frame is
// not reproduced. thiscall, bare ret.
void NFS_THISCALL Destruct_638200(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A6B00, __builtin_offsetof(::nfs::copy::Rdata_008A6B00, field_10));
    const unsigned key = At<unsigned>(self, 0xc);
    if (key != 0) {
        void* const face = FindFace638160(key, CodeAddress(0x004040e0u));
        if (face != nullptr) {
            Slot<One638040Fn>(face, 0x70)(face, 3);
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}




namespace {

// Slot 0x68 of an object from the pairs at 0x00930514: thiscall, one
// word (a pointer).
using Take638ad0Fn = void NFS_THISCALL(void* self, void* data);

}  // namespace

// 0x00638850, 145 bytes. Destructor (vtable 0x008A6CAC): when +0x0C names
// an object with the 0x004040E0 interface, calls its slot 0x6C with a
// mode word built as the original builds it: `setne cl` over the +0x08
// word keeps that word's upper 24 bits, then `lea ecx,[ecx+ecx+1]`
// (0x006388BE); 1 or 3 for +0x08 below 0x100. Then the base vtable
// 0x008A66F8. The SEH frame is not reproduced. thiscall, bare ret.
void NFS_THISCALL Destruct_638850(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A6C90, __builtin_offsetof(::nfs::copy::Rdata_008A6C90, field_1C));
    const unsigned key = At<unsigned>(self, 0xc);
    if (key != 0) {
        void* const face = FindFace638160(key, CodeAddress(0x004040e0u));
        if (face != nullptr) {
            const unsigned word = At<unsigned>(self, 0x8);
            const unsigned mode =
                ((word & 0xffffff00u) | (word != 0 ? 1u : 0u)) * 2 + 1;
            Slot<One638040Fn>(face, 0x6c)(face, mode);
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}

// 0x00638AD0, 119 bytes. Destructor (vtable 0x008A6D18): when +0x0C names
// a keyed pair at 0x00930514 (0x0093051C of them) with an object, hands
// it self+0x08 through slot 0x68; then the base vtable 0x008A66F8. The
// SEH frame is not reproduced. thiscall, bare ret.
void NFS_THISCALL Destruct_638ad0(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008A6D0C, __builtin_offsetof(::nfs::copy::Rdata_008A6D0C, field_0C));
    const unsigned key = At<unsigned>(self, 0xc);
    if (key != 0) {
        const unsigned char* const first =
            Global<const unsigned char*>(NFS_AT(carModelIdRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
        void* const node = ::nfs::Named<Search637a80Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(carModelIdRegistry, 0xc)) * 8, key);
        void* const object =
            node != nullptr ? At<void*>(node, 0x4) : nullptr;
        if (object != nullptr) {
            Slot<Take638ad0Fn>(object, 0x68)(
                object, static_cast<unsigned char*>(self) + 0x8);
        }
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_008A66F8);
}


}  // namespace nfs::message

NFS_BIND_CODE(0x0062b180, nfs::message::Destroy_62b180);
NFS_DIAGNOSTIC_CODE(0x0062b180, nfs::message::Destroy_62b180);
NFS_BIND_CODE(0x0062b470, nfs::message::Bind_62b470);
NFS_DIAGNOSTIC_CODE(0x0062b470, nfs::message::Bind_62b470);
NFS_BIND_CODE(0x0062c2d0, nfs::message::Construct_62c2d0);
NFS_DIAGNOSTIC_CODE(0x0062c2d0, nfs::message::Construct_62c2d0);
NFS_BIND_CODE(0x0062d060, nfs::message::Construct_62d060);
NFS_DIAGNOSTIC_CODE(0x0062d060, nfs::message::Construct_62d060);
NFS_BIND_CODE(0x0062d450, nfs::message::Construct_62d450);
NFS_DIAGNOSTIC_CODE(0x0062d450, nfs::message::Construct_62d450);
NFS_BIND_CODE(0x0062df40, nfs::message::Construct_62df40);
NFS_DIAGNOSTIC_CODE(0x0062df40, nfs::message::Construct_62df40);
NFS_BIND_CODE(0x0062e0d0, nfs::message::Construct_62e0d0);
NFS_DIAGNOSTIC_CODE(0x0062e0d0, nfs::message::Construct_62e0d0);
NFS_BIND_CODE(0x0062e890, nfs::message::Bind_62e890);
NFS_DIAGNOSTIC_CODE(0x0062e890, nfs::message::Bind_62e890);
NFS_BIND_CODE(0x0062edb0, nfs::message::Make_62edb0);
NFS_DIAGNOSTIC_CODE(0x0062edb0, nfs::message::Make_62edb0);
NFS_BIND_CODE(0x0062f160, nfs::message::Bind_62f160);
NFS_DIAGNOSTIC_CODE(0x0062f160, nfs::message::Bind_62f160);
NFS_BIND_CODE(0x0062f610, nfs::message::Make_62f610);
NFS_DIAGNOSTIC_CODE(0x0062f610, nfs::message::Make_62f610);
NFS_BIND_CODE(0x0062f820, nfs::message::Construct_62f820);
NFS_DIAGNOSTIC_CODE(0x0062f820, nfs::message::Construct_62f820);
NFS_BIND_CODE(0x006304a0, nfs::message::Bind_6304a0);
NFS_DIAGNOSTIC_CODE(0x006304a0, nfs::message::Bind_6304a0);
NFS_BIND_CODE(0x00630c50, nfs::message::Bind_630c50);
NFS_DIAGNOSTIC_CODE(0x00630c50, nfs::message::Bind_630c50);
NFS_BIND_CODE(0x00631100, nfs::message::Destroy_631100);
NFS_DIAGNOSTIC_CODE(0x00631100, nfs::message::Destroy_631100);
NFS_BIND_CODE(0x00631200, nfs::message::Destroy_631200);
NFS_DIAGNOSTIC_CODE(0x00631200, nfs::message::Destroy_631200);
NFS_BIND_CODE(0x00631660, nfs::message::Destroy_631660);
NFS_DIAGNOSTIC_CODE(0x00631660, nfs::message::Destroy_631660);
NFS_BIND_CODE(0x00631a50, nfs::message::Make_631a50);
NFS_DIAGNOSTIC_CODE(0x00631a50, nfs::message::Make_631a50);
NFS_BIND_CODE(0x00633f40, nfs::message::FireEventList_633f40);
NFS_DIAGNOSTIC_CODE(0x00633f40, nfs::message::FireEventList_633f40);
NFS_BIND_CODE(0x00637a80, nfs::message::Construct_637a80);
NFS_DIAGNOSTIC_CODE(0x00637a80, nfs::message::Construct_637a80);
NFS_BIND_CODE(0x00637c30, nfs::message::Bind_637c30);
NFS_DIAGNOSTIC_CODE(0x00637c30, nfs::message::Bind_637c30);
NFS_BIND_CODE(0x00637e70, nfs::message::Destruct_637e70);
NFS_DIAGNOSTIC_CODE(0x00637e70, nfs::message::Destruct_637e70);
NFS_BIND_CODE(0x00637f20,
            nfs::message::Destruct_637f20<NFS_COPY_LOCATION(rdata_008A6A14, 0x10), 0x00405000u, 0x1cu>);
NFS_DIAGNOSTIC_CODE(0x00637f20,
            nfs::message::Destruct_637f20<NFS_COPY_LOCATION(rdata_008A6A14, 0x10), 0x00405000u, 0x1cu>);
NFS_BIND_CODE(0x00637fb0,
            nfs::message::Destruct_637f20<NFS_COPY_LOCATION(rdata_008A6A2C, 0x10), 0x004038e0u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x00637fb0,
            nfs::message::Destruct_637f20<NFS_COPY_LOCATION(rdata_008A6A2C, 0x10), 0x004038e0u, 0x8u>);
NFS_BIND_CODE(0x00638040, nfs::message::Destruct_638040);
NFS_DIAGNOSTIC_CODE(0x00638040, nfs::message::Destruct_638040);
NFS_BIND_CODE(0x00638160, nfs::message::Destruct_638160);
NFS_DIAGNOSTIC_CODE(0x00638160, nfs::message::Destruct_638160);
NFS_BIND_CODE(0x00638200, nfs::message::Destruct_638200);
NFS_DIAGNOSTIC_CODE(0x00638200, nfs::message::Destruct_638200);
NFS_BIND_CODE(0x00638850, nfs::message::Destruct_638850);
NFS_DIAGNOSTIC_CODE(0x00638850, nfs::message::Destruct_638850);
NFS_BIND_CODE(0x00638ad0, nfs::message::Destruct_638ad0);
NFS_DIAGNOSTIC_CODE(0x00638ad0, nfs::message::Destruct_638ad0);
