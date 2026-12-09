#include "game/attrib/database/lua_array_argument_text.h"
#include "game/lua/bindings/registry_lifecycle.h"
#include "game/lua/input/parser_value_workspace.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/library/argument_validation.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/math/scalar/integer_conversion.h"
// 0x0061BF00 -- what LuaAttribArrayInfo answers when Lua indexes it.
//
// The metatable is put on eight bytes of userdata by 0x00618DD0 (see
// luaarrayinfo.cpp): the object at +0x00 and the key at +0x04. Indexing that
// userdata means one of two things, and which one is decided by the kind of
// the second Lua argument rather than by its spelling: a number picks the
// element at that position, and the one name "Count" answers the length.
// Anything else answers nothing at all, which in Lua means the metamethod
// leaves the stack as it found it and says so with a nought.

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
EntryCursor* NFS_THISCALL HandleFindCursor(CollectionHandle* self, EntryCursor* result, unsigned key);
unsigned NFS_THISCALL CursorGetCount(EntryCursor* self);
void NFS_THISCALL CursorRelease(EntryCursor* self);
void NFS_THISCALL PushAttributeInfo_618dd0(void* self, void* request, unsigned char plain);
}  // namespace nfs::attrib
namespace nfs::lua {
}  // namespace nfs::lua
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// One entry of the Lua stack is eight bytes: the kind at +0x00 and the value
// at +0x04. Kind 3 is a number and holds it there as a float; kind 4 is text
// and holds a pointer to an object whose characters start at +0x10.
constexpr unsigned kKindNumber = 3u;
constexpr unsigned kKindText = 4u;
constexpr unsigned kEntryBytes = 8u;
constexpr unsigned kValueAt = 0x4u;
constexpr unsigned kCharsAt = 0x10u;

// The state: the top of the stack at +0x08, the bottom of the running call's
// frame at +0x0C. The first argument of the call sits at the bottom, so the
// second is one entry past it.
constexpr unsigned kTopAt = 0x8u;
constexpr unsigned kBaseAt = 0xcu;

// The userdata: the object at +0x00 and the key at +0x04. The handle the
// cursor is opened on sits four bytes into the object.
constexpr unsigned kObjectAt = 0x0u;
constexpr unsigned kKeyAt = 0x4u;
constexpr unsigned kHandleAt = 0x4u;

constexpr auto kArrayInfoName = NFS_DATA_LOCATION(rdata_008A475C);  // "LuaAttribArrayInfo"
constexpr auto kCountName = NFS_DATA_LOCATION(rdata_008A47F0);      // "Count"
constexpr auto kZeroCell = NFS_DATA_LOCATION(sharedFloatZero);       // 0.0f

// 0x00615AA0 and 0x00619180 -- ours, cdecl, three arguments each: the
// userdata of a named metatable, and the complaint about an argument that is
// not it. The complaint does not return.

// 0x004546C0, 0x00452D40 and 0x00452BD0 -- ours, by address because the
// original calls them by address.
using FindCursorFn = decltype(HandleFindCursor);
using GetCountFn = decltype(CursorGetCount);
using ReleaseFn = decltype(CursorRelease);

// 0x00607EE0 and 0x00614C50 -- ours, cdecl, two arguments each: an entry
// resolved down to the one that really holds a number, and text made out of a
// number in place. The first answers null when the entry is neither.

// 0x00460D20 -- ours, as nfs::str::Compare; cdecl, two arguments, and
// nought when the two agree.
using CompareFn = int(const char* left, const char* right);

// 0x00618DD0 -- ours, thiscall, two stack arguments: one element of the walk
// handed back to Lua. The request is sixteen bytes; its fourth word is the
// position, which is why the struct below has one.
using PushInfoFn = void NFS_THISCALL(void* self, void* request,
                                     unsigned char plain);

struct Request {
    void* state;
    void* object;
    EntryCursor* cursor;
    int position;
};


// The entry the second argument of the call names, or null when the frame
// does not reach that far.
void* SecondArgument(void* state) {
    unsigned char* const entry =
        At<unsigned char*>(state, kBaseAt) + kEntryBytes;
    if (entry >= At<unsigned char*>(state, kTopAt) || entry == nullptr) {
        return nullptr;
    }
    return entry;
}

// That entry once text spelling a number has been turned into one. Null means
// the argument is neither a number nor text that reads as one. The original
// asks this twice -- once to choose the branch and once for the value -- and
// the second answer is the one it reads, so both calls stand here too.
void* NumberOfSecond(void* state, void* scratch) {
    void* const entry = SecondArgument(state);
    if (entry == nullptr) {
        return nullptr;
    }
    if (At<unsigned>(entry, 0x0) == kKindNumber) {
        return entry;
    }
    return ::nfs::lua::ParserValueWorkspace::ResolveNumber(
        static_cast<::nfs::lua::Value*>(entry), static_cast<::nfs::lua::Value*>(scratch));
}

// The characters of the second argument, making text out of a number in
// place when it is one. The validity of the entry is asked again here because
// the original asks it again (0x0061C02E); nothing between the two moves the
// stack.
const char* TextOfSecond(void* state, void* entry) {
    if (entry >= At<unsigned char*>(state, kTopAt) || entry == nullptr) {
        return nullptr;
    }
    if (At<unsigned>(entry, 0x0) != kKindText &&
        ::nfs::lua::ScalarTextConversion::ConvertNumber(static_cast<::nfs::lua::ValueStack*>(state), reinterpret_cast<::nfs::lua::Value*>(entry)) == 0) {
        return nullptr;
    }
    return reinterpret_cast<const char*>(At<unsigned char*>(entry, kValueAt) +
                                         kCharsAt);
}

// Nothing at the position asked for: a nought written where the top points,
// and the top moved on by one entry.
void PushNil(void* state) {
    unsigned char* const top = At<unsigned char*>(state, kTopAt);
    At<unsigned>(top, 0x0) = 0u;
    At<unsigned char*>(state, kTopAt) = top + kEntryBytes;
}

}  // namespace

// 0x0061BF00, cdecl, one stack argument, bare `ret`.
//
// One answer means one value on the Lua stack, no answer means none. The
// three ways out are the original's three: the element at a position, a nil
// when the position is below the first, and the length under the name
// "Count". Everything else releases the cursor and says nothing.
//
// The position Lua names is one-based and the walk is not, which is the
// `dec eax` at 0x0061BFC7; a position of nought therefore lands below the
// first element and answers nil rather than the last one.
//
// The length is read out of the cursor as an unsigned and handed to Lua as a
// float, which is the `fild`/`fadd` pair at 0x0061C07C -- MSVC's unsigned
// widening, not a signed one.
int ArrayInfoIndex_61bf00(void* state) {
    void* info = ::nfs::lua::UserDataBindings::MatchType(static_cast<::nfs::lua::ValueStack*>(state), 1, Text(NFS_LOCATION_ADDRESS(kArrayInfoName)));
    if (info == nullptr) {
        ::nfs::lua::LibraryArgumentValidation::RejectArgument(static_cast<::nfs::lua::ValueStack*>(state), 1, LuaArrayArgumentTypeError());
        // The original reads the userdata below whether or not it got one:
        // the complaint does not return. The barrier is there because the
        // branch above proves the pointer nought to GCC, which is then free
        // to fold the read and everything after it away.
        info = ::nfs::Opaque(info);
    }

    EntryCursor cursor;
    ::nfs::Named<FindCursorFn>(&::nfs::attrib::HandleFindCursor)(
        reinterpret_cast<CollectionHandle*>(
            At<unsigned char*>(info, kObjectAt) + kHandleAt),
        &cursor, At<unsigned>(info, kKeyAt));

    unsigned scratch[2];
    int answer = 0;

    if (NumberOfSecond(state, scratch) != nullptr) {
        void* const number = NumberOfSecond(state, scratch);
        const float named = number != nullptr
                                ? At<float>(number, kValueAt)
                                : Global<const float>(NFS_LOCATION_ADDRESS(kZeroCell));
        const int position = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(named)) - 1;
        if (position < 0) {
            PushNil(state);
        } else {
            Request request;
            request.state = state;
            request.object = At<void*>(info, kObjectAt);
            request.cursor = &cursor;
            request.position = position;
            ::nfs::Named<PushInfoFn>(&::nfs::attrib::PushAttributeInfo_618dd0)(
                lua::BindingRegistryStorage(), &request, 1u);
        }
        answer = 1;
    } else {
        void* const entry = SecondArgument(state);
        const unsigned kind =
            entry != nullptr ? At<unsigned>(entry, 0x0) : 0u;
        if (entry != nullptr &&
            (kind == kKindText || kind == kKindNumber) &&
            ::nfs::Named<CompareFn>(&::nfs::str::Compare)(TextOfSecond(state, entry),
                                                  Text(NFS_LOCATION_ADDRESS(kCountName))) == 0) {
            const unsigned count =
                ::nfs::Named<GetCountFn>(&::nfs::attrib::CursorGetCount)(&cursor);
            unsigned char* const top = At<unsigned char*>(state, kTopAt);
            At<float>(top, kValueAt) = static_cast<float>(count);
            At<unsigned>(top, 0x0) = kKindNumber;
            At<unsigned char*>(state, kTopAt) = top + kEntryBytes;
            answer = 1;
        }
    }

    ::nfs::Named<ReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
    return answer;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0061bf00, nfs::attrib::ArrayInfoIndex_61bf00);
NFS_DIAGNOSTIC_CODE(0x0061bf00, nfs::attrib::ArrayInfoIndex_61bf00);
