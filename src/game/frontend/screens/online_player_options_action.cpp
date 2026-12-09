#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/net/sessions/session_settings.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "game/frontend/online/online_player_summary.h"
#include "game/frontend/widgets/feobject.h"
#include "core/fill.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* CopyN(char*, const char*, unsigned);
int Compare(const char*, const char*);
int FormatIgnoringSize(char*, int, const char*, ...);
}
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }
namespace nfs::sweep17 {
int SendMessage_838360(void*, void*, unsigned, void*, void*);
}
namespace nfs::namedentry {
int NFS_THISCALL AddNamedEntry_79d830(void*, const char*);
}
namespace nfs::net {
int NFS_THISCALL RemoveNamedEntry_798270(void*, const char*);
void* NFS_THISCALL ReadRecord_78cf80(void*, void*, void*);
}
namespace nfs::frontend {
void* SingletonAt9b4c08();
void* BuildRecordSummary_513bc0(void*, void*);
void* FieldOfNamed_591e90(const char*);
unsigned FindOrFallback(unsigned);
void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned, unsigned,
                          unsigned, unsigned, ...);
void SelectChildByKey_524920(const char*, const void*, const void*, char);

void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void NFS_THISCALL PostFormatted_5141e0(void*, unsigned, void*);
void ReportCode_513b50(void*, int);
unsigned BitOfIndex_573020(unsigned);

namespace {
typedef unsigned Word __attribute__((may_alias));
template <class T>
volatile T& Field(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(storage) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
char* SelectedName() { return reinterpret_cast<char*>(NFS_AT(bss_0091C39C)); }
void* Address(unsigned word) { return reinterpret_cast<void*>(word); }

// These exact native call packets need opaque EAX from existing void fronts.
// A physical tail bridge makes the reply part of the call's output contract.
unsigned __attribute__((naked, noipa)) SelectReply(
    const char*, const void*, const void*, char) {
    asm volatile("jmp %P0" : : "i"(&SelectChildByKey_524920));
}
unsigned __attribute__((naked, noipa)) ReportReply(void*, int) {
    asm volatile("jmp %P0" : : "i"(&ReportCode_513b50));
}
unsigned NFS_THISCALL __attribute__((naked, noipa)) OpenChallengeReply(
    void*, unsigned char*, void*, void*, char) {
    asm volatile("jmp %P0" : : "i"(&::nfs::frontend::screen_stack_entries::Push));
}

#define ACTION_PACKET_BEGIN \
    "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -8\n\t" \
    "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t" \
    "pushl %%ebx\n\t.cfi_offset 3, -12\n\t" \
    "pushl %%esi\n\t.cfi_offset 6, -16\n\t" \
    "pushl %%edi\n\t.cfi_offset 7, -20\n\t"
#define ACTION_PACKET_END \
    "popl %%edi\n\t.cfi_restore 7\n\t" \
    "popl %%esi\n\t.cfi_restore 6\n\t" \
    "popl %%ebx\n\t.cfi_restore 3\n\t" \
    "popl %%ebp\n\t.cfi_def_cfa 4, 4\n\t.cfi_restore 5\n\tret"
#define POST_FIXED_PREFIX \
    "pushl $0x417b2601\n\tpushl $1\n\tpushl $%c2\n\tpushl %%ebx\n\t" \
    "call %P1\n\t"

// Lookup's actual key remains the eighth Post word, including callback writes.
unsigned __attribute__((naked, noipa)) PostLocalized(
    void*, unsigned, unsigned, unsigned) {
    asm volatile(ACTION_PACKET_BEGIN
        "movl 8(%%ebp), %%ebx\n\tmovl 12(%%ebp), %%esi\n\t"
        "movl 16(%%ebp), %%edi\n\tpushl 20(%%ebp)\n\tcall %P0\n\t"
        "pushl %%eax\n\tpushl %%edi\n\tpushl %%esi\n\t"
        POST_FIXED_PREFIX "addl $32, %%esp\n\t" ACTION_PACKET_END
        : : "i"(&FindOrFallback), "i"(&ShowOneButton_598970),
            "i"(NFS_AT(sharedZeroSentinel)));
}

// The -13 arm retains the name word rather than the lookup's key.
unsigned __attribute__((naked, noipa)) PostJoinFailure(void*) {
    asm volatile(ACTION_PACKET_BEGIN
        "movl 8(%%ebp), %%ebx\n\tpushl $%c3\n\t"
        "pushl $0xe973ea37\n\tcall %P0\n\taddl $4, %%esp\n\t"
        "pushl %%eax\n\tpushl $0x34dc1bec\n\tpushl $0x34dc1bec\n\t"
        POST_FIXED_PREFIX "addl $32, %%esp\n\t" ACTION_PACKET_END
        : : "i"(&FindOrFallback), "i"(&ShowOneButton_598970),
            "i"(NFS_AT(sharedZeroSentinel)), "i"(NFS_AT(bss_0091C39C)));
}

// Format's four actual words become Post's tail. The screen is read only
// after Format returns, as at 0x0054C95D; the text address is recomputed.
unsigned __attribute__((naked, noipa)) PostAlreadyJoined(
    OnlinePlayerOptionsScreen*, char*) {
    asm volatile(ACTION_PACKET_BEGIN
        "movl 8(%%ebp), %%edi\n\tmovl 12(%%ebp), %%esi\n\t"
        "pushl $%c4\n\tpushl $0xa4ca09c8\n\tcall %P0\n\t"
        "addl $4, %%esp\n\tpushl %%eax\n\tpushl $128\n\tpushl %%esi\n\t"
        "call %P3\n\tmovl 16(%%edi), %%ebx\n\t"
        "pushl %%esi\n\tpushl $0x34dc1bec\n\tpushl $0x34dc1bec\n\t"
        POST_FIXED_PREFIX "addl $44, %%esp\n\t" ACTION_PACKET_END
        : : "i"(&FindOrFallback), "i"(&ShowOneButton_598970),
            "i"(NFS_AT(sharedZeroSentinel)), "i"(&::nfs::str::FormatIgnoringSize),
            "i"(NFS_AT(bss_0091C39C)));
}
#undef POST_FIXED_PREFIX
#undef ACTION_PACKET_END
#undef ACTION_PACKET_BEGIN
}  // namespace

void OnlinePlayerOptionsScreen::RefreshSelectedEntry() {
    char saved[0x14];
    ::nfs::ZeroWordsBlock(saved, 4);
    ::nfs::str::CopyN(saved, SelectedName(), 16);
    void* const owner = SingletonAt9b4c08();
    void* const record = ::nfs::net::SessionRecordLookup::FindByKey(owner, SelectedName());
    unsigned char summary[kOnlinePlayerSummaryBytes];
    void* const built = BuildRecordSummary_513bc0(summary, record);
    PublishOnlinePlayerSummary(built);
    ::nfs::str::CopyN(SelectedName(), saved, 16);
}

unsigned OnlinePlayerOptionsScreen::JoinSelectedEntry() {
    if (Global<Word>(NFS_AT(bss_0091C36C)) == 0 ||
        Global<Word>(NFS_AT(bss_0091C37C)) == 0) {
        const unsigned reply = PostLocalized(Field<void*>(this, 0x10),
            0x34dc1becu, 0x34dc1becu, 0x97b25a02u);
        static_cast<volatile unsigned&>(::nfs::frontend::OnlineContactUiState::RefreshPending()) = 1;
        return reply;
    }
    if (Global<Word>(NFS_AT(bss_0091C374)) != 0) {
        char text[0x80];
        ::nfs::ZeroWordsBlock(text, 0x20);
        return PostAlreadyJoined(this, text);
    }
    void* const joiner = ::nfs::sweep04::GetSingleton_79a9e0();
    const int status = ::nfs::namedentry::AddNamedEntry_79d830(joiner, SelectedName());
    if (status == -13) {
        return PostJoinFailure(Field<void*>(this, 0x10));
    }
    if (status == -16 || status == -14) {
        return PostLocalized(Field<void*>(this, 0x10), 0x34dc1becu,
            0x34dc1becu, status == -16 ? 0x89e3b31fu : 0x02ad727fu);
    }
    const unsigned reply = SelectReply(Field<const char*>(this, 0x10),
        Address(0x47ff4e7cu), Address(0xde6eff34u), 1);
    static_cast<volatile unsigned&>(::nfs::frontend::OnlineContactUiState::RefreshPending()) = 1;
    return reply;
}

unsigned OnlinePlayerOptionsScreen::RemoveSelectedEntry() {
    void* const holder = ::nfs::sweep04::GetSingleton_79a9e0();
    ::nfs::net::RemoveNamedEntry_798270(holder, SelectedName());
    unsigned reply = ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))),
        Address(0xf9e94d58u), Global<const char*>(NFS_AT(data_008F32B0)), -1, 0xff);
    static_cast<volatile unsigned&>(::nfs::frontend::OnlineContactUiState::RefreshPending()) = 1;
    const char* const screen = Field<const char*>(this, 0x10);
    if (screen == nullptr) {
        return reply;
    }
    void* const named = LookupName(Global<void*>(NFS_AT(publishedFrontendController)), screen);
    if (named == nullptr) {
        return 0;
    }
    void* const group = FindByMatcher(named, Address(0x47ff4e7cu));
    if (group == nullptr) {
        return 0;
    }
    void* const script = static_cast<FEObject*>(group)->FindScript(Address(0xde6eff34u));
    if (script == nullptr) {
        return 0;
    }
    reply = reinterpret_cast<unsigned>(
        static_cast<FEObject*>(group)->MakeScriptCurrent(script, 0));
    Field<Word>(script, 0x10) = 0;
    return reply;
}

unsigned OnlinePlayerOptionsScreen::RequestSelectedEntryRemoval() {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))),
        Address(0xf9e94d58u), Global<const char*>(NFS_AT(data_008F32B0)), -1, 0xff);
    void* const holder = SingletonAt9b4c08();
    const int status = ::nfs::sweep17::SendMessage_838360(
        Field<void*>(holder, 0xf8), SelectedName(), 2,
        reinterpret_cast<void*>(&OnlinePlayerOptionsScreen::ConfirmEntryRemovalCallback), this);
    if (status == 0) {
        PostFormatted_5141e0(this, 0xed8e446bu, SelectedName());
        int count = Global<int>(NFS_AT(bss_0091C1A8));
        for (unsigned index = 0; static_cast<int>(index) < count; ++index) {
            volatile unsigned char& flag = Global<unsigned char>(
                NFS_AT(bss_0091C22C) + index);
            if (flag != 0) {
                const char* const name = Global<const char*>(
                    NFS_AT(bss_0091C1AC) + index * 4u);
                if (::nfs::str::Compare(name, SelectedName()) == 0) {
                    flag = 0;
                }
            }
            count = Global<int>(NFS_AT(bss_0091C1A8));
        }
        return static_cast<unsigned>(count);
    }
    if (Field<unsigned char>(this, 0xf6) != 0 && status == -108) {
        return static_cast<unsigned>(status);
    }
    return ReportReply(Field<void*>(this, 0x10), status);
}

unsigned OnlinePlayerOptionsScreen::ChallengeSelectedEntry() {
    unsigned char entry[0x84];
    void* const holder = SingletonAt9b4c08();
    ::nfs::net::ReadRecord_78cf80(holder, entry, Address(NFS_AT(bss_0091C340)));
    // The native output scratch has no initialization/failure policy. This
    // compiler output-memory boundary exposes its physical bytes without
    // reading indeterminate C++ values or clearing untouched storage.
    asm volatile("" : "=m"(entry) : : "memory");
    if (Global<Word>(NFS_AT(bss_0091C358)) == 0 ||
        Field<unsigned char>(entry, 0x28) == 0 || Field<Word>(entry, 0x6c) != 0) {
        return PostLocalized(Field<void*>(this, 0x10),
            0xffffffffu, 0xffffffffu, 0xd831eab3u);
    }
    unsigned char request[0x34];
    ::nfs::net::SessionSettings::ConstructNamed(request, 1u, reinterpret_cast<const char*>(entry + 0x28));
    void* const sender = ::nfs::sweep13::GetSingleton_79bac0();
    ::nfs::net::RegistryRuntimePrefix::SendRoomSearch(
        static_cast<::nfs::net::RegistryRuntimePrefix*>(sender), request, nullptr, nullptr);
    PublishSavedPlayerEntry(entry);
    const int index = Field<signed char>(Global<void*>(NFS_AT(bss_0091CF90)), 0xc);
    const unsigned mode = BitOfIndex_573020(static_cast<unsigned>(index));
    return OpenChallengeReply(Global<void*>(NFS_AT(publishedFrontendController)),
        reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089E244)), nullptr, Address(mode), 0);
}

unsigned NFS_THISCALL OnlinePlayerOptionsScreen::ActOnSelectedEntry(
    OnlinePlayerOptionsScreen* self) {
    RefreshSelectedEntry();
    if (FieldOfNamed_591e90(Global<const char*>(NFS_AT(data_008F32B0))) == nullptr) {
        return self->ChallengeSelectedEntry();
    }
    if (Global<Word>(NFS_AT(bss_0091C348)) == 0 &&
        (Global<Word>(NFS_AT(bss_0091C390)) & 0x20000u) == 0) {
        return self->JoinSelectedEntry();
    }
    if (Global<Word>(NFS_AT(bss_0091C37C)) != 0) {
        return self->RemoveSelectedEntry();
    }
    return self->RequestSelectedEntryRemoval();
}
}  // namespace nfs::frontend
