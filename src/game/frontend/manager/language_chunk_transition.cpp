#include "game/file/archives/resource_file.h"
#include "game/frontend/manager/resources.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/frontend/language/language_catalog.h"
#include "game/text/game_language.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::file {
int GetSize(const char* path);
}
namespace nfs::memory { unsigned HeapLargestFreeBlock(unsigned flags); }

namespace nfs::frontend {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using FileSizeFn = int(const char* path);
using LargestFreeFn = unsigned(unsigned flags);
using LoadFn = void(void* object, unsigned kind, int third, int fourth, unsigned flags);

// Borrow the selected catalog row; resourceSet/path are deliberately read again
// after callbacks. unk_08 is this operation's path word, not catalog name+4.
struct LanguageChunkTransition {
    LanguageChunkTransition(char first, char second, char third, char fourth)
        : first(first), second(second), third(third), fourth(fourth) {}
    void SelectLanguage();
    void ReleaseUnwanted();
    void LoadRequested();
    const char first;
    const char second;
    const char third;
    const char fourth;
    language::LanguageRecord* row;
};

void LanguageChunkTransition::SelectLanguage() {
    row = language::LanguageCatalog::Find(::nfs::text::GameLanguage::Current());
}

void LanguageChunkTransition::ReleaseUnwanted() {
    if (first == 0) {
        ::nfs::file::ResourceFile::Unload(
            static_cast<::nfs::file::ResourceFile*>(NFS_OBJ(bss_0091CF74)));
        void* const object = row->resourceSet;
        NFS_OBJ(bss_0091CF74) = nullptr;
        if (At<unsigned>(object, 0x60) != 0u) {
            ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(static_cast<const unsigned*>(object), 8);
            At<unsigned>(row->resourceSet, 0x60) = 0u;
        }
    }

    if (second == 0) {
        void* const object = row->resourceSet;
        if (At<unsigned>(object, 0x68) != 0u) {
            ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(
                reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(object) + 0x40), 8);
            At<unsigned>(row->resourceSet, 0x68) = 0u;
        }
    }

    if (third == 0) {
        void* const object = row->resourceSet;
        if (At<unsigned>(object, 0x64) != 0u) {
            ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(
                reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(object) + 0x20), 8);
            At<unsigned>(row->resourceSet, 0x64) = 0u;
        }
    }

}

void LanguageChunkTransition::LoadRequested() {
    if (first != 0) {
        if (NFS_OBJ(bss_0091CF74) == nullptr) {
            const char* const path = static_cast<const char*>(row->chunkPath);
            NFS_OBJ(bss_0091CF74) =
                ::nfs::file::ResourceFile::Create(
            path, 7u, 0, 0, 0);

            const int needed =
                ::nfs::Named<FileSizeFn>(&::nfs::file::GetSize)(
                    static_cast<const char*>(row->chunkPath)) +
                0x80;
            const int largest = static_cast<int>(
                ::nfs::Named<LargestFreeFn>(&::nfs::memory::HeapLargestFreeBlock)(
                    NFS_OBJ(data_008F4004)));

            unsigned heap = 0u;
            if (largest >= needed) {
                heap = NFS_OBJ(data_008F4004);
            }

            static_cast<::nfs::file::ResourceFile*>(NFS_OBJ(bss_0091CF74))->SetAllocation(
                (heap & 0xfu) | 0x2000u, static_cast<const char*>(row->chunkPath));
            static_cast<::nfs::file::ResourceFile*>(NFS_OBJ(bss_0091CF74))->BeginLoad(
            nullptr, 0u);
            if (fourth != 0) {
                FrontendResources::WaitForPendingLoads();
            }
        }

        void* const object = row->resourceSet;
        if (At<unsigned>(object, 0x60) == 0u) {
            ::nfs::CodeAt<LoadFn>(0x00508b10u)(
                object, 8u, 0, 0, NFS_OBJ(data_008F4004));
            At<unsigned>(row->resourceSet, 0x60) = 1u;
        }
    }

    if (second != 0) {
        void* const object = row->resourceSet;
        if (At<unsigned>(object, 0x68) == 0u) {
            ::nfs::CodeAt<LoadFn>(0x00508b10u)(
                static_cast<unsigned char*>(object) + 0x40, 8u, 0, 0,
                NFS_OBJ(data_008F4004));
            At<unsigned>(row->resourceSet, 0x68) = 1u;
        }
    }

    if (third != 0) {
        void* const object = row->resourceSet;
        if (At<unsigned>(object, 0x64) == 0u) {
            ::nfs::CodeAt<LoadFn>(0x00508b10u)(
                static_cast<unsigned char*>(object) + 0x20, 8u, 0, 0,
                NFS_OBJ(data_008F4004));
            At<unsigned>(row->resourceSet, 0x64) = 1u;
        }
    }

}
} // namespace

// 56B950,461B: native4 cdecl4/RET0; each incoming DWORD is consumed as char.
// Retain null-row dereference, signed fit arithmetic and normal-return policy.
__attribute__((force_align_arg_pointer))
void FrontendResources::SynchronizeLanguageChunks(char first, char second,
                                                  char third, char fourth) {
    LanguageChunkTransition transition(first, second, third, fourth);
    transition.SelectLanguage();
    transition.ReleaseUnwanted();
    transition.LoadRequested();
    if (fourth != 0) {
        ::nfs::file::StreamedTextureBindings::WaitForPack(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A06DC)));
    }
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x0056b950, nfs::frontend::FrontendResources::SynchronizeLanguageChunks);
NFS_DIAGNOSTIC_CODE(0x0056b950, nfs::frontend::FrontendResources::SynchronizeLanguageChunks);
