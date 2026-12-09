#include "game/attrib/keys/reference_key_resolver.h"

#include "platform/runtime_cleanup.h"

namespace nfs::attrib {

CollectionHandle* ReferenceKeyResolver::OwnerHandle(void* owner) {
    using GetHandle = CollectionHandle* NFS_THISCALL(void*);
    const auto* const table = *static_cast<unsigned char**>(owner);
    return (*reinterpret_cast<GetHandle* const*>(table + 0x44u))(owner);
}

unsigned ReferenceKeyResolver::ResolveBorrowed(
        const volatile unsigned* arguments,
        const volatile unsigned* attributeKey) {
    Resolution resolution;
    resolution.owner = reinterpret_cast<void*>(arguments[0]);
    resolution.index = arguments + 1;
    resolution.attributeKey = attributeKey;
    resolution.cursorArmed = false;
    resolution.referenceArmed = false;
    platform::RunWithRuntimeCleanup(&Complete, &ReleaseOnUnwind, &resolution);
    return resolution.result;
}

void ReferenceKeyResolver::Complete(void* payload) {
    auto& resolution = *static_cast<Resolution*>(payload);
    resolution.handle = OwnerHandle(resolution.owner);
    if (resolution.handle->collection == nullptr) {
        resolution.result = 0xeec2271au;
        return;
    }

    // The owner callback may change the startup-populated attribute key.
    const unsigned key = *resolution.attributeKey;
    resolution.handle->FindCursor(&resolution.cursor, key);
    resolution.cursorArmed = true;
    auto& reference = static_cast<volatile CollectionRef&>(resolution.reference);
    reference.class_key = 0u;
    reference.collection_key = 0u;
    reference.collection = nullptr;
    void* value = static_cast<volatile EntryCursor&>(resolution.cursor).value;
    __asm__ volatile("" : : : "memory");
    resolution.referenceArmed = true;

    const int index = static_cast<int>(*resolution.index);
    if (value == nullptr) {
        value = resolution.cursor.ValuePointer(index);
    } else if (index != 0) {
        value = nullptr;
    }
    if (value != nullptr) {
        resolution.reference.AssignFrom(static_cast<const CollectionRef*>(value));
        resolution.result = resolution.reference.collection_key;
    } else {
        resolution.result = resolution.handle->Key();
    }
    Finish(resolution);
}

void ReferenceKeyResolver::Finish(Resolution& resolution) {
    const bool held = resolution.reference.collection != nullptr;
    __asm__ volatile("" : : : "memory");
    resolution.referenceArmed = false;
    if (held) resolution.reference.Release();
    resolution.cursorArmed = false;
    resolution.cursor.Release();
}

void ReferenceKeyResolver::ReleaseOnUnwind(void* payload) {
    auto& resolution = *static_cast<Resolution*>(payload);
    if (resolution.referenceArmed) {
        resolution.referenceArmed = false;
        // Native action 4AA9A0 tests the cache before entering RefRelease.
        if (resolution.reference.collection != nullptr)
            resolution.reference.Release();
    }
    if (resolution.cursorArmed) {
        resolution.cursorArmed = false;
        resolution.cursor.Release();
    }
}

}  // namespace nfs::attrib
