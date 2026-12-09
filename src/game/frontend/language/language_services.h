#pragma once

// Stable label for assembly callers that already prepare the native cdecl packet.
#define NFS_ASM_LOCALIZATION_LOOKUP "nfs_localization_find_or_fallback"

namespace nfs::frontend {
// The legacy entry returns a full address word, including zero on a miss.
unsigned FindOrFallback(unsigned key);
}  // namespace nfs::frontend

namespace nfs::frontend::language {

unsigned EventTextKey(const char* prefix, void* race);
void SetObjectTextKey(void* packageName, unsigned objectKey, unsigned textKey);
const char* CurrentName();

inline const char* LookupText(unsigned key) {
    return reinterpret_cast<const char*>(FindOrFallback(key));
}

// Initializes the existing global language pool and its texture package.
// Pool storage remains owned by the established memory-pool service.
class LanguageResources {
public:
    static void Initialize();
    static void Shutdown();

private:
    static unsigned ComputePoolSize();
    static void PublishPool(unsigned size);
    static void LoadTextures();
};

}  // namespace nfs::frontend::language
