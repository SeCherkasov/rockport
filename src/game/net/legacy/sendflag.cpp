#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/legacy/documentparserprefix.h"
#include "game/thread/system_mutex.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
unsigned SelectedWord_835b40(const void* self);;
using SelectedWord_835b40Fn = unsigned(const void* self);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

int RunSessionStep_836260(void* session, int step, const char* message, void* callback, void* context);
}  // namespace nfs::net



// SendFlag, SendName, EA library unit 00.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00835B40: cdecl, one word -- the session's state.
using State792af0Fn = unsigned (void* session);

// 0x0083A980: cdecl, four words -- puts a named integer into a text.
// 0x0083C880: cdecl, four words -- puts a named string into a text.
// 0x00836260: cdecl, five words.
using Send792d70Fn = int(void* session, int code, const char* text,
                         void* handler, void* owner);

// The tail both senders below share: moves the session at +0x00 to `code`
// unless it is there already (0x00835B40, then 0x00836650 -- also with
// no session), sends the text with the handler 0x0078B4D0 (0x00836260) and
// answers whether that returned 0 (`neg; sbb; inc` at 0x00792DE8). The
// original falls back to an empty text when the field address is null,
// which self+offset never is.
bool SendText_792d70(void* self, int code, const char* text) {
    void* const session = At<void*>(self, 0x00);
    if (session == nullptr ||
        ::nfs::Named<::nfs::net::SelectedWord_835b40Fn>(&::nfs::net::SelectedWord_835b40)(session) != code) {
        ::nfs::net::DocumentParserRuntimePrefix::Accept(
            static_cast<::nfs::net::DocumentParserRuntimePrefix*>(At<void*>(self, 0x00)),
            code, 0, 0);
    }
    const int sent = ::nfs::Named<Send792d70Fn>(&::nfs::net::RunSessionStep_836260)(
        At<void*>(self, 0x00), code, text,
        CodeAddress<void*>(0x0078b4d0u), self);
    return sent == 0;
}

// 0x00792D70, 146 bytes. Under the lock at 0x009B4234 writes the integer
// field 0x008B6D2C (flag == 1) into the eight-byte text at +0x130
// (0x0083A980) and sends it as code 3. Thiscall, `ret 0x4`.
bool NFS_THISCALL SendFlag_792d70(void* self, unsigned char flag) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(bss_009B4234));
    ::nfs::thread::SystemMutex::Lock(mutex);
    char* const text = static_cast<char*>(self) + 0x130;
    ::nfs::net::ParameterTextEditor::PutInteger(
        text, 8, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D24, 0x8)),
        flag == 1u ? 1 : 0);
    const bool answer = SendText_792d70(self, 3, text);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

// 0x00792EF0, 138 bytes. Under the lock at 0x009B4234 writes the string
// field 0x008B6D40 into the 0x30-byte text at +0x144 (0x0083C880) and
// sends it as code 5. Thiscall, `ret 0x4`.
bool NFS_THISCALL SendName_792ef0(void* self, const char* name) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(bss_009B4234));
    ::nfs::thread::SystemMutex::Lock(mutex);
    char* const text = static_cast<char*>(self) + 0x144;
    ::nfs::net::PutEscapedParameter(
        text, 0x30, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D40)), name);
    const bool answer = SendText_792d70(self, 5, text);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00792d70, nfs::net::SendFlag_792d70);
NFS_DIAGNOSTIC_CODE(0x00792d70, nfs::net::SendFlag_792d70);
NFS_BIND_CODE(0x00792ef0, nfs::net::SendName_792ef0);
NFS_DIAGNOSTIC_CODE(0x00792ef0, nfs::net::SendName_792ef0);
