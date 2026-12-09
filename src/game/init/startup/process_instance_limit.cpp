#include "game/init/startup/process_instance_limit.h"
#include "game/string/search_operations.h"
#include "game/string/locale/text.h"
#include "platform/clock.h"
#include "platform/imports.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/original.h"
#include <cstddef>

namespace nfs::init {
namespace {

// The snapshot API owns this record's other fields; only size and image name
// belong to this consumer. Keep the same 0x128-byte PROCESSENTRY32 storage.
struct ProcessSnapshotEntry {
    unsigned size;
    unsigned unk_04[8];
    char executableName[0x104];
};
static_assert(sizeof(ProcessSnapshotEntry) == 0x128);
static_assert(offsetof(ProcessSnapshotEntry, executableName) == 0x24);

void* OpenProcessSnapshot() {
    using Open = void* NFS_STDCALL(unsigned, unsigned);
    const auto open =
        *reinterpret_cast<Open* const volatile*>(NFS_IMPORT_AT(CreateToolhelp32Snapshot));
    return open(2u, 0u);
}

unsigned ReadFirstProcess(void* snapshot, ProcessSnapshotEntry& entry) {
    using Read = unsigned NFS_STDCALL(void*, void*);
    const auto read =
        *reinterpret_cast<Read* const volatile*>(NFS_IMPORT_AT(Process32First));
    return read(snapshot, &entry);
}

unsigned ReadNextProcess(void* snapshot, ProcessSnapshotEntry& entry) {
    using Read = unsigned NFS_STDCALL(void*, void*);
    const auto read =
        *reinterpret_cast<Read* const volatile*>(NFS_IMPORT_AT(Process32Next));
    return read(snapshot, &entry);
}

}  // namespace

bool ProcessInstanceLimit::Exceeds(const char* executableName, int limit) {
    ProcessSnapshotEntry entry;
    FillWords(&entry, 0u, sizeof(entry) / sizeof(unsigned));
    char file[0x104];
    unsigned count = 0;
    int retries = 3;
    void* snapshot = OpenProcessSnapshot();
    if (snapshot == reinterpret_cast<void*>(-1)) return false;
    const auto sleep = platform::CaptureSleepMilliseconds();
    for (;;) {
        entry.size = sizeof(entry);
        if (ReadFirstProcess(snapshot, entry) != 0) {
            do {
                const char* const slash = str::bytes::FindLast(entry.executableName, 0x5c);
                CopyText(file, slash ? slash + 1 : entry.executableName);

                if (str::LocaleText::CompareIgnoringCase(executableName, file) == 0) ++count;
            } while (ReadNextProcess(snapshot, entry) != 0);
        }
        platform::CloseHandle(snapshot);
        --retries;
        if (__builtin_bit_cast(int, count) <= limit || retries < 0)
            return __builtin_bit_cast(int, count) > limit;
        sleep(1000u);
        count = 0;
        snapshot = OpenProcessSnapshot();
        if (snapshot == reinterpret_cast<void*>(-1)) return false;
    }
}
} // namespace nfs::init
