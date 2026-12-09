#include "game/frontend/screens/disc_error_pc.h"

#include "core/hook.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void Callback_5981a0(void*);
void* SelectByName(const char* package, const void* key);
void MarkSubtree(void* object);
}
namespace nfs::str { unsigned Hash(const char* text); }

namespace nfs::frontend {
namespace {
unsigned Table() {
    return NFS_AT(rdata_008A1D58, __builtin_offsetof(::nfs::copy::Rdata_008A1D58, field_1C));
}
struct DiscErrorCreation {
    void* const volatile& setup;
    DiscErrorPC* volatile storage = nullptr;
    volatile bool armed = false;
    DiscErrorPC* result = nullptr;
    static void Build(void* payload) {
        auto& c = *static_cast<DiscErrorCreation*>(payload);
        DiscErrorPC* const storage = static_cast<DiscErrorPC*>(
            ::nfs::memory::runtime::Allocate(0x30));
        c.storage = storage;
        c.armed = true; // Native factory credits even a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup; // Late original public S4, after allocation.
            c.result = DiscErrorPC::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<DiscErrorCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

DiscErrorPC* DiscErrorPC::CreateBorrowed(void* const volatile& setup) {
    DiscErrorCreation c{setup};
    platform::RunWithRuntimeCleanup(DiscErrorCreation::Build,
                                    DiscErrorCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native59AB80..59ABDA,91bytes,cdecl1/bareRET/full constructor pointer.
DiscErrorPC* DiscErrorPC::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}

void DiscErrorPC::RequestMarketingTexture(volatile unsigned& key) {
    key = ::nfs::str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008A1D58)));
    // Native598236 writes the hash to original S4 and passes that same address.
    file::StreamEntryRequests::LoadTextures(const_cast<const unsigned*>(&key), 1,
                                           &Callback_5981a0, nullptr, 0);
}

void DiscErrorPC::HideMarketingBlurb() {
    const char* const package = static_cast<volatile DiscErrorPC*>(this)->base.packageName;
    void* const object = SelectByName(package, reinterpret_cast<const void*>(0x505e82bfu));
    MarkSubtree(object);
}

struct DiscErrorPC::Construction {
    DiscErrorPC* self;
    void* setup;
    volatile unsigned& incoming;
    volatile bool baseArmed = false;
    static void Build(void* payload) {
        auto& c = *static_cast<Construction*>(payload);
        c.self->base.Initialize(c.setup);
        auto* const fields = static_cast<volatile DiscErrorPC*>(c.self);
        fields->base.table = Table();
        c.baseArmed = true;
        fields->unk_2c = 0;
        c.self->RequestMarketingTexture(c.incoming);
        c.self->HideMarketingBlurb();
        c.baseArmed = false;
    }
    static void ReleaseBase(void* payload) {
        auto& c = *static_cast<Construction*>(payload);
        if (c.baseArmed) {
            c.baseArmed = false;
            c.self->base.Destroy();
        }
    }
};

DiscErrorPC* DiscErrorPC::ConstructFromCell(DiscErrorPC* self, volatile unsigned& incoming) {
    Construction c{self, reinterpret_cast<void*>(incoming), incoming};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::ReleaseBase, &c);
    return self;
}

// Native5981E0..598269,138bytes,thiscall1/RET4/full held self pointer.
DiscErrorPC* NFS_THISCALL DiscErrorPC::Construct(DiscErrorPC*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&ConstructFromCell) : "memory");
}

// Native598290..59829A,11bytes; no extra texture-release policy is invented.
void NFS_THISCALL DiscErrorPC::Destroy(DiscErrorPC* self) {
    static_cast<volatile DiscErrorPC*>(self)->base.table = Table();
    self->base.Destroy();
}

DiscErrorPC* DiscErrorPC::DeleteFromFlags(DiscErrorPC* self,
                                        const volatile unsigned char& flags) {
    Destroy(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

// Native598270..59828D,30bytes; original S4 BYTE is read only after Destroy.
DiscErrorPC* NFS_THISCALL DiscErrorPC::Delete(DiscErrorPC*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059ab80, nfs::frontend::DiscErrorPC::Create);
NFS_DIAGNOSTIC_CODE(0x0059ab80, nfs::frontend::DiscErrorPC::Create);
NFS_BIND_CODE(0x005981e0, nfs::frontend::DiscErrorPC::Construct);
NFS_DIAGNOSTIC_CODE(0x005981e0, nfs::frontend::DiscErrorPC::Construct);
NFS_BIND_CODE(0x00598290, nfs::frontend::DiscErrorPC::Destroy);
NFS_DIAGNOSTIC_CODE(0x00598290, nfs::frontend::DiscErrorPC::Destroy);
NFS_BIND_CODE(0x00598270, nfs::frontend::DiscErrorPC::Delete);
NFS_DIAGNOSTIC_CODE(0x00598270, nfs::frontend::DiscErrorPC::Delete);
