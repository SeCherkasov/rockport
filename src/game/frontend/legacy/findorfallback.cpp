#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "game/frontend/portoptions.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

namespace {

struct Entry {
    unsigned hash;
    unsigned value;
};

// The four words, in the order the loader writes them.
constexpr auto kCount = NFS_DATA_LOCATION(bss_0091CF78);
constexpr auto kEntries = NFS_DATA_LOCATION(bss_0091CF80);

// The key the lookup falls back to when the one asked for is not there.
constexpr unsigned kFallbackHash = 0x9bb9ccc3u;

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0056BB80. The key arrives in edx and nothing arrives in eax; the original
// was handed its argument in a register MSVC picked for itself.
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key) {
    static_cast<void>(unused_eax);
    if (const char* text = PortOptionsText(key)) return reinterpret_cast<unsigned>(text);

    Entry* const entries = Global<Entry*>(NFS_LOCATION_ADDRESS(kEntries));
    if (entries == nullptr) {
        return 0;
    }

    unsigned low = 0;
    unsigned high = Global<unsigned>(NFS_LOCATION_ADDRESS(kCount)) - 1;
    unsigned middle = high >> 1;
    unsigned probe = entries[middle].hash;

    while (probe != key) {
        if (high - low <= 2) {
            if (entries[low].hash == key) {
                return entries[low].value;
            }
            if (entries[high].hash == key) {
                return entries[high].value;
            }
        }
        if (middle == low) {
            return 0;
        }
        if (probe > key) {
            high = middle;
        } else {
            low = middle;
        }
        middle = (high + low) >> 1;
        probe = entries[middle].hash;
    }
    return entries[middle].value;
}

// 0x0056BC10
unsigned FindOrFallback(unsigned key) {
    const unsigned found = FindByHash(0, key);
    if (found != 0) {
        return found;
    }
    return FindByHash(0, kFallbackHash);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056bb80, nfs::frontend::FindByHash);
NFS_DIAGNOSTIC_CODE(0x0056bb80, nfs::frontend::FindByHash);
// Existing assembly callers can use the same body without an address-based reference.
asm(".globl " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
    ".set " NFS_ASM_LOCALIZATION_LOOKUP ", %c0"
    :: "s"(&nfs::frontend::FindOrFallback));

NFS_BIND_CODE(0x0056bc10, nfs::frontend::FindOrFallback);
NFS_DIAGNOSTIC_CODE(0x0056bc10, nfs::frontend::FindOrFallback);

// Batch 19. More copies of the body just above, found by the instruction
// skeleton rather than by the bytes: the call displacements differ with the
// address, which is why `make twins` did not group them.
NFS_BIND_CODE(0x0056bc60, nfs::frontend::FindOrFallback);
NFS_DIAGNOSTIC_CODE(0x0056bc60, nfs::frontend::FindOrFallback);
