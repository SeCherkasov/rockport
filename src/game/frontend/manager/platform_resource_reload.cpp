#include "core/original_data/shared/text_tokens.h"
#include "game/file/archives/resource_file.h"
#include "game/frontend/manager/resources.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/loading/events.h"
#include "game/render/textures/frontend_textures.h"
#include "game/string/search_operations.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"


namespace nfs::memory { void* BumpAllocate(unsigned size); }
namespace nfs::str { int Compare(const char* left, const char* right); }

namespace nfs::frontend {
namespace {
using CopyNameFn = void(char* out, const char* text);
using CompareNameFn = int(const char* first, const char* second);
using AllocateFadeFn = void*(unsigned size);
} // namespace

// Borrowed selection survives callbacks. The two Current() reads stay distinct.
class FrontendResources::PlatformReload {
public:
    PlatformReload()
        : wanted(FEManager::Current()->PlatformFile()),
          loaded(static_cast<file::ResourceFile*>(FEManager::Current()->loadedResource)) {}
    bool MatchesRequestedFile();
    void ReplaceLoadedResource();

private:
    const char* const wanted;
    file::ResourceFile* const loaded;
    char name[0x80];
};

bool FrontendResources::PlatformReload::MatchesRequestedFile() {
    CodeAt<CopyNameFn>(0x00460c70u)(name,
                                            loaded->name);
    char* const dot = ::nfs::str::FindSubstringIgnoringCase(
        name, reinterpret_cast<const char*>(NFS_AT(dotSeparator)));
    CodeAt<CopyNameFn>(0x00460c70u)(
        dot, reinterpret_cast<const char*>(NFS_AT(uppercaseBinExtension)));
    return ::nfs::Named<CompareNameFn>(&::nfs::str::Compare)(name, wanted) == 0;
}

void FrontendResources::PlatformReload::ReplaceLoadedResource() {
    void* const event = ::nfs::Named<AllocateFadeFn>(&::nfs::memory::BumpAllocate)(0xc);
    if (event != nullptr) {
        ::nfs::frontend::FadeScreenEvent::Construct(event, 0);
    }
    ::nfs::render::FrontendTextures::UnloadCubeMap();
    ::nfs::render::FrontendTextures::QueueCubeMap();
    file::ResourceFile::Unload(loaded);
    FrontendResources::LoadPlatform(
        CodeAddress<file::ResourceFile::Completion*>(0x007a9620u), 0);
}

// 7B40E0,212B: semantic void, native4 thiscall0/RET0; ECX context is unused.
// Retains the old normal-return policy; no new exception cleanup is introduced.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL FrontendResources::ReloadIfPlatformChanged(
        [[maybe_unused]] void* context) {
    PlatformReload operation;
    if (operation.MatchesRequestedFile()) return;
    operation.ReplaceLoadedResource();
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x007b40e0, nfs::frontend::FrontendResources::ReloadIfPlatformChanged);
NFS_DIAGNOSTIC_CODE(0x007b40e0, nfs::frontend::FrontendResources::ReloadIfPlatformChanged);
