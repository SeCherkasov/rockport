#include "game/net/rooms/request_storage.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x007996B0, 362 bytes. thiscall, three stack arguments, `ret 0xC` at
// 0x007997BE and 0x0079980C. The answer is a byte -- `mov al,1` on the way out
// of the long path and `xor al,al` on the short one.
//
// The object is the head of the ring of records src/game/net/legacy/auxrequests.cpp
// and src/game/net/legacy/playerline.cpp describe: `*this` is the first record and
// the head is the object itself, each record carrying its name at +0x10, a
// word at +0x24C that has to be zero for the record to count, and the text of
// its fields at +0xB4.
//
// The name asked for is compared with our own -- 0x0056E340 picks it out of
// the directory at 0x0091CF90 + 0x134 -- and when it matches, the fields come
// from somewhere else entirely: the 'self' field of the session at +0x38 of
// the singleton 0x00794F80 answers with, offset by 0xAC. A session that is not
// there, a 'self' that is not there, or an empty text all end the body with
// zero.
//
// Whichever text is found, four named fields are read out of it:
//
//   'CN' as a number, into the first argument;
//   'PT', 'PH' and 'PA' as floats, into the three words of the second.
//
// Each is fetched by 0x0083A670 and converted by 0x0083ABC0 or 0x0083C050. The
// original pushes the converter's second argument -- a plain zero -- once,
// before the field name, and leaves it on the stack across the fetch; written
// out, it is the fallback both converters take.
//
// The whole body runs under the guard four bytes into 0x009B441C together with
// the counter at 0x009B4438, and both exits drop both in the same order.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The field names are the game's own strings, not copies of them.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

using SectionFn = void NFS_THISCALL(void* guard);
using InterlockedFn = long NFS_STDCALL(long* counter);
using CompareFn = int(const char* left, const char* right);
using FieldForTagFn = void*(void* session, unsigned tag);
using ReadNumberFn = int(const char* text, int fallback);

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);

void Take() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
}

void Drop() {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

void* RequestOwner() { return ::nfs::net::LobbyCore::Global(); }

}  // namespace

unsigned char NFS_THISCALL ReadFields_7996b0(void* self, const char* wanted,
                                             int* number, float* values) {
    Take();

    const char* const mine = ::nfs::frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134);

    const char* fields = nullptr;
    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(wanted, mine) == 0) {
        if (At<void*>(RequestOwner(), 0x38) != nullptr) {
            void* const found = ::nfs::Named<FieldForTagFn>(&::nfs::net::FieldForTag_840c60)(
                At<void*>(RequestOwner(), 0x38), 0x73656c66u);
            if (found != nullptr) {
                const char* const text =
                    reinterpret_cast<const char*>(found) + 0xac;
                if (*text != '\0') {
                    fields = text;
                }
            }
        }
    } else {
        void* record = At<void*>(self, 0x00);
        while (record != self) {
            if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                    static_cast<const char*>(record) + 0x10, wanted) == 0 &&
                At<int>(record, 0x24c) == 0 &&
                At<unsigned char>(record, 0xb4) != 0) {
                fields = static_cast<const char*>(record) + 0xb4;
                break;
            }
            record = At<void*>(record, 0x00);
        }
    }

    if (fields == nullptr) {
        Drop();
        return 0;
    }

    *number = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008B6FC4, 0x18))), 0);
    values[0] = ::nfs::net::ParameterValueReader::ParseFloat(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008B6FC4, 0x14))),
        0.0f);
    values[1] = ::nfs::net::ParameterValueReader::ParseFloat(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008B6FC4, 0x10))),
        0.0f);
    values[2] = ::nfs::net::ParameterValueReader::ParseFloat(
        ::nfs::net::ParameterLookup::Find(fields, Text(NFS_AT(rdata_008B6FC4, 0xc))),
        0.0f);

    Drop();
    return 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007996b0, nfs::net::ReadFields_7996b0);
NFS_DIAGNOSTIC_CODE(0x007996b0, nfs::net::ReadFields_7996b0);
