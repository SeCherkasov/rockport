#include "game/containers/linked_list.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/runtime/exit_registry.h"
#include "game/file/archives/chunk_registration.h"
#include "game/file/archives/solid_list_chunk_bindings.h"
#include "game/file/archives/stream_pack_header_loading.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/file/archives/texture_pack_header_bindings.h"
#include "game/file/legacy/streampack.h"
#include "core/opaque.h"
#include "core/hook.h"

namespace nfs::str { int Compare(const char* left, const char* right); }
namespace nfs::file {
alignas(4) StreamPackLoader StreamPackLoaderState::solid_{};
alignas(4) StreamPackLoader StreamPackLoaderState::texture_{};

namespace {
template<class T> volatile T& Cell(const void* object, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        Opaque(static_cast<unsigned char*>(const_cast<void*>(object)) + offset));
}

struct LoaderRingView {
    StreamPackLoader* loader;
    void* Head() const { return static_cast<void*>(&loader->packs); }
    StreamPackPrefix* First() const {
        return Cell<StreamPackPrefix*>(loader, 0x18);
    }
    void InitializeEmpty() const {
        void* const head = Head();
        Cell<void*>(loader, 0x18) = head;
        Cell<void*>(loader, 0x1c) = head;
        Cell<unsigned>(loader, 0x20) = 0;
        Cell<unsigned>(loader, 0x2c) = 0;
        Cell<unsigned>(loader, 0x30) = 0;
        Cell<unsigned>(loader, 0x34) = 0;
    }
};

struct PackLoadingView {
    StreamPackPrefix* pack;
    const char* Name() const { return Cell<const char*>(pack, 8); }
    bool IsLoading() const {
        if (Cell<unsigned>(pack, 0x14) == 0) return true;
        return Cell<int>(pack, 0x2c) > 0;
    }
    StreamPackPrefix* Next() const { return Cell<StreamPackPrefix*>(pack, 0); }
};

void ReleaseSolidLoader() {
    stl::ClearPooledRingFromOwner(Opaque(StreamPackLoaderState::Solid()));
}
void ReleaseTextureLoader() {
    stl::ClearPooledRingFromOwner(Opaque(StreamPackLoaderState::Texture()));
}

int InitializeAndRegister(StreamPackLoader* loader,
                          const StreamPackLoaderConfiguration& configuration,
                          runtime::ExitRegistry::Callback* teardown) {
    LoaderRingView{loader}.InitializeEmpty();
    auto& target = *static_cast<volatile StreamPackLoaderConfiguration*>(
        &loader->configuration);
    target.alignment = configuration.alignment;
    target.loadEntry = configuration.loadEntry;
    target.unloadEntry = configuration.unloadEntry;
    target.queryHeaderRange = configuration.queryHeaderRange;
    target.queryHeaderTables = configuration.queryHeaderTables;
    target.unloadPack = configuration.unloadPack;
    return runtime::ExitRegistry::RegisterAtExit(teardown);
}
}  // namespace

int StreamPackLoaderState::InitializeSolid() {
    return InitializeAndRegister(Opaque(Solid()),
        {0x80, reinterpret_cast<unsigned>(&SolidListChunkBindings::LoadStreamingEntry),
         reinterpret_cast<unsigned>(&SolidListChunkBindings::ReleaseStreamingEntry),
         &StreamPackHeaderLoading::QueryHeaderRange,
         &StreamChunkRegistration::AdoptRead,
         &SolidListChunkBindings::UnloadPackHeader},
        &ReleaseSolidLoader);
}

int StreamPackLoaderState::InitializeTexture() {
    const auto readHeaderTables = &TexturePackHeaderBindings::ReadHeaderTables;
    const auto unloadPack = &TexturePackHeaderBindings::UnloadPackHeader;
    return InitializeAndRegister(Opaque(Texture()),
        {0x80, reinterpret_cast<unsigned>(&StreamedTextureBindings::BindSpan),
         reinterpret_cast<unsigned>(&StreamedTextureBindings::ReleaseSpan),
         &StreamPackHeaderLoading::QueryHeaderRange,
         readHeaderTables, unloadPack},
        &ReleaseTextureLoader);
}

int NFS_THISCALL StreamPackLoaderState::IsLoading(void* loader, const char* name) {
    const LoaderRingView ring{static_cast<StreamPackLoader*>(loader)};
    auto* pack = ring.First();
    if (pack == ring.Head()) return 0;
    // Native keeps one name through all Compare callbacks and ring advances.
    const char* const heldName = Opaque(name);
    do {
        const PackLoadingView current{pack};
        if (heldName == nullptr || str::Compare(heldName, current.Name()) == 0) {
            if (current.IsLoading()) return 1;
        }
        pack = current.Next();
    } while (pack != ring.Head());
    return 0;
}

int StreamPackLoaderState::IsSolidLoading(const char* name) {
    return IsLoading(Opaque(Solid()), name);
}
int StreamPackLoaderState::IsTextureLoading(const char* name) {
    return IsLoading(Opaque(Texture()), name);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x00886080, nfs::file::StreamPackLoaderState::InitializeSolid);
NFS_DIAGNOSTIC_CODE(0x00886080, nfs::file::StreamPackLoaderState::InitializeSolid);
NFS_BIND_CODE(0x00886300, nfs::file::StreamPackLoaderState::InitializeTexture);
NFS_DIAGNOSTIC_CODE(0x00886300, nfs::file::StreamPackLoaderState::InitializeTexture);

NFS_BIND_CODE(0x005010a0, nfs::file::StreamPackLoaderState::IsLoading);
NFS_DIAGNOSTIC_CODE(0x005010a0, nfs::file::StreamPackLoaderState::IsLoading);
