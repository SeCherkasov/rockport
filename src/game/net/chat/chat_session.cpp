#include "core/original_data/shared/text_tokens.h"
#include "game/net/chat/login_notice_storage.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/chat/chat_session.h"
#include "game/net/legacy/documentparserprefix.h"
#include "game/frontend/settings/option_records.h"

#include "game/thread/system_mutex.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Format(char*, const char*, ...); }
namespace nfs::net {
bool NFS_THISCALL Send_78fe30(void*, int, const char*);

int RunSessionStep_836260(void*, int, const char*, void*, void*);
unsigned SelectedWord_835b40(const void*);

namespace {
using Configure = void(void*, const void*, int, int, int);

// Each public stack word has width4; the native also reads a halfword/byte
// and writes just one byte into an already-consumed word.
union __attribute__((may_alias)) ArgumentWord {
    void* volatile object;
    const void* volatile constant;
    const char* volatile text;
    unsigned volatile word;
    int volatile integer;
    unsigned short volatile half;
    unsigned char volatile byte;
};
static_assert(sizeof(ArgumentWord) == 4);

thread::SystemMutex& Guard() {
    return thread::SystemMutex::At(reinterpret_cast<void*>(NFS_AT(bss_009B4234)));
}
template<auto Location>
const char* Literal() {
    return reinterpret_cast<const char*>(Location.Address());
}
constexpr auto kName = NFS_COPY_LOCATION(nameFieldToken);
constexpr auto kPass = NFS_COPY_LOCATION(rdata_008B6D24);
constexpr auto kMultiPers = NFS_COPY_LOCATION(rdata_008B6D18);
constexpr auto kRegKey = NFS_COPY_LOCATION(rdata_008B6D10);
constexpr auto kSpam = NFS_COPY_LOCATION(rdata_008B6D30);
constexpr auto kPort = NFS_COPY_LOCATION(rdata_008B6D08);
constexpr auto kTime = NFS_COPY_LOCATION(rdata_008B6D00);
}

struct ChatSession::OpenArguments {
    ArgumentWord context, host, code, settings, text;
};
struct ChatSession::NameArguments { ArgumentWord name, port, time; };
struct ChatSession::LoginArguments { ArgumentWord name, password; };
struct ChatSession::FlagArguments { ArgumentWord first, second; };

struct ChatSession::ParameterLine {
    char* data;
    int capacity;
    template<auto Key>
    void Text(const char* value) const {
        PutEscapedParameter(data, capacity, Literal<Key>(), value);
    }
    template<auto Key>
    void Integer(int value) const {
        ::nfs::net::ParameterTextEditor::PutInteger(data, capacity, Literal<Key>(), value);
    }
};

bool ChatSession::CreateOrCloseTransport(void* const volatile& context, const char* host) {
    if (transport == nullptr) {
        Guard().Initialize();
        Guard().Lock();
        void* const built = DocumentParserRuntimePrefix::Create(context, const_cast<char*>(host));
        transport = built;
        if (built == nullptr) {
            Guard().Unlock();
            return false;
        }
    } else {
        Guard().Lock();
        void* const current = transport;
        const int token = current == nullptr ? -1 :
            __builtin_bit_cast(int, SelectedWord_835b40(current));
        // Selecting the token can replace the transport.
        DocumentParserRuntimePrefix::CloseElement(
            static_cast<DocumentParserRuntimePrefix*>(transport), token);
    }
    return true; // The guard remains held for the caller's clear/send stages.
}

bool ChatSession::OpenConnection(OpenArguments& arguments) {
    const char* host = arguments.host.text;
    if (host == nullptr) {
        // 0x00792A0C supplies the table's base bytes, not any row's title.
        host = Literal<NFS_COPY_LOCATION(loginNoticeRecords)>();
    }
    if (!CreateOrCloseTransport(arguments.context.object, host)) return false;
    ZeroWordsBlock(stateWords, 0x21);
    const void* const settings = arguments.settings.constant;
    bool success = true;
    if (settings != nullptr) {
        CodeAt<Configure>(0x00835ac0u)(transport, settings, 1, 0, 0);
        // Native captures text before code, both after Configure.
        const char* const text = arguments.text.text;
        const int code = arguments.code.integer;
        success = Send_78fe30(this, code, text);
    } else {
        const int code = arguments.code.integer;
        void* const current = transport;
        DocumentParserRuntimePrefix::Accept(
            static_cast<DocumentParserRuntimePrefix*>(current), code, 0, 0);
    }
    Guard().Unlock();
    return success;
}

void ChatSession::SelectTransportStep(int code) {
    void* const current = transport;
    if (current == nullptr || SelectedWord_835b40(current) != static_cast<unsigned>(code)) {
        DocumentParserRuntimePrefix::Accept(
            static_cast<DocumentParserRuntimePrefix*>(transport), code, 0, 0);
    }
}

bool ChatSession::SendParameterLine(int code, char* line, void* callback,
                                    volatile unsigned char& empty) {
    SelectTransportStep(code);
    empty = 0; // Only this byte of the consumed public argument is replaced.
    const char* const payload = line == nullptr ?
        reinterpret_cast<const char*>(const_cast<unsigned char*>(&empty)) : line;
    const int sent = RunSessionStep_836260(transport, code, payload, callback, this);
    const bool success = sent == 0;
    Guard().Unlock();
    return success;
}

bool ChatSession::SendNameLine(NameArguments& arguments) {
    Guard().Lock();
    const ParameterLine line{nameLine, 0x48};
    line.Text<kName>(arguments.name.text);
    line.Integer<kPort>(arguments.port.half);
    line.Integer<kTime>(arguments.time.integer);
    return SendParameterLine(1, line.data, CodeAddress<void*>(0x0078b4d0u),
                             arguments.port.byte);
}

bool ChatSession::SendLoginLine(LoginArguments& arguments) {
    Guard().Lock();
    const ParameterLine line{loginLine, 0x60};
    line.Text<kName>(arguments.name.text);
    line.Text<kPass>(arguments.password.text);
    line.Integer<kMultiPers>(1);
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    const auto* const registration = reinterpret_cast<const frontend::OnlineSettings*>(
        static_cast<const unsigned char*>(registry) + 0x134);
    line.Text<kRegKey>(registration->accountName);
    return SendParameterLine(2, line.data, CodeAddress<void*>(0x0078b5e0u),
                             arguments.name.byte);
}

bool ChatSession::SendFlagLine(FlagArguments& arguments) {
    Guard().Lock();
    // Native captures the second low byte before the first; high bits are ignored.
    const unsigned char second = arguments.second.byte;
    const unsigned char first = arguments.first.byte;
    char pair[4] = {};
    str::Format(pair, Literal<NFS_COPY_LOCATION(rdata_008B6D38)>(),
                first == 0 ? 'N' : 'Y', second == 0 ? 'N' : 'Y');
    const ParameterLine line{flagsLine, 0xc};
    line.Text<kSpam>(pair);
    return SendParameterLine(4, line.data, CodeAddress<void*>(0x0078b4d0u),
                             arguments.second.byte);
}

// Workers own normal C++ frames. Only public argument homes cross the seam.
struct ChatSessionEntries {
    static bool __attribute__((noipa, force_align_arg_pointer))
    Open(ChatSession* self, ChatSession::OpenArguments& arguments) {
        return self->OpenConnection(arguments);
    }
    static bool __attribute__((noipa, force_align_arg_pointer))
    Name(ChatSession* self, ChatSession::NameArguments& arguments) {
        return self->SendNameLine(arguments);
    }
    static bool __attribute__((noipa, force_align_arg_pointer))
    Login(ChatSession* self, ChatSession::LoginArguments& arguments) {
        return self->SendLoginLine(arguments);
    }
    static bool __attribute__((noipa, force_align_arg_pointer))
    Flags(ChatSession* self, ChatSession::FlagArguments& arguments) {
        return self->SendFlagLine(arguments);
    }
};

#define CHAT_ARGUMENT_ENTRY(worker, cleanup) \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t" \
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" cleanup \
                 :: [run] "i"(&ChatSessionEntries::worker) : "memory")

__attribute__((naked, noipa)) bool NFS_THISCALL ChatSession::Open(
    ChatSession*, void*, const char*, int, const void*, const char*) {
    CHAT_ARGUMENT_ENTRY(Open, "20");
}
__attribute__((naked, noipa)) bool NFS_THISCALL ChatSession::SendName(
    ChatSession*, const char*, int, int) {
    CHAT_ARGUMENT_ENTRY(Name, "12");
}
__attribute__((naked, noipa)) bool NFS_THISCALL ChatSession::SendLogin(
    ChatSession*, const char*, const char*) {
    CHAT_ARGUMENT_ENTRY(Login, "8");
}
__attribute__((naked, noipa)) bool NFS_THISCALL ChatSession::SendFlags(
    ChatSession*, unsigned char, unsigned char) {
    CHAT_ARGUMENT_ENTRY(Flags, "8");
}
#undef CHAT_ARGUMENT_ENTRY
}  // namespace nfs::net

NFS_BIND_CODE(0x00792a00, nfs::net::ChatSession::Open);
NFS_DIAGNOSTIC_CODE(0x00792a00, nfs::net::ChatSession::Open);
NFS_BIND_CODE(0x00792bf0, nfs::net::ChatSession::SendName);
NFS_DIAGNOSTIC_CODE(0x00792bf0, nfs::net::ChatSession::SendName);
NFS_BIND_CODE(0x00792ca0, nfs::net::ChatSession::SendLogin);
NFS_DIAGNOSTIC_CODE(0x00792ca0, nfs::net::ChatSession::SendLogin);
NFS_BIND_CODE(0x00792e10, nfs::net::ChatSession::SendFlags);
NFS_DIAGNOSTIC_CODE(0x00792e10, nfs::net::ChatSession::SendFlags);
