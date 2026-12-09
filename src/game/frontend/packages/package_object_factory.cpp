#include "game/frontend/packages/package_reader.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/storage/multi_pool.h"
#include "game/frontend/widgets/fe_code_list_box.h"
#include "game/frontend/widgets/fe_group.h"
#include "game/frontend/widgets/fe_image.h"
#include "game/frontend/widgets/fe_list.h"
#include "game/frontend/widgets/fe_multi_image.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/festring.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {


namespace {

typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));

unsigned char* Bytes(void* object, unsigned offset) {
    return static_cast<unsigned char*>(object) + offset;
}

volatile Word& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(Bytes(object, offset));
}

volatile Pointer& Link(void* object, unsigned offset) {
    return *reinterpret_cast<volatile Pointer*>(Bytes(object, offset));
}

FEMultiPool* TrackPool() {
    return reinterpret_cast<FEMultiPool*>(
        OpaqueAt<unsigned char>(NFS_AT(bss_0091DD1C)));
}

using UnknownConstructor = void* NFS_THISCALL(void*);

template <class Widget>
FEObject* ConstructTypedWidget() {
    auto* const widget = static_cast<Widget*>(
        ::nfs::memory::runtime::Allocate(sizeof(Widget)));
    if (widget == nullptr) {
        // Native factories still publish through the failed allocation.
        return reinterpret_cast<FEObject*>(Opaque(widget));
    }
    widget->Initialize();
    return reinterpret_cast<FEObject*>(widget);
}

FEObject* ConstructUnknownWidget(unsigned size, unsigned constructor) {
    void* const storage = ::nfs::memory::runtime::Allocate(size);
    if (storage == nullptr) {
        return static_cast<FEObject*>(Opaque(storage));
    }
    return static_cast<FEObject*>(
        CodeAt<UnknownConstructor>(constructor)(storage));
}

}  // namespace

FEObject* PackageReader::ConstructWidget(unsigned kind) {
    switch (kind) {
    case 1:
        return ConstructTypedWidget<FEImage>();
    case 2:
        return ConstructTypedWidget<FEString>();
    case 3:
        return ConstructTypedWidget<FEObject>();
    case 4:
        return ConstructTypedWidget<FEList>();
    case 5:
        return ConstructTypedWidget<FEGroup>();
    case 6:
        return ConstructTypedWidget<FECodeListBox>();
    case 7:
        return ConstructUnknownWidget(0x60, 0x005bc1f0u);
    case 9:
        return ConstructUnknownWidget(0x60, 0x005bebc0u);
    case 10:
        return ConstructUnknownWidget(0x60, 0x005bee20u);
    case 11:
        return ConstructUnknownWidget(0x5c, 0x005bc6c0u);
    case 12:
        return ConstructTypedWidget<FEMultiImage>();
    default:
        return ConstructTypedWidget<FEObject>();
    }
}

unsigned PackageReader::TrackStorageSize(unsigned kind) {
    const unsigned count = Field(this, 0x30);
    if (count != 0) {
        void* const table = Link(this, 0x34);
        for (unsigned index = 0; index < count; ++index) {
            if (Field(table, index * 8) == kind) {
                return Field(table, index * 8 + 4);
            }
        }
    }
    return 0;
}

// 5BEE70: the kind is held before constructor callbacks; source/count/table
// are read later at their native stages.
__attribute__((noipa))
FEObject* PackageReader::CreateKindHeld(PackageReader* self, unsigned kind) {
    if (kind == 0) {
        return nullptr;
    }
    FEObject* const object = ConstructWidget(kind);
    if (kind == 6) {
        void* const source = Link(self, 0x38);
        Link(object, 0x5c) = source;
    }
    Field(object, 0x18) = kind;
    const unsigned wanted = self->TrackStorageSize(kind);
    FEMultiPool::Release(TrackPool(), Link(object, 0x2c));
    Link(object, 0x2c) = nullptr;
    void* const storage = FEMultiPool::Allocate(TrackPool(), wanted);
    Field(object, 0x30) = wanted;
    Link(object, 0x2c) = storage;
    return object;
}

}  // namespace nfs::frontend
