#include "game/net/rooms/request_storage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* HeapAlloc(unsigned size, unsigned flags); }
namespace nfs::sweep13 { void* GetSingleton_796d30(); }

namespace nfs::net {
void NFS_THISCALL PersonaRecordCache::BeginSessionChanges([[maybe_unused]] void* unusedReceiver) {
    void* const section = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    auto* const counter = reinterpret_cast<volatile long*>(NFS_AT(lobbyRequestCounter));
    thread::SystemMutex::Lock(section);
    platform::InterlockedIncrement(counter);

    auto* const cache = static_cast<Storage*>(sweep13::GetSingleton_796d30());
    auto& state = *static_cast<volatile Storage*>(cache);
    const unsigned profile = *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0091CF90));
    const int mode = *reinterpret_cast<const volatile int*>(profile + 0x19c);
    if (mode >= 2) {
        if (state.field_230 == nullptr) {
            char* const allocated = static_cast<char*>(memory::HeapAlloc(0x84, 8));
            state.field_230 = allocated;
            // Native publishes even null and then stores through the returned
            // allocation; no additional allocation-failure branch is present.
            *static_cast<volatile char*>(allocated) = 0;
        }
        // The text pointer is freshly read after publication/BYTE clearing.
        char* const text = state.field_230;
        ParameterTextEditor::PutInteger(text, 0x80,
            reinterpret_cast<const char*>(NFS_AT(rdata_008B6CAC, 8)), 1);
        ::nfs::net::PersonaRecordCache::PostStatusText(static_cast<::nfs::net::PersonaRecordCache::Storage*>(cache));
    }

    platform::InterlockedDecrement(counter);
    thread::SystemMutex::Unlock(section);
}
} // namespace nfs::net

NFS_BIND_CODE(0x0079a020, nfs::net::PersonaRecordCache::BeginSessionChanges);
NFS_DIAGNOSTIC_CODE(0x0079a020, nfs::net::PersonaRecordCache::BeginSessionChanges);
