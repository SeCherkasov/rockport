#include "game/frontend/language/language_services.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/net/accounts/personarecord.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
long double NFS_THISCALL PercentOfBothGroups_791cc0(void* self);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13
// The 0x224-byte persona record (the one 0x00799C10 copies out, see
// net/textrequests.cpp) and a frontend ask for it; next to
// net/personarecord.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void InitializePersonaBlock(volatile PersonaBlock& block) {
    for (auto& header : block.field_00) {
        header = 0;
    }
    for (auto& entry : block.field_20) {
        for (auto& word : entry.field_00) {
            word = 0;
        }
    }
}

}  // namespace

// 0x0051A2F0, 263 bytes. Constructor of the persona record: for each of
// the three blocks at +0x10, +0xC0 and +0x170 eight words are cleared and
// three 0x30-byte entries behind them (+0x30, +0xE0, +0x190) are built by
// constructor at 0x0050E0D0, which clears only the first five words of
// each entry. The unwind destructor at 0x0050E0F0 has no effect.

void* NFS_THISCALL Construct_51a2f0(void* self) {
    auto* const record = static_cast<volatile PersonaRecord*>(self);
    InitializePersonaBlock(record->field_10);
    InitializePersonaBlock(record->field_c0);
    InitializePersonaBlock(record->field_170);
    record->field_220 = 0;
    record->field_00 = 0;
    return self;
}

// 0x007B4C50, 279 bytes. Called from the race-mode screen 0x007BA7C0 with
// that screen in ecx. A persona record is built on the stack (0x0051A2F0,
// 0x224 bytes -- the size 0x00799C10 copies into it) and the 'user'
// request is posted on the singleton 0x00796D30 answers (0x00799C10 with
// the record, the callback 0x007A3350 and the screen). A negative answer
// dismisses the dialog +0x13C (0x0056C6E0) and opens a new one
// (0x00598970, text 0xF77B0D99). Zero asks the record for its count
// (0x00791B00 with 3): below 20 `out` gets 0, otherwise the x87 answer of
// 0x00791CC0 truncated by _ftol2 (0x007C4B80). The record is destroyed
// (0x00527F80) and the answer returned, zero on the zero path. The EH
// frame only unwinds. Thiscall, `ret 0x4`.
// 0x0051A2F0 answers in eax; the named seats drop it.
using Plain51a2f0Fn = void* NFS_THISCALL(void* self);
using Ask7b4c50SingletonFn = void*();
using Ask7b4c50DismissFn = void(void* dialog);
using Ask7b4c50DialogFn = void*(void* package, unsigned style,
                                unsigned buttons, unsigned first,
                                unsigned second, unsigned third,
                                const char* text);
using Ask7b4c50CountFn = unsigned NFS_THISCALL(void* self, int which);
using Ask7b4c50ValueFn = long double NFS_THISCALL(void* self);

int NFS_THISCALL Ask_7b4c50(void* self, int* out) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    alignas(4) unsigned char record[0x224];
    ::nfs::CodeAt<Plain51a2f0Fn>(0x0051a2f0u)(record);
    void* const owner = ::nfs::Named<Ask7b4c50SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)();
    const int answer = ::nfs::net::PersonaRecordCache::RequestSelfReply(
        static_cast<::nfs::net::PersonaRecordCache::Storage*>(owner), record,
        CodeAddress<void*>(0x007a3350u), self);
    if (answer != 0) {
        if (answer < 0) {
            void* const dialog = At<void*>(at, 0x13c);
            if (dialog != nullptr) {
                ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
            }
            void* const package = At<void*>(at, 0x10);
            const char* const text =
                ::nfs::frontend::language::LookupText(0xf77b0d99u);
            At<void*>(at, 0x13c) = ::nfs::CodeAt<Ask7b4c50DialogFn>(0x00598970u)(
                package, NFS_AT(sharedZeroSentinel), 1, 0x417b2601u, 0x1fab5998u,
                0x1fab5998u, text);
        }
        return answer;
    }
    if (::nfs::CodeAt<Ask7b4c50CountFn>(0x00791b00u)(record, 3) < 0x14u) {
        *out = 0;
    } else {
        const long double value =
            ::nfs::Named<Ask7b4c50ValueFn>(&::nfs::net::PercentOfBothGroups_791cc0)(record);
        *out = ::nfs::math::IntegerConversion::ToInt32(value);
    }
    return 0;
}

// 0x00535870, 251 bytes. The same request as 0x007B4C50 from the screen
// 0x0054A910 builds: a persona record on the stack (0x0051A2F0), posted on
// the singleton 0x00796D30 answers with the callback 0x00521CE0 and the
// screen (0x00799C10). A negative answer opens a dialog (0x00598970, text
// 0xF77B0D99, arguments 1, 0x417B2601, 1, 1) into +0x3C without dismissing
// an earlier one. Zero asks the record for its count (0x00791B00 with 3):
// below 20 `out` gets 0, otherwise the x87 answer of 0x00791CC0 truncated by
// _ftol2. The record is destroyed (0x00527F80) and the answer returned,
// zero on the zero path. The EH frame only unwinds. Thiscall, `ret 0x4`.
int NFS_THISCALL Ask_535870(void* self, int* out) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    alignas(4) unsigned char record[0x224];
    ::nfs::CodeAt<Plain51a2f0Fn>(0x0051a2f0u)(record);
    void* const owner = ::nfs::Named<Ask7b4c50SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)();
    const int answer = ::nfs::net::PersonaRecordCache::RequestSelfReply(
        static_cast<::nfs::net::PersonaRecordCache::Storage*>(owner), record,
        CodeAddress<void*>(0x00521ce0u), self);
    if (answer != 0) {
        if (answer < 0) {
            void* const package = At<void*>(at, 0x10);
            const char* const text =
                ::nfs::frontend::language::LookupText(0xf77b0d99u);
            At<void*>(at, 0x3c) = ::nfs::CodeAt<Ask7b4c50DialogFn>(0x00598970u)(
                package, NFS_AT(sharedZeroSentinel), 1, 0x417b2601u, 1, 1, text);
        }
        return answer;
    }
    if (::nfs::CodeAt<Ask7b4c50CountFn>(0x00791b00u)(record, 3) < 0x14u) {
        *out = 0;
    } else {
        const long double value =
            ::nfs::Named<Ask7b4c50ValueFn>(&::nfs::net::PercentOfBothGroups_791cc0)(record);
        *out = ::nfs::math::IntegerConversion::ToInt32(value);
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0051A2F0, nfs::net::Construct_51a2f0);
NFS_DIAGNOSTIC_CODE(0x0051A2F0, nfs::net::Construct_51a2f0);
NFS_BIND_CODE(0x007B4C50, nfs::net::Ask_7b4c50);
NFS_DIAGNOSTIC_CODE(0x007B4C50, nfs::net::Ask_7b4c50);
NFS_BIND_CODE(0x00535870, nfs::net::Ask_535870);
NFS_DIAGNOSTIC_CODE(0x00535870, nfs::net::Ask_535870);
