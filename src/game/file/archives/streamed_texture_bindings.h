#pragma once

namespace nfs::file {

// Owns the publication of borrowed streamed texture records and refreshes
// client handles as their backing chunks enter or leave memory.
class StreamedTextureBindings final {
public:
    static unsigned BindSpan(unsigned offset, void* holder, void* owner);
    static void ReleaseSpan(unsigned offset, void* holder, void* owner);
    static int WaitForPack(const void* name);
    static int HasPack(const char* name);
    static void* RefreshRequired(void* current, unsigned key, void* owner,
                                 unsigned char loading);
    static void* RefreshOptional(void* current, unsigned key, void* owner,
                                 unsigned char loading);
    static void* ResolveDefault(void* current, unsigned key, void* owner);
    static void* ReplaceStale(void* current, unsigned key, void* owner);
};

}  // namespace nfs::file
