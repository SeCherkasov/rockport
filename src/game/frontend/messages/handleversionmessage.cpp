#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::race {
}  // namespace nfs::race



// HandleVersionMessage, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00572FF0 -- cdecl, one argument, `ret`.
using TranslateFn = unsigned(unsigned raw);
// 0x0056DBA0 -- three bytes, a bare `ret 8`: thiscall with two stack
// arguments and nothing in it.
using NoteFn = void NFS_THISCALL(void* owner, int zero, unsigned value);
// 0x004519D0 HashString -- cdecl, one argument, `ret`.
using HashFn = unsigned(const char* text);
// 0x005FB710 -- thiscall, one stack argument, `ret 4`.
using FindFn = void* NFS_THISCALL(void* owner, unsigned key);
// 0x005FAB40 -- thiscall, no stack arguments, `ret`.
// 0x005DCA70 -- thiscall, two stack arguments, `ret 8`, answer in al.
using CompareFn = unsigned char NFS_THISCALL(void* owner, void* value,
                                             int kind);
// 0x00525940 -- thiscall, four stack arguments, `ret 0x10`.
using PushScreenFn = void NFS_THISCALL(void* owner, const char* screen,
                                       int a, int b, int c);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00532650 -- slot 11 of 0x0089C428: the handler for message 0x0C407210.
//
// Five stack arguments and `ret 0x14`, and `ecx` is never read, so the handler
// takes everything it uses off the stack; it is declared stdcall for that
// reason. Only the second argument -- the message id -- and the fourth are
// used, and every other message is dropped on the floor.
//
// The fourth argument is translated by 0x00572FF0 and handed to 0x0056DBA0,
// which in the retail image is three bytes of `ret 8` and does nothing at all.
// Then the part at +0xA8 of what 0x0091CF90 points through and its +0x10 is
// run, and its +0xAC is asked for bit 14.
//
// With that bit clear, the version held under the key `1.2.3` in the table at
// 0x0091E004 is compared against kind 2, and the answer of that comparison is
// the one thing carried past this point. With the bit set the answer is no
// without asking.
//
// What the answer gates is the screen push at the end: it happens when the
// byte at +0xB0 of the same part is not 0x10 and the comparison said no.
// 0x0091E00C's +0x110 is set on the way, and 0x0091CADC is the owner the
// screen is pushed onto.
// ---------------------------------------------------------------------------
void NFS_STDCALL HandleVersionMessage_532650([[maybe_unused]] void* sender,
                                             unsigned message,
                                             [[maybe_unused]] int third,
                                             unsigned raw,
                                             [[maybe_unused]] int fifth) {
    if (message != 0x0c407210u) {
        return;
    }

    const unsigned translated = ::nfs::CodeAt<TranslateFn>(0x00572ff0u)(raw);
    ::nfs::CodeAt<NoteFn>(0x0056dba0u)(NFS_OBJ(bss_0091CF90, .field_00), 0, translated);

    void* const part = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    CareerSettings::ResumeCareer(
        reinterpret_cast<CareerSettings*>(static_cast<unsigned char*>(part) + 0xa8));

    unsigned char matched = 0;
    void* const owner = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    if (((At<unsigned>(owner, 0xac) >> 14) & 1) == 0) {
        void* const table = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
        const unsigned key = ::nfs::Named<HashFn>(&::nfs::HashString)(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089DA50)));
        void* const entry = reinterpret_cast<::nfs::race::RaceDatabase*>(table)->FindByEventHash(__builtin_bit_cast(unsigned, key));
        void* const value = reinterpret_cast<void*>(reinterpret_cast<const ::nfs::race::RaceParameters*>(entry)->EventHash());
        matched = ::nfs::CodeAt<CompareFn>(0x005dca70u)(table, value, 2) != 0
                      ? 1
                      : 0;
    }

    void* const again = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    if (At<unsigned char>(again, 0xb0) == 0x10) {
        return;
    }
    if (matched != 0) {
        return;
    }

    At<unsigned char>(static_cast<void*>(::nfs::attrib::GameplayManager::Current()), 0x110) = 1;
    ::nfs::frontend::ScreenPackageStack::SwitchAs<PushScreenFn>(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<const char*>(NFS_AT(rdata_0089D1F0)),
        0, 0, 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00532650, nfs::frontend::HandleVersionMessage_532650);
NFS_DIAGNOSTIC_CODE(0x00532650, nfs::frontend::HandleVersionMessage_532650);
