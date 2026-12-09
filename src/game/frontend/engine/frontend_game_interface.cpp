#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/engine/frontend_game_interface.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::shape27 {
void* NFS_THISCALL CopyFourWordsBack(void* self, const void* source);
}
namespace nfs::frontend {
void NFS_THISCALL Draw_5a46a0(void* self, void* object);
void NFS_THISCALL Store_56fd80(void* self, unsigned value);

namespace {
typedef unsigned Word __attribute__((may_alias));

template <class T>
volatile T& Field(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(storage) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

// The two original callers prove ECX + one stack word, RET4. Physical tails
// capture the concrete void callees' opaque EAX without changing their APIs.
unsigned NFS_THISCALL __attribute__((naked, noipa)) NotifyReply(void*, void*) {
    asm volatile("jmp %P0" : : "i"(&Draw_5a46a0));
}
unsigned NFS_THISCALL __attribute__((naked, noipa)) PendingReply(void*, unsigned) {
    asm volatile("jmp %P0" : : "i"(&Store_56fd80));
}

struct ObjectVisitor {
    unsigned table;
    unsigned word;
};
static_assert(sizeof(ObjectVisitor) == 8);
}  // namespace

FrontendGameInterface* NFS_THISCALL FrontendGameInterface::Initialize(
    FrontendGameInterface* self) {
    auto* const fields = static_cast<volatile FrontendGameInterface*>(self);
    fields->table = NFS_AT(rdata_0089B438);
    fields->allowNotification = 1;
    fields->recordVariant = 0;
    return self;
}

void FrontendGameInterface::PrepareLoadedPackage(FEPackage* package) {
    FEPackage::InitializeObjectStates(package);
    const unsigned char alreadyAdvanced = Field<unsigned char>(package, 0x16);
    Field<unsigned char>(package, 0x14) = 1;
    if (alreadyAdvanced == 0) {
        void* const controller = Global<void*>(NFS_AT(publishedFrontendController));
        void* const engine = Field<void*>(controller, 0);
        FEPackage::AdvanceFrame(package, engine, 0);
    }
    FEPackageManager::Current()->OnPackageLoaded(package);
}

void FrontendGameInterface::VisitLoadedObjects(
    FEPackage* package, volatile unsigned* incoming) {
    // Native functors have trivial cleanup; no resource is owned by these
    // stack packets. The second visitor occupies the ORIGINAL package cell.
    ObjectVisitor first{NFS_AT(rdata_0089CBF0, 0x18),
                        reinterpret_cast<unsigned>(package)};
    package->VisitObjects(&first);
    incoming[0] = NFS_AT(rdata_0089B438, 0x68);
    package->VisitObjects(const_cast<unsigned*>(incoming));
    ObjectVisitor third{NFS_AT(loadedObjectVisitorTable), 4};
    package->VisitObjects(&third);
}

unsigned FrontendGameInterface::SelectRecordVariant() {
    const unsigned first = Global<Word>(::nfs::race::PublishedRaceStatus::Address());
    if (first != 0) {
        static_cast<volatile FrontendGameInterface*>(this)->recordVariant = 1;
        return first;
    }
    const unsigned database = Global<Word>(NFS_AT(bss_0091CF90));
    if (database != 0 &&
        ((Field<Word>(reinterpret_cast<void*>(database), 0x12c) >> 9) & 1u) != 0) {
        static_cast<volatile FrontendGameInterface*>(this)->recordVariant = 2;
        return database;
    }
    static_cast<volatile FrontendGameInterface*>(this)->recordVariant = 0;
    return database;
}

unsigned FrontendGameInterface::PackageLoadedFromCells(
    volatile unsigned* incoming, FrontendGameInterface* self) {
    auto* const package = reinterpret_cast<FEPackage*>(incoming[0]);
    self->PrepareLoadedPackage(package);
    self->VisitLoadedObjects(package, incoming);
    return self->SelectRecordVariant();
}

unsigned FrontendGameInterface::ApplyRecordTransform(FEObject* record) {
    const unsigned variant = static_cast<volatile FrontendGameInterface*>(this)
                                 ->recordVariant;
    const void* literal;
    if (variant == 0) {
        literal = reinterpret_cast<const void*>(NFS_AT(bss_0091CC28));
    } else if (variant == 1) {
        literal = reinterpret_cast<const void*>(NFS_AT(bss_0091CC14));
    } else if (variant == 2) {
        literal = reinterpret_cast<const void*>(NFS_AT(bss_0091CC38));
    } else {
        return variant;
    }
    return reinterpret_cast<unsigned>(::nfs::shape27::CopyFourWordsBack(
        Field<void*>(record, 0x2c), literal));
}

unsigned FrontendGameInterface::UpdateRecordFromCells(
    volatile unsigned* incoming, FrontendGameInterface* self) {
    auto* const record = reinterpret_cast<FEObject*>(incoming[0]);
    const unsigned flags = Field<Word>(record, 0x1c);
    const bool notify = (flags & 1u) == 0 &&
        static_cast<volatile FrontendGameInterface*>(self)->allowNotification != 0;
    unsigned reply = flags;
    if ((flags & 0x10u) != 0) {
        reply = self->ApplyRecordTransform(record);
    }
    if (notify) {
        reply = NotifyReply(Global<void*>(NFS_AT(bss_0091CFA8)), record);
    }
    return reply;
}

unsigned FrontendGameInterface::AdmitMessageFromCells(
    volatile unsigned* incoming, FrontendGameInterface* self) {
    void* const message = reinterpret_cast<void*>(incoming[0]);
    auto* const fields = static_cast<volatile FrontendGameInterface*>(self);
    fields->allowNotification = 1;
    if (Global<void*>(NFS_AT(bss_009257F8)) != nullptr &&
        Field<Word>(message, 0x10) != 0x942c98b5u) {
        fields->allowNotification = 0;
    }
    const char* const screen = Global<const char*>(NFS_AT(bss_0091CAD8));
    if (screen != nullptr) {
        const unsigned wanted = Field<Word>(message, 0x10);
        if (::nfs::str::HashUpperUnsigned(screen) != wanted) {
            fields->allowNotification = 0;
        }
    }
    const char* const package = Field<const char*>(message, 0xc);
    if (!FEPackageManager::Current()->UsesIdleList(package)) {
        fields->allowNotification = 0;
    }
    return PendingReply(Global<void*>(NFS_AT(bss_0091CFA8)),
                        reinterpret_cast<unsigned>(message));
}
}  // namespace nfs::frontend
