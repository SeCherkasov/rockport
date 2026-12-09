#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/nis/sequence_names.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
}  // namespace nfs::camera
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// CopyArrestLine, zAnim.obj.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* object) {
    return *reinterpret_cast<void***>(object);
}

// ---------------------------------------------------------------- 0x0044D770

constexpr auto kArrestGate = [] { return ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u)); };
constexpr auto kArrestOwner = [] { return ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)); };
// a body answering its own
constexpr unsigned kArrestToken = 0x004037e0u;
                                                 // address: a class token
constexpr auto kEightGlobal = NFS_DATA_LOCATION(earlySharedFloatEight);   // 8.0f
constexpr auto kVoiceOwner = NFS_DATA_LOCATION(iceManagerStorage);    // the object's own address

// 0x005D59F0 -- thiscall, one stack word (`ret 0x4`): the cast helper.
using CastFn = void* NFS_THISCALL(void*, const void* token);
// 0x0045DA70 -- cdecl, one stack word; answers on the register stack and the
// answer is used wide (`fmul` follows), so it is taken as a long double.
using RandomFn = long double(float limit);
// 0x00460CA0 -- bStrNCpy, cdecl, three stack words.
using CopyFn = char* (char* out, const char* text, int limit);
// 0x00460BF0 -- bStringHash, cdecl, one stack word.
using StringHashFn = unsigned(const char* text);
// 0x0046E710 -- thiscall, one stack word (`ret 0x4`).


// The twenty-six arrest lines, in the four groups the original dispatches
// between. Every one of them is spelled out where the original spells it: the
// jump tables at 0x0044D994, 0x0044D9A4, 0x0044D9C0, 0x0044D9D8 and
// 0x0044D9F0 are its own, and the arms below follow them entry for entry.
using nis::ArrestLine;
using nis::ArrestName;

}  // namespace

// 0x0044D770. Copies the name of an arrest line into the caller's buffer,
// hashes it and hands the hash to the voice object at 0x008EE320, then clears
// the word the first argument points at.
//
// Two numbers choose the line: a level, truncated out of a virtual call on the
// object behind 0x0092CD7C, and a roll of eight, truncated out of 0x0045DA70
// times the 8.0f at 0x00890DBC. Both go through the CRT's _ftol, and both
// comparisons that follow are unsigned, so a negative level or roll lands on
// the last group and the last name.
//
// The fall-through between the groups is the original's and is reproduced as
// it stands: at level 2 the body copies a name out of the second group, then
// one out of the third, then one out of the fourth, and only the last of the
// three is what gets hashed. Level 3 copies twice. Levels 0 and 1 copy once.
void* CopyArrestLine_44d770(int* out, char* buffer, int limit) {
    int level = 0;
    if (Global<void*>(NFS_LOCATION_ADDRESS(kArrestGate)) != nullptr) {
        void* const holder = Global<void**>(NFS_LOCATION_ADDRESS(kArrestOwner))[0];
        if (holder != nullptr) {
            void* const cast = ::nfs::CodeAt<CastFn>(0x005d59f0u)(
                At<void*>(holder, 0x04),
                CodeAddress<const void*>(kArrestToken));
            if (cast != nullptr) {
                const long double value =
                    reinterpret_cast<long double NFS_THISCALL (*)(void*)>(
                        VtableOf(cast)[1])(cast);
                level = ::nfs::math::IntegerConversion::ToInt32(value);
            }
        }
    }

    const int roll = ::nfs::math::IntegerConversion::ToInt32(::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(0.99f) *
                                        Global<const float>(NFS_LOCATION_ADDRESS(kEightGlobal)));

    const unsigned step = static_cast<unsigned>(level);
    const unsigned pick = static_cast<unsigned>(roll);
    const char* name = nullptr;

    if (step <= 1u) {
        switch (pick) {
            case 0u: name = ArrestName(ArrestLine::M01); break;
            case 1u: name = ArrestName(ArrestLine::M16); break;
            case 2u: name = ArrestName(ArrestLine::F02); break;
            case 3u: name = ArrestName(ArrestLine::F18); break;
            case 4u: name = ArrestName(ArrestLine::M01b); break;
            case 5u: name = ArrestName(ArrestLine::M16b); break;
            case 6u: name = ArrestName(ArrestLine::F02b); break;
            default: name = ArrestName(ArrestLine::F18b); break;
        }
        ::nfs::CodeAt<CopyFn>(0x00460ca0u)(buffer, name, limit);
    } else {
        bool fourth = true;
        bool checked = true;
        if (step == 2u) {
            switch (pick) {
                case 0u:
                case 1u: name = ArrestName(ArrestLine::M04); break;
                case 2u:
                case 3u: name = ArrestName(ArrestLine::F23); break;
                case 4u:
                case 5u: name = ArrestName(ArrestLine::M04b); break;
                default: name = ArrestName(ArrestLine::F23b); break;
            }
            ::nfs::CodeAt<CopyFn>(0x00460ca0u)(buffer, name, limit);
        }
        if (step == 2u || step == 3u) {
            switch (pick) {
                case 0u: name = ArrestName(ArrestLine::M07); checked = false; break;
                case 1u: name = ArrestName(ArrestLine::M14); checked = false; break;
                case 2u:
                case 3u: name = ArrestName(ArrestLine::F14); break;
                case 4u: name = ArrestName(ArrestLine::M07b); checked = false; break;
                case 5u: name = ArrestName(ArrestLine::M14b); checked = false; break;
                default: name = ArrestName(ArrestLine::F14b); break;
            }
            ::nfs::CodeAt<CopyFn>(0x00460ca0u)(buffer, name, limit);
        }
        if (checked && pick > 6u) {
            name = ArrestName(ArrestLine::F07b);
            fourth = false;
        }
        if (fourth) {
            switch (pick) {
                case 0u: name = ArrestName(ArrestLine::M06); break;
                case 1u: name = ArrestName(ArrestLine::M19); break;
                case 2u: name = ArrestName(ArrestLine::F06); break;
                case 3u: name = ArrestName(ArrestLine::F07); break;
                case 4u: name = ArrestName(ArrestLine::M06b); break;
                case 5u: name = ArrestName(ArrestLine::M19b); break;
                default: name = ArrestName(ArrestLine::F06b); break;
            }
        }
        ::nfs::CodeAt<CopyFn>(0x00460ca0u)(buffer, name, limit);
    }

    void* const answer = reinterpret_cast<void*>(reinterpret_cast<::nfs::camera::ICEManager*>(NFS_LOCATION_ADDRESS(kVoiceOwner))->FindGroupPayload(
        ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(buffer)));
    *out = 0;
    return answer;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044d770, nfs::anim::CopyArrestLine_44d770);
NFS_DIAGNOSTIC_CODE(0x0044d770, nfs::anim::CopyArrestLine_44d770);
