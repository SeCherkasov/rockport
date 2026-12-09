#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/sim/registered_interface.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/messages/raceovermessage.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
}  // namespace nfs::frontend
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep09 {
}  // namespace nfs::sweep09



// RequestRaceOverMessage, zFe2.obj.

// RaceOverMessage::RequestRaceOverMessage from zFe2.obj: the text shown to
// a player whose race is over.

namespace nfs::frontend {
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

// 0x0058BD10, 1 097 bytes. Slot 16 of vtable 0x008A2070, thiscall, one
// stack word (the player), `ret 0x4`. Sets +0x8, then takes the racer info
// (GRaceStatus::GetRacerInfo 0x005E8B20, `ret 0x4`, with the player's slot
// +0x4), its time (GTimer::GetTime 0x005DDEC0 on +0x14C), the time limit
// (0x005FC260 on the race parameters) and GetRankPlayersByPoints
// (0x005FBF50, al widened) -- all three stored as floats.
//
// The racer's keyed node (UTL _KeyedNode::Search 0x005D51F0, cdecl: begin
// 0x0092FEB4, end begin + 8 * 0x0092FEBC, key = the info's first word;
// a zero key or a miss gives a null object whose +0x4 is read anyway) is
// asked for the 0x004040E0 interface (_IList::Find 0x005D59F0, `ret 0x4`);
// its slot +0x7C gives the flag that, when set, only sets +0x9.
//
// Otherwise, by the info's bytes: +0x1E / +0x1D -- the player's slot +0x20
// part's list gives the 0x005650B0 interface and its slot +0x4 shows the
// string of 0x7449D26D / 0x4BA0D22F (SearchForString 0x0056BB80, key in
// edx, 0x9BB9CCC3 on a miss); +0x1C -- "%s\n%s" (0x008A0DA4) of the strings
// 0x82E4DAFD and 0x1B59940C into 0x40 bytes (bSNPrintf 0x004647E0).
// Then the time-limit case: limit > 0x00890968 (mask 0x41, jne), time >
// limit (the same), rank == 0x00890968 (fucompp, mask 0x44, jp) and not
// (race kind 8 of 0x005FAA20 with byte +0x20): the limit is printed as a
// timer (Timer::Timer 0x0051A0A0, Timer::PrintToString 0x006547A0 with 4)
// into a buffer nobody reads, and 0x005790E0 (thiscall, `ret 0x4`, out
// word) on the slot +0x20 part shows GetTranslatedString(0x556ED1B2)
// (0x0056BC60, cdecl) with 0x9D73BC15. Else a challenge race
// (0x00404AC0) without +0x20 shows "%s\n%s" of 0x82E4DAFD and 0xF8ED7926
// (translated in reverse order); else the time is printed, the position
// hash (0xEAC720D3 when +0x10 > 1 and equals GetRacerCount 0x005DBEF0,
// else the table 0x008F3C1C at +0x10) is translated and joined with the
// time formatted by the string 0xC2878EBC. Every message goes out through
// slot +0x4 (text, 0, 0x8AB83EDB, 0, 0, 5).
//
// Last, when "Pause_Main.fng" (0x00897464) is pushed (cFEng::IsPackagePushed
// 0x00516B50, `ret 0x4`, on 0x0091CADC) an 8-byte EUnPause (operator new
// 0x00627400, constructor 0x00625870) is sent. The EH frame only frees a
// half-built event.
using Ask58bd10Fn = unsigned NFS_THISCALL(void* object);
using Info58bd10Fn = unsigned char* NFS_THISCALL(void* status,
                                                 unsigned racer);
using Time58bd10Fn = float NFS_THISCALL(void* timer);
using Search58bd10Fn = unsigned*(unsigned* begin, unsigned* end,
                                 unsigned key);
using Find58bd10Fn = void* NFS_THISCALL(void* list, unsigned iid);
using Flag58bd10Fn = bool NFS_THISCALL(void* object);
using String58bd10Fn = const char* NFS_REGPARM3(unsigned unused_eax,
                                                unsigned key);
using Format58bd10Fn = int(char* buffer, int size, const char* format, ...);
using Part58bd10Fn = void* NFS_THISCALL(void* player);
using Show58bd10Fn = void NFS_THISCALL(void* object, const char* text,
                                       int first, unsigned hash, int second,
                                       int third, int kind);
using Timer58bd10Fn = void NFS_THISCALL(int* timer, float seconds);
using Print58bd10Fn = void NFS_THISCALL(int* timer, char* text, int flags);
using Translate58bd10Fn = const char*(unsigned hash);
using Challenge58bd10Fn = bool();
using Count58bd10Fn = int NFS_THISCALL(void* status);
using Pushed58bd10Fn = bool NFS_THISCALL(void* feng, const char* package);
using New58bd10Fn = void*(unsigned size);

namespace {

// SearchForString with the 0x9BB9CCC3 fallback.
[[gnu::always_inline]] inline const char* String_58bd10(unsigned key) {
    const char* text = ::nfs::CodeAt<String58bd10Fn>(0x0056bb80u)(0, key);
    if (text == nullptr) {
        text = ::nfs::CodeAt<String58bd10Fn>(0x0056bb80u)(0, 0x9bb9ccc3u);
    }
    return text;
}

[[gnu::always_inline]] inline void Show_58bd10(void* object,
                                               const char* text) {
    Slot<Show58bd10Fn>(object, 0x4)(object, text, 0, 0x8ab83edbu, 0, 0, 5);
}

}  // namespace

void NFS_THISCALL RequestRaceOverMessage_58bd10(void* self, void* player) {
    // `self` is the part at +0x30: this body stands only in the table
    // 0x008A20AC, which the constructor at 0x0059E0F0 plants at +0x30.
    auto* const raceovermessage = reinterpret_cast<RaceOverMessage*>(
        static_cast<unsigned char*>(self) - 0x30);
    raceovermessage->field_38 = 1;
    unsigned char* const info = ::nfs::CodeAt<Info58bd10Fn>(0x005e8b20u)(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()), Slot<Ask58bd10Fn>(player, 0x4)(player));
    volatile float time_slot =
        ::nfs::CodeAt<Time58bd10Fn>(0x005ddec0u)(info + 0x14c);
    volatile float limit_slot = static_cast<float>(reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968))->Read<float>(0x7585f041u));
    const int ranked = (reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968))->ReadFlag(0x5ec1880fu, 9u) != 0)
                           ? 1
                           : 0;
    volatile float rank_slot = static_cast<float>(ranked);

    void* object = ::nfs::Opaque<void*>(nullptr);
    const unsigned key = At<unsigned>(info, 0x0);
    if (key != 0) {
        unsigned* const begin = Global<unsigned*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        unsigned* const node = ::nfs::CodeAt<Search58bd10Fn>(0x005d51f0u)(
            begin, begin + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 2, key);
        if (node != nullptr) {
            object = reinterpret_cast<void*>(node[1]);
        }
    }
    bool wheel = false;
    void* const found =
        ::nfs::Named<Find58bd10Fn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4),
                                          CodeAddress(0x004040e0u));
    if (found != nullptr) {
        wheel = Slot<Flag58bd10Fn>(found, 0x7c)(found);
    }
    bool kind8 = false;
    unsigned char* const status = Global<unsigned char*>(::nfs::race::PublishedRaceStatus::Address());
    if (status != nullptr && At<void*>(status, 0x1968) != nullptr &&
        static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(status, 0x1968))->RaceType()) == 8 &&
        At<unsigned char>(info, 0x20) != 0) {
        kind8 = true;
    }

    if (wheel) {
        raceovermessage->field_39 = 1;
    } else if (At<unsigned char>(info, 0x1e) != 0 ||
               At<unsigned char>(info, 0x1d) != 0) {
        const unsigned hash =
            At<unsigned char>(info, 0x1e) != 0 ? 0x7449d26du : 0x4ba0d22fu;
        void* const part = Slot<Part58bd10Fn>(player, 0x20)(player);
        void* const target = ::nfs::Named<Find58bd10Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(part, 0x4), CodeAddress(0x005650b0u));
        if (target != nullptr) {
            Show_58bd10(target, String_58bd10(hash));
        }
    } else if (At<unsigned char>(info, 0x1c) != 0) {
        const char* const second = String_58bd10(0x1b59940cu);
        const char* const first = String_58bd10(0x82e4dafdu);
        char text[0x40];
        ::nfs::Named<Format58bd10Fn>(&::nfs::memory::Format_4647e0)(
            text, 0x40, reinterpret_cast<const char*>(NFS_AT(twoLineTextFormat)), first,
            second);
        void* const part = Slot<Part58bd10Fn>(player, 0x20)(player);
        void* const target = ::nfs::Named<Find58bd10Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(part, 0x4), CodeAddress(0x005650b0u));
        if (target != nullptr) {
            Show_58bd10(target, text);
        }
    } else {
        const float zero = NFS_OBJ(sharedFloatZero);
        const float limit = limit_slot;
        const float time = time_slot;
        const float rank = rank_slot;
        if (limit > zero && time > limit && rank == zero && !kind8) {
            int timer;
            char unused[0x30];
            ::nfs::CodeAt<Timer58bd10Fn>(0x0051a0a0u)(&timer, limit);
            ::nfs::CodeAt<Print58bd10Fn>(0x006547a0u)(&timer, unused, 4);
            void* target;
            void* const part = Slot<Part58bd10Fn>(player, 0x20)(player);
            if (static_cast<::nfs::sim::RegisteredInterface*>(part)->FindAndPublishKey(
                ::nfs::CodeAddress(0x005650b0u), &target)) {
                const char* const text =
                    CodeAt<Translate58bd10Fn>(0x0056bc60u)(0x556ed1b2u);
                Slot<Show58bd10Fn>(target, 0x4)(target, text, 0,
                                                0x9d73bc15u, 0, 0, 5);
            }
        } else if (CodeAt<Challenge58bd10Fn>(0x00404ac0u)() &&
                   At<unsigned char>(info, 0x20) == 0) {
            const char* const second =
                CodeAt<Translate58bd10Fn>(0x0056bc60u)(0xf8ed7926u);
            const char* const first =
                CodeAt<Translate58bd10Fn>(0x0056bc60u)(0x82e4dafdu);
            char text[0x40];
            ::nfs::Named<Format58bd10Fn>(&::nfs::memory::Format_4647e0)(
                text, 0x40, reinterpret_cast<const char*>(NFS_AT(twoLineTextFormat)),
                first, second);
            void* target;
            void* const part = Slot<Part58bd10Fn>(player, 0x20)(player);
            if (static_cast<::nfs::sim::RegisteredInterface*>(part)->FindAndPublishKey(
                ::nfs::CodeAddress(0x005650b0u), &target)) {
                Show_58bd10(target, text);
            }
        } else {
            int timer = ::nfs::math::IntegerConversion::ToInt32(
                static_cast<long double>(time_slot) *
                    NFS_OBJ(sharedFloat4000) +
                NFS_OBJ(sharedGeneralHalf));
            char clock[0x10];
            ::nfs::CodeAt<Print58bd10Fn>(0x006547a0u)(&timer, clock, 4);
            const int count =
                ::nfs::race::RaceStatus::ReadRacerCount(static_cast<const ::nfs::race::RaceStatus*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address())));
            const int position = At<int>(info, 0x10);
            unsigned hash;
            if (position > 1 && position == count) {
                hash = 0xeac720d3u;
            } else {
                hash = ::nfs::OpaqueAt<unsigned>(
                    NFS_AT(data_008F3C1C))[At<int>(info, 0x10)];
            }
            const char* const format = String_58bd10(0xc2878ebcu);
            char line[0x20];
            ::nfs::Named<Format58bd10Fn>(&::nfs::memory::Format_4647e0)(line, 0x20, format, clock);
            const char* const place =
                CodeAt<Translate58bd10Fn>(0x0056bc60u)(hash);
            char text[0x40];
            ::nfs::Named<Format58bd10Fn>(&::nfs::memory::Format_4647e0)(
                text, 0x40, reinterpret_cast<const char*>(NFS_AT(twoLineTextFormat)),
                place, line);
            void* target;
            void* const part = Slot<Part58bd10Fn>(player, 0x20)(player);
            if (static_cast<::nfs::sim::RegisteredInterface*>(part)->FindAndPublishKey(
                ::nfs::CodeAddress(0x005650b0u), &target)) {
                Show_58bd10(target, text);
            }
        }
    }

    if (::nfs::Named<Pushed58bd10Fn>(&::nfs::frontend::NameExists_516b50)(
            NFS_OBJ(publishedFrontendController),
            reinterpret_cast<const char*>(NFS_AT(rdata_00897464)))) {
        void* const event = ::nfs::Named<New58bd10Fn>(&::nfs::memory::BumpAllocate)(0x8);
        if (event != nullptr) {
            ::nfs::frontend::UnpauseEvent::ConstructEntry(event);
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058bd10, nfs::frontend::RequestRaceOverMessage_58bd10);
NFS_DIAGNOSTIC_CODE(0x0058bd10, nfs::frontend::RequestRaceOverMessage_58bd10);
