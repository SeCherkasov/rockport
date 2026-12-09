#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/online/ea_messenger.h"
#include "core/fill.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL LinkThenSettle_5922b0(void* self, void* item);
}  // namespace nfs::frontend
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using FormatFn = int(char* destination, int size, const char* format, ...);

using HashFn = unsigned(const char* text);


using LinkFn = void NFS_THISCALL(void* list, void* item);


void* OwnerOfName(const char* name) {
    if (name == nullptr) {
        return nullptr;
    }

    if (::nfs::TextLength(name) == 0u) {
        return nullptr;
    }

    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        return FEPackageManager::Current()->FindPackage(name);
    }

    void* const root = At<void*>(NFS_OBJ(publishedFrontendController), 0x0);
    void* const found = static_cast<FEngine*>(root)->activePackages.FindByName(name);
    if (found != nullptr) {
        return found;
    }
    return static_cast<FEngine*>(root)->FindIdlePackage(name);
}

void* WidgetOfKey(void* self, unsigned key) {
    void* const owner = OwnerOfName(At<const char*>(self, 0x10));
    if (owner == nullptr) {
        return nullptr;
    }
    return static_cast<FEPackage*>(owner)->FindObjectByHash(key);
}

void* WidgetOfKindOne(void* self, unsigned key) {
    void* const entry = WidgetOfKey(self, key);
    if (entry == nullptr) {
        return nullptr;
    }
    if (At<unsigned>(entry, 0x18) != 1u) {
        return nullptr;
    }
    return entry;
}

void RaiseAndWalk(void* self, unsigned key) {
    void* const entry = WidgetOfKey(self, key);
    if (entry == nullptr) {
        return;
    }
    At<unsigned>(entry, 0x1c) |= 0x02400001u;
    if (At<unsigned>(entry, 0x18) != 5u) {
        return;
    }
    int remaining = At<int>(entry, 0x60);
    if (remaining <= 0) {
        return;
    }
    void* node = At<void*>(entry, 0x64);
    do {
        FEObject::HideTree(reinterpret_cast<FEObject*>(node));
        node = At<void*>(node, 0x4);
        --remaining;
    } while (remaining != 0);
}

}  // namespace

namespace {
struct __attribute__((may_alias)) MessengerDisplayRow {
    OptionRow row;
    int displayIndex;
};
static_assert(sizeof(MessengerDisplayRow) == 0x30);
}

void OnlineEAMessenger::BuildRows() {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);
    void* const self = this;

    char line[0x20];

    for (int counter = 0; counter < 8;) {
        auto* row = static_cast<MessengerDisplayRow*>(memory::runtime::Allocate(sizeof(MessengerDisplayRow)));
        if (row != nullptr) {
            auto* fields = static_cast<volatile MessengerDisplayRow*>(row);
            fields->row.widgets.next = &row->row.widgets;
            fields->row.widgets.previous = &row->row.widgets;
            fields->row.mouseWidget = nullptr;
            fields->row.extentY = 0;
            fields->row.extentX = 0;
            fields->row.originY = 0;
            fields->row.originX = 0;
            fields->row.enabled = 1;
            fields->row.table = NFS_AT(rdata_0089E134, 0x10);
        }

        const int stepped = counter + 1;

        ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(
            line, 0x20, ::nfs::OpaqueAt<const char>(NFS_AT(rdata_0089DBD8)), stepped);
        const unsigned nameKey =
            ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(line);

        void* named = WidgetOfKey(self, nameKey);
        if (named != nullptr && At<unsigned>(named, 0x18) != 2u) {
            named = nullptr;
        }

        void* cell = memory::runtime::Allocate(sizeof(OptionWidgetHolder));
        if (cell != nullptr) {
            At<unsigned>(cell, 0x00) = NFS_AT(rdata_0089C2BC);
            At<void*>(cell, 0x0c) = named;
            cell = static_cast<unsigned char*>(cell) + 4;
        } else {
            cell = nullptr;
        }

        // Both of these can be the null the branch above just proved, and the
        // original reads and writes through them regardless.
        void* const hook = ::nfs::Opaque(cell);
        void* const list = ::nfs::Opaque(row);

        unsigned char* const anchor = static_cast<unsigned char*>(list) + 0xc;
        void* const tail = At<void*>(list, 0x10);
        *static_cast<void**>(tail) = hook;
        At<void*>(anchor, 0x4) = hook;
        At<void*>(hook, 0x4) = tail;
        At<void*>(hook, 0x0) = anchor;

        ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(
            line, 0x20, ::nfs::OpaqueAt<const char>(NFS_AT(rdata_0089E16C)), stepped);
        const unsigned mouseKey =
            ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(line);

        At<void*>(list, 0x14) = WidgetOfKey(self, mouseKey);

        ::nfs::Named<LinkFn>(&::nfs::frontend::LinkThenSettle_5922b0)(
            &roster, list);
        static_cast<volatile MessengerDisplayRow*>(list)->displayIndex = counter;

        counter = stepped;
    }

    fields->previousCategoryWidget = WidgetOfKindOne(self, 0xcf6f0439u);
    fields->nextCategoryWidget = WidgetOfKindOne(self, 0xaba93d3fu);
    fields->searchWidget = WidgetOfKindOne(self, 0xfa2ca290u);
    fields->inviteWidget = WidgetOfKindOne(self, 0x69ba0836u);
    fields->selectedWidget = WidgetOfKindOne(self, 0x69ba0837u);
    fields->acceptWidget = WidgetOfKindOne(self, 0x69ba0838u);
    fields->previousRowWidget = WidgetOfKindOne(self, 0x444969fdu);
    fields->nextRowWidget = WidgetOfKindOne(self, 0x444969feu);

    RaiseAndWalk(self, 0xb8a7c6ccu);
    RaiseAndWalk(self, 0x15a0bcafu);

}
} // namespace nfs::frontend
