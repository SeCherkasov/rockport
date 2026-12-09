#include "game/attrib/keys/attrib_stringkey.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/state/listener_action_keys.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
unsigned NFS_REGPARM3 HashBufferSeeded(unsigned initial, unsigned, const void* data,
                                     unsigned length);
}
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
unsigned long long __attribute__((regparm(1))) Hash64Buffer(
    const void* buffer, unsigned length, unsigned seedLow, unsigned seedHigh);
}

namespace nfs::attrib {
namespace {
bool HasText(const char* value) {
    return value != nullptr && *reinterpret_cast<const volatile char*>(value) != '\0';
}

unsigned InitializeDriveActionPair(audio::ListenerActionKeys& keys) {
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_00894C1C, 4));
    keys[0].InitializeStringHashes(name);
    return keys[1].InitializeStringHashes(name);
}
}

StringKey* StringKey::Initialize(const char* value) {
    const char* const heldText = Opaque(value);
    auto* const fields = static_cast<volatile StringKey*>(this);
    unsigned long long wide = 0;
    if (HasText(heldText)) {
        wide = hash::Hash64Buffer(heldText, TextLength(heldText),
                                 0x11223344u, 0xabcdef00u);
    }
    fields->hashLow = static_cast<unsigned>(wide);
    fields->hashHigh = static_cast<unsigned>(wide >> 32);
    // Publishing the wide hash can change aliased text; test and measure it again.
    unsigned narrow = 0;
    if (HasText(heldText)) {
        narrow = HashBufferSeeded(0xabcdef00u, 0u, heldText, TextLength(heldText));
    }
    fields->hash = narrow;
    fields->text = heldText;
    return this;
}

unsigned StringKey::InitializeStringHashes(const char* value) {
    const char* const heldText = Opaque(value);
    auto* const fields = static_cast<volatile StringKey*>(this);
    const unsigned long long wide = hash::Hash64String(heldText);
    fields->hashLow = static_cast<unsigned>(wide);
    fields->hashHigh = static_cast<unsigned>(wide >> 32);
    const unsigned narrow = HashString(heldText);
    fields->hash = narrow;
    fields->text = heldText;
    return narrow;
}

unsigned StringKey::InitializeDriveActionKeysA() {
    return InitializeDriveActionPair(audio::CurrentListenerActionKeys());
}

unsigned StringKey::InitializeDriveActionKeysB() {
    return InitializeDriveActionPair(audio::PendingListenerActionKeys());
}

StringKey* NFS_THISCALL InitializeStringKey(StringKey* self, const char* text) {
    return self->Initialize(text);
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00453760, nfs::attrib::InitializeStringKey);
NFS_DIAGNOSTIC_CODE(0x00453760, nfs::attrib::InitializeStringKey);
NFS_BIND_CODE(0x008858f0, nfs::attrib::StringKey::InitializeDriveActionKeysA);
NFS_DIAGNOSTIC_CODE(0x008858f0, nfs::attrib::StringKey::InitializeDriveActionKeysA);
NFS_BIND_CODE(0x00885950, nfs::attrib::StringKey::InitializeDriveActionKeysB);
NFS_DIAGNOSTIC_CODE(0x00885950, nfs::attrib::StringKey::InitializeDriveActionKeysB);
