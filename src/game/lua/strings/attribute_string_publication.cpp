#include "game/lua/strings/attribute_string_publication.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
// Canonical cdecl physical entry for 614E00; its algorithm remains unchanged.
void PushString(void* state, const char* text);

namespace {

void* ResolveData(AttributeStringRequest& request, unsigned defaultBytes) {
    attrib::EntryCursor* const cursor = request.cursor;
    void* data = static_cast<const volatile attrib::EntryCursor*>(cursor)->value;
    const unsigned index = request.index;
    if (data == nullptr) {
        data = attrib::CursorGetValuePtr(cursor, __builtin_bit_cast(int, index));
    } else if (index != 0u) {
        data = nullptr;
    }
    if (data == nullptr) data = attrib::DefaultValuePtr(defaultBytes);
    return data;
}

struct __attribute__((may_alias)) AttributeTextValue {
    unsigned char unk_00[12];
    const char* volatile text;
};
static_assert(offsetof(AttributeTextValue, text) == 12);
static_assert(sizeof(AttributeTextValue) == 16);

const char* TextOrEmpty(void* data) {
    const char* const text = static_cast<const AttributeTextValue*>(data)->text;
    return text != nullptr ? text
        : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}

// A void C++ call cannot express the native caller's unspecified EAX transport.
// Tail-jump the compatible two-word physical entry without interpreting EAX.
unsigned __attribute__((naked, noipa)) PublishText(
    [[maybe_unused]] ValueStack* state, [[maybe_unused]] const char* text) {
    asm volatile("jmp %P0" :: "i"(&::nfs::lua::PushString) : "memory");
}

}  // namespace

unsigned AttributeStringPublication::Push(AttributeStringRequest* request) {
    // The native holds this packet in ESI across lookup and default callbacks.
    AttributeStringRequest* held = request;
    asm volatile("" : "+r"(held) : : "memory");
    void* const data = ResolveData(*held, 4u);
    const char* const text = *reinterpret_cast<const char* const volatile*>(data);
    ValueStack* const state = held->state;
    return PublishText(state, text);
}

unsigned AttributeStringPublication::PushTextField(AttributeStringRequest* request) {
    AttributeStringRequest* held = request;
    asm volatile("" : "+r"(held) : : "memory");
    void* const data = ResolveData(*held, 16u);
    const char* const text = TextOrEmpty(data);
    // The native holds text before reading the state from the borrowed packet.
    ValueStack* const state = held->state;
    return PublishText(state, text);
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00618ca0, nfs::lua::AttributeStringPublication::Push);
NFS_DIAGNOSTIC_CODE(0x00618ca0, nfs::lua::AttributeStringPublication::Push);
NFS_BIND_CODE(0x00618c50, nfs::lua::AttributeStringPublication::PushTextField);
NFS_DIAGNOSTIC_CODE(0x00618c50, nfs::lua::AttributeStringPublication::PushTextField);
