#include "game/file/descriptors/registry.h"
#include "game/file/descriptors/bank_table.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "platform/threads.h"

namespace nfs::file {

// Shutdown borrows the existing 64 banks. Both callbacks may change a slot,
// so the walk and the final release fetch it again rather than holding a bank.
void DescriptorRegistry::Shutdown() {
    unsigned char* volatile* const banks = descriptor_detail::BankSlots();
    for (int bank = 0; bank < descriptor_detail::kBankCount; ++bank) {
        if (banks[bank] == nullptr)
            continue;
        unsigned cursor = reinterpret_cast<unsigned>(banks[bank]);
        // Native compares wrapped 32-bit addresses, including its fresh end.
        while (cursor < reinterpret_cast<unsigned>(banks[bank]) + 0x480u) {
            const auto* record = reinterpret_cast<const volatile Descriptor*>(cursor);
            if (record->lockInitialized != 0u) {
                platform::DeleteCriticalSection(reinterpret_cast<void*>(
                    cursor + static_cast<unsigned>(offsetof(Descriptor, criticalSection))));
            }
            cursor += static_cast<unsigned>(sizeof(Descriptor));
        }
        memory::runtime::Release(banks[bank]);
        banks[bank] = nullptr;
    }
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007ccdb0, nfs::file::DescriptorRegistry::Shutdown);
NFS_DIAGNOSTIC_CODE(0x007ccdb0, nfs::file::DescriptorRegistry::Shutdown);
