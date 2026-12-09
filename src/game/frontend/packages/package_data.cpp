#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/package_data.h"
#include "game/frontend/packages/package_factories.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::memory {
void HeapFree(void* block);
}
namespace nfs::sweep22 {
// This existing adapter transports the hash in EDI to the finite builder.
void* BuildPage_571d60(void* page, void* extra, unsigned hash);
}
namespace nfs::frontend {
namespace {
template<class T>
volatile T& ReadGlobal(unsigned address) {
    return *OpaqueAt<volatile T>(address);
}

struct __attribute__((may_alias)) ImagePrefix {
    unsigned magic;
    unsigned unk_04;
    unsigned format;
    unsigned unk_0c;
    unsigned version;
    unsigned char unk_14[0x14];
    char name[1];
};
static_assert(offsetof(ImagePrefix, name) == 0x28);

struct RenderVisitor {
    unsigned table;
    void* info;
    unsigned word;
};
static_assert(sizeof(RenderVisitor) == 0xc);

struct UnloadScope {
    FEPackageData* record;
    FEPackage* infoPackage;
    RenderVisitor visitor;
    volatile bool armed = true;
};

void UnloadPackage(void* payload) {
    auto& scope = *static_cast<UnloadScope*>(payload);
    auto* const record = static_cast<volatile FEPackageData*>(scope.record);
    void* const info = scope.infoPackage->RenderInfo();
    FEPackage* const objectsPackage = record->package;
    scope.visitor.info = info;
    objectsPackage->VisitObjects(&scope.visitor);

    FEPackage* const enginePackage = record->package;
    void** const engineHolder = ReadGlobal<void**>(NFS_AT(publishedFrontendController));
    void* const engine = *static_cast<void* volatile*>(engineHolder);
    using Unload = void NFS_THISCALL(void*, void*);
    CodeAt<Unload>(0x005be6a0u)(engine, enginePackage);
    void* const handler = record->handler;
    if (handler != nullptr) {
        using Delete = void NFS_THISCALL(void*, unsigned);
        (*reinterpret_cast<Delete***>(handler))[0](handler, 1);
    }
    FEPackage* const package = record->package;
    record->handler = nullptr;
    if (package != nullptr) {
        static_cast<volatile FEPackage*>(package)->data = nullptr;
    }
    FEPackageChunk* const chunk = record->header;
    record->package = nullptr;
    if (static_cast<volatile FEPackageChunk*>(chunk)->kind == 0x30210u) {
        memory::HeapFree(record->image);
        record->image = nullptr;
    }
    scope.armed = false;
}

void ResetUnloadVisitor(void* payload) {
    auto& scope = *static_cast<UnloadScope*>(payload);
    if (scope.armed) {
        scope.armed = false;
        static_cast<volatile RenderVisitor*>(&scope.visitor)->table =
            NFS_AT(rdata_0089B05C, 8);
    }
}
}  // namespace

FEPackageData* FEPackageData::Initialize(FEPackageChunk* chunk) {
    auto* const fields = static_cast<volatile FEPackageData*>(this);
    fields->table = NFS_AT(rdata_008A1294, 8);
    fields->useIdleList = 1;
    fields->header = chunk;
    fields->handler = nullptr;
    fields->package = nullptr;
    fields->unk_0c = 0;
    fields->unk_10 = 0;
    fields->permanent = 0;
    fields->factory = nullptr;
    fields->unk_2c = 0;
    fields->unk_30 = 0;
    fields->argument = 0;

    const unsigned kind = static_cast<volatile FEPackageChunk*>(chunk)->kind;
    if (kind == 0x30203u) {
        fields->image = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(chunk) + 8u);
    } else if (kind == 0x30210u) {
        fields->image = nullptr;
    }

    unsigned wanted = 0;
    const unsigned again = static_cast<volatile FEPackageChunk*>(chunk)->kind;
    if (again == 0x30203u) {
        auto* const image = static_cast<volatile ImagePrefix*>(fields->image);
        if (image->magic == 0xe76e4546u && image->format == 0x64486b50u &&
                image->version >= 0x20000u) {
            wanted = str::HashUpperUnsigned(const_cast<const char*>(image->name));
        }
    } else if (again == 0x30210u) {
        wanted = static_cast<volatile FEPackageChunk*>(chunk)->unk_08;
    }
    fields->factory = FEPackageFactory::FindByHash(wanted);
    return this;
}

void NFS_THISCALL FEPackageData::Destroy(FEPackageData* self) {
    auto* const fields = static_cast<volatile FEPackageData*>(self);
    FEPackageChunk* const chunk = fields->header;
    fields->table = NFS_AT(rdata_008A1294, 8);
    const unsigned kind = static_cast<volatile FEPackageChunk*>(chunk)->kind;
    if (kind != 0x30203u && kind == 0x30210u) {
        memory::HeapFree(fields->image);
    }
    fields->image = nullptr;
}

__attribute__((naked, noipa)) FEPackageData* NFS_THISCALL
FEPackageData::DeleteEntry(FEPackageData*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&Destroy, &memory::runtime::ReleaseUnspecified);
}

unsigned FEPackageData::Activate(FEPackage* page, unsigned extraWord) {
    auto* const fields = static_cast<volatile FEPackageData*>(this);
    fields->package = page;
    static_cast<volatile FEPackage*>(page)->data = this;
    volatile unsigned& counter = ReadGlobal<unsigned>(NFS_AT(bss_0091D218));
    const unsigned before = counter;
    counter = before + 1u;

    FEPackageChunk* const chunk = fields->header;
    const unsigned kind = static_cast<volatile FEPackageChunk*>(chunk)->kind;
    unsigned hash = 0;
    if (kind == 0x30203u) {
        auto* const image = static_cast<volatile ImagePrefix*>(fields->image);
        if (image->magic == 0xe76e4546u && image->format == 0x64486b50u &&
                image->version >= 0x20000u) {
            hash = str::HashUpperUnsigned(const_cast<const char*>(image->name));
        }
    } else if (kind == 0x30210u) {
        hash = static_cast<volatile FEPackageChunk*>(chunk)->unk_08;
    }
    fields->handler = sweep22::BuildPage_571d60(
        page, reinterpret_cast<void*>(extraWord), hash);
    fields->unk_0c = static_cast<volatile FEPackage*>(page)->unk_20;
    // The native counter has no unwind rollback.
    const unsigned result = counter - 1u;
    counter = result;
    return result;
}

void FEPackageData::Unload() {
    auto* const fields = static_cast<volatile FEPackageData*>(this);
    FEPackage* const firstPackage = fields->package;
    if (firstPackage == nullptr) {
        return;
    }
    firstPackage->VisitRenderBindings();
    UnloadScope scope;
    scope.record = this;
    scope.visitor.table = NFS_AT(rdata_0089B438, 0x78);
    scope.infoPackage = fields->package;
    scope.visitor.word = ReadGlobal<unsigned>(NFS_AT(bss_0091CFA8));
    platform::RunWithRuntimeCleanup(UnloadPackage, ResetUnloadVisitor, &scope);
}

}  // namespace nfs::frontend
