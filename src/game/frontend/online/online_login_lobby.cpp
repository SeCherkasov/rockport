#include "game/net/sessions/online_manager_storage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/legacy/richpresence.h"
#include "game/frontend/online/uionlinelogin.h"

#include "core/hook.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/frontend/screens/onlineloginscreenmanager.h"
#include "game/net/chat/chat_session.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/link/network_link_runtime.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
const char* Host_56e440();
unsigned short Port_56e460();
void NFS_THISCALL CopyUpper_56e4a0(void*, const char*);
void NFS_THISCALL Push_56e300(void*, void*);
void NFS_THISCALL SetIfZero_7412a0(void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void* NFS_THISCALL MemberFor_56e320(void*);
void* NFS_THISCALL MemberFor_56e360(void*);
void* PostLocalisedRecord_598c00(void*, void*, void*, void*, void*, void*,
                              void*, void*, void*, unsigned, ...);
void* PostLocalisedText_598a60(void*, void*, void*, void*, void*, unsigned, ...);
void* ShowOneButton_5989b0(unsigned, unsigned, unsigned, unsigned, unsigned,
                        unsigned, unsigned, ...);
void* SingletonAt9b4c08();
void* Snapshot_50ede0(void*);
}
namespace nfs::net {
int NFS_THISCALL Process_79c3d0(void*);
int NFS_THISCALL FieldIsTwo_78b420(void*);
int NFS_THISCALL ResumePeerSession_79e230(void*);
unsigned NFS_THISCALL Field_78b3a0(void*);
unsigned NFS_THISCALL Index_78b490(void*, unsigned);
unsigned NFS_THISCALL SelectionOrNone_78b380(void*);
unsigned NFS_THISCALL Slot_78b450(void*, unsigned);
bool NFS_THISCALL SendFlag_792d70(void*, unsigned char);
bool NFS_THISCALL SendName_792ef0(void*, const char*);
int NFS_THISCALL StartBuddySession_79e3a0(void*, const char*, const char*, void*, void*);
void* OnceObject_793910();
void* OnceObject_794790();
}
namespace nfs::str {
unsigned Length(const char*);
int Compare(const char*, const char*);
}
namespace nfs::stl { bool NFS_THISCALL FirstWordSet(const unsigned*); }
namespace nfs::sweep04 { void NFS_THISCALL ReleaseLocked_78fdd0(void*); }
namespace nfs::sweep13 { void* GetSingleton_796d30(); }

namespace nfs::frontend {
namespace {
// Borrowed prefixes only. Providers can replace the registry and flow globals.
struct __attribute__((may_alias)) LoginRegistry {
    unsigned char unk_00[0x12c];
    unsigned networkFlags;
    unsigned char unk_130[0x6c];
    int stage;
    unsigned char unk_1a0[0x7c];
    unsigned char connected;
};
struct __attribute__((may_alias)) LoginFlow {
    unsigned unk_00;
    int identityKind;
    unsigned char sendKind;
    unsigned char kind;
    unsigned char unk_0a[2];
    unsigned char retry;
    unsigned char unk_0d;
    unsigned char nameCopied;
    unsigned char credentialsRejected;
    unsigned char nameRejected;
    unsigned char credentialsReady;
};
struct __attribute__((may_alias)) LoginRecord {
    int state;
    unsigned unk_04;
    unsigned keyOrText;
};
// Native's six snapshot words immediately precede the uninitialized key buffer.
// No new empty-string or zero-fill policy is introduced at either boundary.
struct LoginKeyFrame {
    unsigned unk_00[3];
    unsigned snapshot[6];
    char key[0x100];
};
struct FailureRow {
    unsigned first, second, third, fourth;
};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
struct LobbyFailureRow {
    FailureRow keys;
    unsigned unk_10;
};
struct LobbyFailureTable {
    LobbyFailureRow rows[15];
    unsigned unk_12C[4];
};
static_assert(sizeof(FailureRow) == 0x10);
static_assert(offsetof(LobbyFailureRow, unk_10) == 0x10);
static_assert(sizeof(LobbyFailureRow) == 0x14);
static_assert(offsetof(LobbyFailureTable, unk_12C) == 0x12c);
static_assert(sizeof(LobbyFailureTable) == 0x13c);

constexpr LobbyFailureRow LobbyFailure(unsigned description, unsigned unk_10) {
    return {{0x417b2601u, description, 0xffffffffu, 0xffffffffu}, unk_10};
}

NFS_COPY_RDATA(0x0089A354)
constinit const LobbyFailureTable NFS_COPY_NAME(lobbyFailureTable) = {
    {
        LobbyFailure(0xcac20c24u, 1), LobbyFailure(0xcac20c24u, 2),
        LobbyFailure(0xcac20c24u, 3), LobbyFailure(0xcac20c24u, 4),
        LobbyFailure(0xcac20c24u, 5), LobbyFailure(0xcac20c24u, 6),
        LobbyFailure(0xcac20c24u, 7), LobbyFailure(0xcac20c24u, 8),
        LobbyFailure(0x94292dd0u, 9), LobbyFailure(0xcac20c24u, 10),
        LobbyFailure(0xcac20c24u, 11), LobbyFailure(0x406415e3u, 12),
        LobbyFailure(0x406415e3u, 13), LobbyFailure(0x5577a88bu, 14),
        LobbyFailure(0xcac20c24u, 0),
    },
    {},
};
NFS_COPY_ALIAS(rdata_0089A354, lobbyFailureTable, 0x00);
NFS_COPY_ALIAS(rdata_0089A358, lobbyFailureTable, 0x04);
NFS_COPY_ALIAS(rdata_0089A35C, lobbyFailureTable, 0x08);
NFS_COPY_ALIAS(rdata_0089A360, lobbyFailureTable, 0x0c);
#endif

static_assert(offsetof(LoginRegistry, networkFlags) == 0x12c);
static_assert(offsetof(LoginRegistry, stage) == 0x19c);
static_assert(offsetof(LoginRegistry, connected) == 0x21c);
static_assert(offsetof(LoginFlow, identityKind) == 4);
static_assert(offsetof(LoginFlow, credentialsReady) == 0x11);
static_assert(offsetof(LoginRecord, keyOrText) == 8);
static_assert(offsetof(LoginKeyFrame, snapshot) == 0xc);
static_assert(offsetof(LoginKeyFrame, key) == 0x24);
static_assert(sizeof(LoginKeyFrame) == 0x124);

volatile LoginRegistry* Registry() {
    return *reinterpret_cast<LoginRegistry* volatile*>(NFS_AT(bss_0091CF90));
}
volatile LoginFlow* Flow() {
    return *reinterpret_cast<LoginFlow* volatile*>(NFS_AT(bss_0091CA68));
}
void* Settings(const volatile LoginRegistry* registry) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(registry) + 0x134u);
}
void* FreshSettings() { return Settings(Registry()); }
void* Package(UIOnlineLogin* self) {
    return static_cast<volatile UIOnlineLogin*>(self)->packageName;
}
const char* Empty() { return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)); }
void* Word(unsigned value) { return reinterpret_cast<void*>(value); }
bool TestNetwork(const volatile LoginRegistry* registry) {
    return (registry->networkFlags & 0x40u) != 0;
}

// Exact ABI tails transport physical EAX, without assigning semantic returns
// to the existing void providers or widening the bool providers' contracts.
__attribute__((naked, noipa)) unsigned NFS_THISCALL AdvanceReply(void*) {
    asm volatile("jmp %c[target]" : : [target] "i"(&OnlineLoginScreenManager::MoveNext) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL CopyUpperReply(void*, const char*) {
    asm volatile("jmp %c[target]" : : [target] "i"(&CopyUpper_56e4a0) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL SendKindReply(void*, unsigned) {
    asm volatile("jmp %c[target]" : : [target] "i"(&net::SendFlag_792d70) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL SendIdentityReply(void*, const char*) {
    asm volatile("jmp %c[target]" : : [target] "i"(&net::SendName_792ef0) : "memory");
}

#define LOGIN_PUSH(word) "pushl " word "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define LOGIN_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define LOGIN_ESI LOGIN_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define LOGIN_EDI LOGIN_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
#define LOGIN_POP_EDI "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
#define LOGIN_POP_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"

// Both packets must already exist while the singleton providers run. Open uses
// a fresh chat receiver, while ProcessLobbyLogin retains the first chat object.
__attribute__((naked, noipa)) void InstallCancellationAndOpen(UIOnlineLogin*) {
    asm volatile(LOGIN_ESI "movl 8(%%esp), %%esi\n\t"
        LOGIN_PUSH("$0") LOGIN_PUSH("%[cancel]")
        "call %c[core]\n\tmovl %%eax, %%ecx\n\t"
        "call %c[setCancel]\n\t.cfi_adjust_cfa_offset -8\n\t"
        LOGIN_PUSH("$0") LOGIN_PUSH("$0") LOGIN_PUSH("$1")
        LOGIN_PUSH("%[host]") "movb $0, 60(%%esi)\n\t"
        "call %c[core]\n\tmovl %%eax, %%ecx\n\tcall %c[context]\n\t"
        LOGIN_PUSH("%%eax") "call %c[chat]\n\tmovl %%eax, %%ecx\n\tcall %c[open]\n\t"
        ".cfi_adjust_cfa_offset -20\n\t" LOGIN_POP_ESI "ret"
        : : [cancel] "i"(&UIOnlineLogin::CancelConnection), [core] "i"(&net::LobbyCore::Global),
            [setCancel] "i"(&net::LobbyCore::SetLoginCancellation),
            [context] "i"(&net::LobbyCore::RequestQueue), [chat] "i"(&net::OnceObject_794790),
            [open] "i"(&net::ChatSession::Open), [host] "i"(NFS_AT(rdata_0089A250)) : "memory");
}

// Native holds the complete port word (only its low WORD is semantic) and the
// timeout on the outgoing packet while Host executes. Settings is held in ECX.
__attribute__((naked, noipa)) unsigned SendNameLine(void*, void*) {
    asm volatile(LOGIN_ESI LOGIN_EDI
        "movl 12(%%esp), %%edi\n\tmovl 16(%%esp), %%esi\n\t"
        LOGIN_PUSH("$0xea60") "movl %%esi, %%ecx\n\tcall %c[port]\n\t"
        "movl %%esi, %%ecx\n\t" LOGIN_PUSH("%%eax") "call %c[host]\n\t"
        LOGIN_PUSH("%%eax") "movl %%edi, %%ecx\n\tcall %c[send]\n\t"
        ".cfi_adjust_cfa_offset -12\n\t" LOGIN_POP_EDI LOGIN_POP_ESI "ret"
        : : [port] "i"(&Port_56e460), [host] "i"(&Host_56e440),
            [send] "i"(&net::ChatSession::SendName) : "memory");
}
__attribute__((naked, noipa)) unsigned SendCredentials(void*, void*) {
    asm volatile(LOGIN_ESI LOGIN_EDI
        "movl 12(%%esp), %%edi\n\tmovl 16(%%esp), %%esi\n\t"
        "movl %%esi, %%ecx\n\tcall %c[password]\n\t" LOGIN_PUSH("%%eax")
        "movl %%esi, %%ecx\n\tcall %c[name]\n\t" LOGIN_PUSH("%%eax")
        "movl %%edi, %%ecx\n\tcall %c[send]\n\t.cfi_adjust_cfa_offset -8\n\t"
        LOGIN_POP_EDI LOGIN_POP_ESI "ret"
        : : [password] "i"(&MemberFor_56e360), [name] "i"(&MemberFor_56e320),
            [send] "i"(&net::ChatSession::SendLogin) : "memory");
}
__attribute__((naked, noipa)) void ReadLobbyKey(const char*, char*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\t"
        LOGIN_PUSH("%[empty]") LOGIN_PUSH("$0x100") LOGIN_PUSH("%%edx")
        LOGIN_PUSH("%[key]") LOGIN_PUSH("%%ecx") "call %c[find]\n\t" LOGIN_ADD("8")
        LOGIN_PUSH("%%eax") "call %c[read]\n\t" LOGIN_ADD("16") "ret"
        : : [empty] "i"(NFS_AT(sharedZeroSentinel)), [key] "i"(NFS_AT(rdata_0089EBF8)),
            [find] "i"(&net::ParameterLookup::Find), [read] "i"(&net::ParameterValueReader::Read)
        : "memory");
}
__attribute__((naked, noipa)) unsigned StartBuddy(UIOnlineLogin*, char*, void*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "movl 12(%%esp), %%ecx\n\t" LOGIN_PUSH("%%eax") LOGIN_PUSH("%[reply]")
        LOGIN_PUSH("%%edx") "call %c[name]\n\t" LOGIN_PUSH("%%eax")
        "call %c[holder]\n\tmovl %%eax, %%ecx\n\tcall %c[start]\n\t"
        ".cfi_adjust_cfa_offset -16\n\tret"
        : : [reply] "i"(&UIOnlineLogin::ConnectionReply), [name] "i"(&SelectedIdentityStorage),
            [holder] "i"(&SingletonAt9b4c08), [start] "i"(&net::StartBuddySession_79e3a0)
        : "memory");
}
__attribute__((naked, noipa)) unsigned PublishConnected(volatile LoginRegistry*) {
    asm volatile("movl 4(%%esp), %%ecx\n\t" LOGIN_PUSH("$1")
        "movb $1, 540(%%ecx)\n\tcall %c[once]\n\tmovl %%eax, %%ecx\n\tcall %c[tag]\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        : : [once] "i"(&net::OnceObject_793910), [tag] "i"(&net::RichPresence::SetTagEntry)
        : "memory");
}
__attribute__((naked, noipa)) unsigned ReadAnswerIndex(UIOnlineLogin*, void*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%ecx\n\t"
        LOGIN_PUSH("$7") "movb $1, 60(%%eax)\n\tcall %c[index]\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" : : [index] "i"(&net::Index_78b490) : "memory");
}

// Select's four cdecl words remain pending through the native table reads and
// record-state load. Index multiplication deliberately wraps in 32 bits.
__attribute__((naked, noipa)) unsigned SelectFailureRow(void*, unsigned, const volatile LoginRecord*, FailureRow*) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    constexpr auto table = NFS_AT(rdata_0089A354);
#else
    constexpr auto table = &lobbyFailureTable;
#endif
    asm volatile(LOGIN_ESI LOGIN_EDI LOGIN_PUSH("%%ebx") ".cfi_offset 3, -16\n\t"
        "movl 16(%%esp), %%eax\n\tmovl 20(%%esp), %%edi\n\t"
        "movl 24(%%esp), %%ebx\n\tmovl 28(%%esp), %%esi\n\t"
        LOGIN_PUSH("$1") LOGIN_PUSH("$0xbcbfcc87") LOGIN_PUSH("$0xed03d1d3") LOGIN_PUSH("%%eax")
        "call %c[select]\n\tleal (%%edi,%%edi,4), %%eax\n\tshll $2, %%eax\n\t"
        "movl %c[table]+8(%%eax), %%ecx\n\tmovl %%ecx, 8(%%esi)\n\t"
        "movl %c[table](%%eax), %%ecx\n\tmovl %%ecx, 0(%%esi)\n\t"
        "movl %c[table]+4(%%eax), %%ecx\n\tmovl %%ecx, 4(%%esi)\n\t"
        "movl %c[table]+12(%%eax), %%ecx\n\tmovl %%ecx, 12(%%esi)\n\t"
        "movl 0(%%ebx), %%eax\n\t" LOGIN_ADD("16")
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        LOGIN_POP_EDI LOGIN_POP_ESI "ret"
        : : [select] "i"(&SelectChildByKey_524920), [table] "i"(table) : "memory");
}
#undef LOGIN_POP_ESI
#undef LOGIN_POP_EDI
#undef LOGIN_EDI
#undef LOGIN_ESI
#undef LOGIN_ADD
#undef LOGIN_PUSH
} // namespace

unsigned NFS_THISCALL UIOnlineLogin::ProcessLobbyLogin(UIOnlineLogin* self) {
    const int stage = Registry()->stage;
    if (stage < 1 || stage >= 2) return static_cast<unsigned>(stage);

    void* const chat = net::OnceObject_794790();
    if (!stl::FirstWordSet(static_cast<const unsigned*>(chat))) {
        net::NetworkLinkRuntime::StartOnlineServices();
        const unsigned status = TestNetwork(Registry()) ? 0x60129941u : 0x1b9c916eu;
        CodeAt<void(void*, unsigned, unsigned)>(0x00525220u)(Package(self), 0x42adb44cu, status);
        InstallCancellationAndOpen(self);
    }

    const unsigned reply = static_cast<unsigned>(net::FieldIsTwo_78b420(chat));
    if ((reply & 0xffu) == 0 && static_cast<volatile UIOnlineLogin*>(self)->field_3c == 0) {
        const unsigned busy = net::Field_78b3a0(chat);
        if (busy != 0) return busy;
        const unsigned phase = net::SelectionOrNone_78b380(chat);
        void* const flow = const_cast<LoginFlow*>(Flow());
        return NegotiateLobby(self, chat, phase, flow);
    }
    return HandleLobbyAnswer(self, chat);
}

unsigned UIOnlineLogin::NegotiateLobby(UIOnlineLogin* self, void* chat, unsigned phase, void* rawFlow) {
    auto* const flow = static_cast<volatile LoginFlow*>(rawFlow);
    switch (phase) {
    case 1: {
        flow->credentialsReady = 0;
        volatile LoginRegistry* const registry = Registry();
        if (TestNetwork(registry)) {
            flow->identityKind = 2;
            return SendNameLine(chat, FreshSettings());
        }
        if (flow->identityKind == -1) return AdvanceReply(rawFlow);
        return SendNameLine(chat, Settings(registry));
    }
    case 2: {
        bool send = false;
        if (flow->identityKind == 2) {
            const char* const name = static_cast<const char*>(MemberFor_56e320(FreshSettings()));
            send = static_cast<int>(str::Length(name)) > 0;
        }
        if (!send) {
            if (flow->credentialsReady == 0) return AdvanceReply(rawFlow);
            const char* const name = static_cast<const char*>(MemberFor_56e320(FreshSettings()));
            if (static_cast<int>(str::Length(name)) <= 0) return AdvanceReply(rawFlow);
            if (flow->credentialsRejected != 0) return AdvanceReply(rawFlow);
        }
        return SendCredentials(chat, FreshSettings());
    }
    case 3:
        if (flow->sendKind == 0) return AdvanceReply(rawFlow);
        return SendKindReply(chat, flow->kind);
    case 5: {
        volatile LoginRegistry* const registry = Registry();
        if (TestNetwork(registry)) {
            void* const settings = Settings(registry);
            const char* const name = static_cast<const char*>(MemberFor_56e320(settings));
            CodeAt<void NFS_THISCALL(void*, const char*)>(0x0056e3c0u)(settings, name);
            const char* const copied = static_cast<const char*>(MemberFor_56e320(FreshSettings()));
            return SendIdentityReply(chat, copied);
        }
        const char* const heldName = SelectedIdentityStorage(Settings(registry));
        if (*static_cast<const volatile char*>(heldName) == '\0') return AdvanceReply(rawFlow);
        return SendIdentityReply(chat, SelectedIdentityStorage(FreshSettings()));
    }
    case 6: return CompleteLobbyNegotiation(self, chat);
    default: return phase;
    }
}

unsigned UIOnlineLogin::CompleteLobbyNegotiation(UIOnlineLogin* self, void* chat) {
    SetIfZero_7412a0(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)));
    ::nfs::net::PersonaRecordCache::PublishCarParameters(static_cast<::nfs::net::PersonaRecordCache::Storage*>(sweep13::GetSingleton_796d30()));
    const unsigned result = static_cast<volatile UIOnlineLogin*>(self)->field_2c;
    if (result != 0) return result;

    LoginKeyFrame frame;
    Snapshot_50ede0(frame.snapshot);
    ReadLobbyKey(reinterpret_cast<const char*>(frame.snapshot[4]), frame.key);
    sweep04::ReleaseLocked_78fdd0(chat);
    Push_56e300(FreshSettings(), Word(2u));
    net::Process_79c3d0(net::LobbyCore::Global());

    // This branch returns the entire shifted flags word, not the bit predicate.
    const unsigned shiftedFlags = Registry()->networkFlags >> 6;
    if ((shiftedFlags & 1u) != 0) {
        static_cast<volatile UIOnlineLogin*>(self)->field_2c = 2;
        return shiftedFlags;
    }
    void* const holder = SingletonAt9b4c08();
    void* const peer = *reinterpret_cast<void* volatile*>(static_cast<unsigned char*>(holder) + 0xf8);
    if (peer != nullptr) {
        net::ResumePeerSession_79e230(SingletonAt9b4c08());
        const unsigned reply = PublishConnected(Registry());
        static_cast<volatile UIOnlineLogin*>(self)->field_2c = 2;
        return reply;
    }
    const unsigned reply = StartBuddy(self, frame.key, FreshSettings());
    static_cast<volatile UIOnlineLogin*>(self)->field_2c = 1;
    return reply;
}

unsigned UIOnlineLogin::HandleLobbyAnswer(UIOnlineLogin* self, void* chat) {
    const unsigned recordWord = net::Slot_78b450(chat, 7);
    const unsigned char answered = static_cast<volatile UIOnlineLogin*>(self)->field_3c;
    // 553D6F writes only AL after the slot provider, retaining its upper bits.
    if (answered != 0) return (recordWord & 0xffffff00u) | answered;
    const unsigned index = ReadAnswerIndex(self, chat);
    volatile LoginFlow* const flow = Flow();
    if (index == 0xc) {
        flow->retry = 1;
        return AdvanceReply(const_cast<LoginFlow*>(flow));
    }
    if (index == 0xf) return ResolveNameConflict(self, const_cast<LoginFlow*>(flow));
    return ShowLobbyFailure(self, reinterpret_cast<void*>(recordWord), index);
}

unsigned UIOnlineLogin::ResolveNameConflict(UIOnlineLogin* self, void* rawFlow) {
    auto* const flow = static_cast<volatile LoginFlow*>(rawFlow);
    if (flow->nameCopied == 0) {
        flow->nameCopied = 1;
        const unsigned reply = CopyUpperReply(FreshSettings(),
            &reinterpret_cast<const copy::Group_00982974*>(NFS_AT(bss_00982974))->text_prefix[0]);
        static_cast<volatile UIOnlineLogin*>(self)->field_3c = 0;
        return reply;
    }
    const unsigned char rejected = flow->nameRejected;
    void* const package = Package(self);
    void* dialog;
    if (rejected != 0) {
        dialog = PostLocalisedText_598a60(package, const_cast<char*>(Empty()), Word(1),
            Word(0x417b2601u), Word(0x80e8874fu), 0x1973da3au);
    } else {
        dialog = PostLocalisedRecord_598c00(package, const_cast<char*>(Empty()), Word(1),
            Word(0x70e01038u), Word(0x417b25e4u), Word(0x80e8874fu), Word(0x406415e3u),
            Word(0x406415e3u), nullptr, 0xc5c25c87u);
    }
    static_cast<volatile UIOnlineLogin*>(self)->field_30 = dialog;
    return reinterpret_cast<unsigned>(dialog);
}

unsigned UIOnlineLogin::ShowLobbyFailure(UIOnlineLogin* self, void* rawRecord, unsigned index) {
    auto* const record = static_cast<const volatile LoginRecord*>(rawRecord);
    net::NetworkLinkRuntime::StopLobbyServices();
    unsigned key;
    if (TestNetwork(Registry())) {
        key = (index == 9 || index == 8 || index == 0xa) ? 0xa2717c2au : record->keyOrText;
    } else if (record->state == -1 && index == 9) {
        key = 0xccc6b264u;
    } else {
        key = record->keyOrText;
    }
    FailureRow row;
    const unsigned recordState = SelectFailureRow(Package(self), index, record, &row);
    bool needsUpdate = false;
    if (recordState == 0xffffffffu) {
        needsUpdate = str::Compare(reinterpret_cast<const char*>(record->keyOrText),
                                  reinterpret_cast<const char*>(NFS_AT(rdata_0089EBEC))) == 0;
    }
    if (needsUpdate) {
        key = 0x10073c4fu;
        row = {0x417b2601u, 0xa8de4cd2u, 0x1a294dadu, 0xcac20c24u};
    }
    void* dialog;
    if (!needsUpdate && row.fourth == 0xffffffffu) {
        dialog = ShowOneButton_5989b0(reinterpret_cast<unsigned>(Package(self)),
            reinterpret_cast<unsigned>(Empty()), 1, row.first, row.second, 0, key);
    } else {
        dialog = PostLocalisedRecord_598c00(Package(self), const_cast<char*>(Empty()), Word(1),
            Word(row.first), Word(row.third), Word(row.second), Word(row.fourth),
            Word(row.fourth), nullptr, key);
    }
    static_cast<volatile UIOnlineLogin*>(self)->field_30 = dialog;
    return reinterpret_cast<unsigned>(dialog);
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00553980, nfs::frontend::UIOnlineLogin::ProcessLobbyLogin);
NFS_DIAGNOSTIC_CODE(0x00553980, nfs::frontend::UIOnlineLogin::ProcessLobbyLogin);
