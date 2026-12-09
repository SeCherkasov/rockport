#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/flow/manager.h"
#include "game/file/archives/resource_file.h"
#include "game/frontend/manager/resources.h"
#include "game/frontend/language/language_catalog.h"
#include "game/frontend/language/language_services.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/language_block.h"
#include "game/memory/heap/general_heap.h"
#include "game/text/game_language.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::dead {
void StoreThreeBytes_45edd0(unsigned char first, unsigned char second, unsigned char third);
}
namespace nfs::frontend {
void Sync_57e6b0(unsigned language);
void* NFS_THISCALL Name_56da30(void* self, const char* text, int variant);
}

namespace nfs::frontend::language {
namespace {

NFS_COPY_REF(rdata_0089FF18);
NFS_COPY_REF(rdata_0089FF00);
NFS_COPY_REF(rdata_0089FEF8);
NFS_COPY_REF(rdata_0089FEE0);
NFS_COPY_REF(rdata_0089DB38);
NFS_COPY_REF(rdata_0089FEC8);
NFS_COPY_REF(rdata_0089FEC0);
NFS_COPY_REF(rdata_0089FEA8);
NFS_COPY_REF(rdata_0089FEA0);
NFS_COPY_REF(rdata_0089FE88);
NFS_COPY_REF(rdata_0089FE80);
NFS_COPY_REF(rdata_0089FE6C);
NFS_COPY_REF(rdata_0089FE64);
NFS_COPY_REF(rdata_0089FE4C);
NFS_COPY_REF(rdata_0089FE44);
NFS_COPY_REF(rdata_0089FE2C);
NFS_COPY_REF(rdata_0089FE24);
NFS_COPY_REF(rdata_0089FE0C);
NFS_COPY_REF(rdata_0089FE04);
NFS_COPY_REF(rdata_0089FDEC);

// The ten locale records share one live set of texture chunks. Each record
// points to its own four-byte encoding value within the same catalog.
constinit detail::LanguageCatalogStorage languageCatalog = {
    {
        {0x545570c6u, 0x00000000},
        {0x0920075cu, 0x00040000},
        {0x5b9d84dbu, 0x00010000},
        {0x9583aa1au, 0x00100000},
        {0xa87927beu, 0x00010000},
        {0xab6215c1u, 0x00010000},
        {0xbbba71c2u, 0x00004000},
        {0xdca5485au, 0x00040000},
        {0x833a8678u, 0x00080000},
        {0xf88a75f9u, 0x00040000},
        {0x71c777d7u, 0x00080000},
    },
    {
        {
            {0x545570c6u, 0xa87927beu, 0x5b9d84dbu, 0x00000000u,
             0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u},
            {0x01424892u, 0x00000000u, 0x00000000u, 0x00000000u,
             0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u},
            {0xab6215c1u, 0x0920075cu, 0x00000000u, 0x00000000u,
             0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u},
        },
        {0x00000000u, 0x00000000u, 0x00000000u},
    },
    {
        0x00032c2eu, 0x0003202cu, 0x00032e2cu, 0x00032e2cu, 0x0000202cu,
        0x00032e2cu, 0x0003202cu, 0x0003202cu, 0x0003202cu, 0x00032e2cu,
    },
    0x00000000u,
    {
        {0x00000000u, rdata_0089FF18_ref, rdata_0089FF00_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[0]},
        {0x00000001u, rdata_0089FEF8_ref, rdata_0089FEE0_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[1]},
        {0x00000002u, rdata_0089DB38_ref, rdata_0089FEC8_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[2]},
        {0x00000003u, rdata_0089FEC0_ref, rdata_0089FEA8_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[3]},
        {0x00000004u, rdata_0089FEA0_ref, rdata_0089FE88_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[4]},
        {0x00000005u, rdata_0089FE80_ref, rdata_0089FE6C_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[5]},
        {0x00000006u, rdata_0089FE64_ref, rdata_0089FE4C_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[6]},
        {0x0000000cu, rdata_0089FE44_ref, rdata_0089FE2C_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[7]},
        {0x0000000du, rdata_0089FE24_ref, rdata_0089FE0C_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[8]},
        {0x00000007u, rdata_0089FE04_ref, rdata_0089FDEC_ref,
         &languageCatalog.textureChunks, &languageCatalog.encodingWords[9]},
    },
};

template <class T>
volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

}  // namespace

detail::LanguageCatalogStorage& detail::CatalogStorage() {
    return languageCatalog;
}

LanguageRecord* LanguageCatalog::Find(unsigned key) {
    for (auto& record : detail::CatalogStorage().records) {
        if (static_cast<const volatile LanguageRecord&>(record).key == key)
            return &record;
    }
    return nullptr;
}

const char* LanguageCatalog::NameForKey(unsigned key) {
    LanguageRecord* const record = Find(key);
    if (record != nullptr) {
        return Field<const char*>(record, 4);
    }
    return reinterpret_cast<const char*>(NFS_AT(unknownUppercaseText));
}

void LanguageCatalog::ReleaseCurrent(unsigned previous) {
    LanguageRecord* const record = Opaque(Find(previous));
    file::ResourceFile::Unload(
        static_cast<file::ResourceFile*>(Global<void*>(NFS_AT(bss_0091CF74))));
    // Native 57E740 reads the selected resource set before clearing the handle.
    // A catalog miss retains the native [0+C] access rather than a new policy.
    void* object = Field<void*>(record, 0xc);
    Global<void*>(NFS_AT(bss_0091CF74)) = nullptr;
    if (Field<void*>(object, 0x60) != nullptr) {
        file::StreamPackEntryResidency::ReleaseTextureReferences(
            static_cast<const unsigned*>(object), 8);
        Field<void*>(Field<void*>(record, 0xc), 0x60) = nullptr;
    }

    object = Field<void*>(record, 0xc);
    if (Field<void*>(object, 0x68) != nullptr) {
        file::StreamPackEntryResidency::ReleaseTextureReferences(
            reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(object) + 0x40), 8);
        Field<void*>(Field<void*>(record, 0xc), 0x68) = nullptr;
    }

    object = Field<void*>(record, 0xc);
    if (Field<void*>(object, 0x64) != nullptr) {
        file::StreamPackEntryResidency::ReleaseTextureReferences(
            reinterpret_cast<const unsigned*>(static_cast<unsigned char*>(object) + 0x20), 8);
        Field<void*>(Field<void*>(record, 0xc), 0x64) = nullptr;
    }
}

void LanguageCatalog::SynchronizeSelection() {
    const unsigned mode = Global<unsigned>(NFS_AT(publishedGameFlow, 0x20));
    FrontendResources::SynchronizeLanguageChunks(1, static_cast<char>(mode == 3),
                            static_cast<char>(mode == 6), 1);
    LanguageRecord* const record = Find(text::GameLanguage::Current());
    if (record != nullptr) {
        const unsigned char* const encoding = Field<const unsigned char*>(record, 0x10);
        typedef unsigned short EncodingPair __attribute__((may_alias));
        const unsigned short pair = *reinterpret_cast<const volatile EncodingPair*>(encoding);
        const unsigned char third = *static_cast<const volatile unsigned char*>(encoding + 2);
        // Only the low byte of each original overlapping scratch word is consumed.
        dead::StoreThreeBytes_45edd0(static_cast<unsigned char>(pair),
                                    static_cast<unsigned char>(pair >> 8), third);
    }
    Sync_57e6b0(text::GameLanguage::Current());
}

void LanguageCatalog::RefreshActiveText() {
    void* const holder = Global<void*>(NFS_AT(bss_0091CF90));
    if (holder != nullptr) {
        void* const text = Field<void*>(holder, 0x10);
        if (Field<unsigned char>(text, 0x20) == 0) {
            Name_56da30(text, nullptr, 1);
        }
    }
}

unsigned LanguageCatalog::SelectChanged(unsigned wanted, unsigned previous) {
    if (previous != text::GameLanguage::kUnselected) {
        ReleaseCurrent(previous);
    }
    text::GameLanguage::PublishSelection(wanted);
    if (wanted != text::GameLanguage::kUnselected) {
        SynchronizeSelection();
    }
    RefreshActiveText();
    return text::GameLanguage::Current();
}

// Native 57E6F0 holds wanted independently of its original argument cell.
// Only the terminal tail replaces that cell, preserving LanguageBlock's raw
// packet and incidental reply without assigning a meaning to public void EAX.
__attribute__((naked)) void LanguageCatalog::Select(unsigned) {
    asm volatile(
        "movl %c[current], %%edx\n\t"
        "movl 4(%%esp), %%eax\n\t"
        "cmpl %%edx, %%eax\n\t"
        "je 1f\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "movl %%eax, 4(%%esp)\n\t"
        "jmp %P[load]\n\t"
        "1: ret\n\t"
        : : [current] "i"(NFS_AT(data_008F41C0)),
            [body] "i"(&LanguageCatalog::SelectChanged),
            [load] "i"(&file::LanguageBlock::Load)
        : "memory");
}

void LanguageResources::Shutdown() {
    file::StreamPackLifetime::ReleaseTexture(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A06DC)));
    if (Global<void*>(NFS_AT(bss_0091CF6C)) != nullptr) {
        memory::GeneralHeap::ClosePool(Global<int>(NFS_AT(data_008F4004)));
        memory::GeneralHeap::Free(Global<void*>(NFS_AT(bss_0091CF6C)));
        Global<void*>(NFS_AT(bss_0091CF6C)) = nullptr;
    }
}

}  // namespace nfs::frontend::language

NFS_BIND_CODE(0x0056b7b0, nfs::frontend::language::LanguageCatalog::Find);
NFS_DIAGNOSTIC_CODE(0x0056b7b0, nfs::frontend::language::LanguageCatalog::Find);
NFS_BIND_CODE(0x0056b7e0, nfs::frontend::language::LanguageCatalog::NameForKey);
NFS_DIAGNOSTIC_CODE(0x0056b7e0, nfs::frontend::language::LanguageCatalog::NameForKey);
NFS_BIND_CODE(0x0057e6f0, nfs::frontend::language::LanguageCatalog::Select);
NFS_DIAGNOSTIC_CODE(0x0057e6f0, nfs::frontend::language::LanguageCatalog::Select);
NFS_BIND_CODE(0x0056b910, nfs::frontend::language::LanguageResources::Shutdown);
NFS_DIAGNOSTIC_CODE(0x0056b910, nfs::frontend::language::LanguageResources::Shutdown);
