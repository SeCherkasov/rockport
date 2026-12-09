#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/mixed_record_tokens.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/chat/chat_message_session.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/string/byte_string.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

int Send_848720(void*, char*, void*, void*, void*);
int Broadcast_848750(void*, const char*, void*, void*, int);
void* FieldAt8cc_847b60(const void*);

namespace {
union __attribute__((may_alias)) ArgumentWord {
    ChatMessageSession* volatile session;
    const char* volatile text;
    void* volatile object;
};
static_assert(sizeof(ArgumentWord) == 4);
template<class T> T volatile& Field(void* object, unsigned offset) {
    return *reinterpret_cast<T volatile*>(static_cast<unsigned char*>(object) + offset);
}
template<auto Location> const char* Literal() {
    return reinterpret_cast<const char*>(Location.Address());
}
void CopyHost(char* destination, const char* source) {
    auto* out = reinterpret_cast<volatile unsigned char*>(destination);
    const auto* in = reinterpret_cast<const volatile unsigned char*>(source);
    unsigned char byte;
    do { byte = *in++; *out++ = byte; } while (byte != 0);
}
constexpr auto kType = NFS_COPY_LOCATION(rdata_008B6F04);
constexpr auto kChat = NFS_COPY_LOCATION(sharedSingleLetterC);
constexpr auto kUser = NFS_COPY_LOCATION(rdata_008B68C4);
constexpr auto kBody = NFS_COPY_LOCATION(bodyFieldToken);
constexpr auto kSeconds = NFS_COPY_LOCATION(rdata_008C628C);
constexpr auto kUserHost = NFS_COPY_LOCATION(joinedPathFormat);
}

const char* ChatMessageSession::HostName(const void* channel) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(channel) + 0x128u);
}

struct ChatMessageSession::Arguments {
    ArgumentWord session, user, body, callback, context;
};
struct ChatMessageSession::Composition {
    char host[0x64];
    char shared[0xcc]; // USER formatting is consumed before BODY overwrites it.
    char message[0x3bc];
    template<auto Key> void Text(const char* value) {
        PutEscapedParameter(message, sizeof(message), Literal<Key>(), value);
    }
};

bool ChatMessageSession::IsBlocked(const char* user) {
    // The preliminary query may replace channel; Lookup must select it afresh.
    void* const entry = ::nfs::net::NetworkNameLookup::FindRecord(channel, user);
    if (entry == nullptr) return false;
    void* const owner = Field<void*>(entry, 0x100);
    if (owner == nullptr) return false;
    void* const flagsOwner = Field<void*>(owner, 0);
    return (Field<unsigned>(flagsOwner, 0xf8) & 0x02000000u) != 0;
}

void ChatMessageSession::ComposeUser(Composition& line, const char* user) {
    line.message[0] = 0;
    line.Text<kType>(Literal<kChat>());
    if (str::bytes::Find(user, '/') != nullptr) {
        line.Text<kUser>(user);
        return;
    }
    const char* const testedHost = HostName(channel);
    const bool skipSlash = *reinterpret_cast<const volatile char*>(testedHost) == '/';
    const char* const selectedHost = HostName(channel);
    CopyHost(line.host, skipSlash ? selectedHost + 1 : selectedHost);
    char* const slash = str::bytes::Find(line.host, '/');
    if (slash != nullptr) *slash = 0;
    // The accepted formatter consumes the same two 32-bit text arguments.
    // Destination and literal are known non-null, so Print's pointer assertions
    // cannot fire. Its formatting body is reused directly.
    const char* words[2] = {user, line.host};
    str::format::PrintfFormatter::ToBuffer(line.shared, 0x7fffffff,
        Literal<kUserHost>(), reinterpret_cast<char*>(words));
    line.Text<kUser>(line.shared);
}

void ChatMessageSession::ComposeBody(Composition& line, Arguments& arguments) {
    const unsigned limit = bodyLimit;
    const char* const body = arguments.body.text;
    str::bytes::CopyPadded(line.shared, body, limit);
    const unsigned terminator = bodyLimit; // A callback may have changed the limit.
    // Use the address, rather than an array-subscript bound: the original may
    // reach the adjacent message through the shared scratch buffer.
    *reinterpret_cast<volatile unsigned char*>(
        reinterpret_cast<unsigned>(line.shared) + terminator) = 0;
    line.Text<kBody>(line.shared);
    ::nfs::net::ParameterTextEditor::PutInteger(line.message, sizeof(line.message), Literal<kSeconds>(), 0x3f480);
}

int ChatMessageSession::Dispatch(Composition& line, const char* user) {
    const bool broadcast = str::bytes::Find(user, ',') != nullptr;
    void* const selected = channel;
    void* const context = sendContext;
    void* const handler = reinterpret_cast<void*>(&RequestCompletionSession::Complete);
    if (broadcast) {
        return Broadcast_848750(selected, line.message, handler, this,
            __builtin_bit_cast(int, reinterpret_cast<unsigned>(context)));
    }
    return Send_848720(selected, line.message, handler, this, context);
}

void ChatMessageSession::PublishReply(int reply, void* callback) {
    if (callback != nullptr) expectAnswer = 1;
    if (expectAnswer != 0) answer = reply != 0 ? reply : -1;
}

struct ChatMessageEntries {
    static int __attribute__((noipa, force_align_arg_pointer))
    Run(ChatMessageSession::Arguments& arguments) {
        ChatMessageSession* const self = arguments.session.session;
        const bool hasUsers = FieldAt8cc_847b60(self->channel) != nullptr;
        const char* const user = arguments.user.text;
        if (hasUsers && self->IsBlocked(user)) return -2;
        if (self->state != 2) return -4;
        ChatMessageSession::Composition line;
        self->ComposeUser(line, user);
        self->ComposeBody(line, arguments);
        // Both words are captured after composition, context before callback.
        void* const context = arguments.context.object;
        void* const callback = arguments.callback.object;
        RequestCompletionSession::ResolveRequestRecord(
            static_cast<RequestCompletionSession*>(static_cast<void*>(self)),
            const_cast<char*>(user), callback, context);
        const int reply = self->Dispatch(line, user);
        self->PublishReply(reply, callback);
        return reply;
    }
};

// Borrow only the five public argument homes. No private native frame is copied.
__attribute__((naked, noipa)) int ChatMessageSession::Send(
    ChatMessageSession*, const char*, const char*, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: [run] "i"(&ChatMessageEntries::Run) : "memory");
}
} // namespace nfs::net
NFS_BIND_CODE(0x008386b0, nfs::net::ChatMessageSession::Send);
NFS_DIAGNOSTIC_CODE(0x008386b0, nfs::net::ChatMessageSession::Send);
