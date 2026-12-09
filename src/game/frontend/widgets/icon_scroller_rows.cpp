#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/original_data/owned_record_names.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/icon_scroller.h"

#include <bit>
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::frontend {
void ElementExtent_515520(void* element, float* width, float* height);
void SetField24_515b90(void* object, unsigned value);

int IconScroller::Signed(unsigned value) {
    return std::bit_cast<int>(value);
}

void* IconScroller::MakeItem() {
    void* const block = memory::runtime::Allocate(0x4c);
    if (block == nullptr) {
        return nullptr;
    }
    Item(block)->key = 0x43b6310fu;
    Item(block)->image = 0;
    Item(block)->xWord = 0;
    Item(block)->yWord = 0;
    Item(block)->disabled = 0;
    Item(block)->placeholder = 1;
    Item(block)->unk_2c = 0;
    Item(block)->unk_30 = 0;
    Item(block)->unk_34 = 0x3f800000u;
    Item(block)->unk_38 = 0x3f800000u;
    Item(block)->unk_3c = 0x3f800000u;
    Item(block)->unk_40 = 0x3f800000u;
    Item(block)->unk_44 = 1;
    Item(block)->unk_45 = 0;
    Item(block)->unk_46 = 0;
    Item(block)->unk_48 = 0;
    Item(block)->table = NFS_AT(iconPanelAndPackageTables);
    return block;
}

void* IconScroller::AddOption(void* option) {
    return AddOptionArgument(option);
}

void* IconScroller::AddOptionArgument(void*& argument) {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Format = int(char*, unsigned, const char*, ...);
    using Delete = void NFS_THISCALL(void*, int);
    using Current = void(void*, unsigned);
    char text[0x20];
    const int count = fields->itemCount;
    const char* const prefix = fields->imagePrefix;
    CodeAt<Format>(0x00515e20u)(text, 0x20,
        reinterpret_cast<const char*>(NFS_AT(numberedNameFormat)), prefix, count);
    void* const page = fields->package;
    const unsigned hash = ::nfs::str::HashUpperUnsigned(text);
    void* const image = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(page), hash, FEObjectKind::Image);
    void* const option = static_cast<void* volatile&>(argument);
    if (image == nullptr) {
        if (option != nullptr) {
            Slot<Delete>(option, 0)(option, 1);
        }
        return nullptr;
    }
    if (option == nullptr) {
        return nullptr;
    }
    fields->itemCount = Signed(static_cast<unsigned>(fields->itemCount) + 1u);
    static_cast<IconPanelItem*>(option)->AdoptImage(image);
    Item(option)->xWord = At<Word>(this, 0xe0);
    Item(option)->color = fields->targetColor;
    void* element = Item(option)->image;
    ElementExtent_515520(element,
        const_cast<Float*>(&Item(option)->width),
        const_cast<Float*>(&Item(option)->height));
    element = Item(option)->image;
    float height;
    // Native reuses the actual option argument as the second width output.
    ElementExtent_515520(element, reinterpret_cast<Float*>(&argument), &height);
    const long double gap = Load(fields->spacing);
    const long double previous = Load(At<Float>(this, 0xe0));
    const long double width = Load(*reinterpret_cast<volatile Float*>(&argument));
    Store(At<Float>(this, 0xe0), (gap + previous) + width);
    void* const link = reinterpret_cast<void*>(reinterpret_cast<unsigned>(option) + 4u);
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u);
    void* const tail = At<void*>(ring, 4);
    At<void*>(tail, 0) = link;
    At<void*>(ring, 4) = link;
    At<void*>(link, 4) = tail;
    At<void*>(link, 0) = ring;
    if (fields->selected == nullptr) {
        const unsigned capacity = static_cast<unsigned>(fields->windowCount);
        const int freshCount = fields->itemCount;
        if (freshCount > Signed(capacity + 1u)) {
            void* const before = fields->beforeWindow;
            void* const first = Record(Item(before)->next);
            fields->selected = first;
            void* const child = Item(first)->image;
            const unsigned key = At<Word>(child, 0x10);
            void* const freshPage = fields->package;
            CodeAt<Current>(0x00515e90u)(freshPage, key);
        }
    }
    return image;
}

void IconScroller::FillWindow() {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Add = void* NFS_THISCALL(void*, void*);
    int made = 0;
    while (made < fields->windowCount / 2) {
        void* const item = MakeItem();
        void* const image = Slot<Add>(this, 8)(this, item);
        if (image != nullptr) {
            SetField24_515b90(image, Item(::nfs::Opaque(item))->key);
        }
        made = Signed(static_cast<unsigned>(made) + 1u);
    }
    fields->beforeWindow = Record(fields->lastLink);
}

void IconScroller::RebuildWindow(int index) {
    RebuildWindowArgument(index);
}

void IconScroller::RebuildWindowArgument(const int& argument) {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Add = void* NFS_THISCALL(void*, void*);
    using NodeAt = void* NFS_THISCALL(void*, int);
    using Announce = void NFS_THISCALL(void*, void*);
    fields->afterWindow = Record(fields->lastLink);
    int made = 0;
    while (made < fields->windowCount / 2) {
        void* const item = MakeItem();
        void* const image = Slot<Add>(this, 8)(this, item);
        if (image != nullptr) {
            SetField24_515b90(image, At<Word>(::nfs::Opaque(item), 0xc));
        }
        made = Signed(static_cast<unsigned>(made) + 1u);
    }
    void* const after = fields->afterWindow;
    void* const standing = Record(Item(after)->next);
    int wanted = static_cast<const volatile int&>(argument);
    fields->afterWindow = standing;
    if (wanted > 0) {
        wanted = Signed(static_cast<unsigned>(wanted) +
            static_cast<unsigned>(fields->windowCount / 2));
    }
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u);
    void* const at = Record(CodeAt<NodeAt>(0x0045d380u)(ring,
        Signed(static_cast<unsigned>(wanted) - 1u)));
    void* picked;
    if (wanted != 0 && at != nullptr) {
        picked = Item(at)->key != 0x43b6310fu ? at :
            Record(Item(fields->afterWindow)->previous);
    } else {
        picked = Record(Item(fields->beforeWindow)->next);
    }
    Slot<Announce>(this, 0x28)(this, picked);
    const unsigned coordinate = fields->horizontal != 0 ? 0x14u : 0x18u;
    void* const current = fields->selected;
    const long double turned = -Load(At<Float>(current, coordinate));
    StoreAndKeep(At<Float>(this, 0x98), turned);
    if (!(turned == Load(fields->offset))) {
        fields->field_b8 = 2;
    }
    const unsigned second = fields->field_9c;
    const unsigned first = At<Word>(this, 0x98);
    At<Word>(this, 0x90) = first;
    At<Word>(this, 0x94) = second;
    fields->field_b8 = 0;
    if (fields->suspended == 0) {
        void* item = Record(fields->firstLink);
        while (item != Record(ring)) {
            AdvanceItem(item);
            item = Record(Item(::nfs::Opaque(item))->next);
        }
    }
    fields->rebuilt = 1;
}

void IconScroller::ClearItems() {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Pair = void(void*, unsigned, unsigned);
    using Delete = void NFS_THISCALL(void*, int);
    void* const ring = ::nfs::Opaque(reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u));
    void* const first = fields->firstLink;
    void* row = Record(first);
    void* const end = Record(ring);
    while (row != end) {
        const unsigned height = Item(row)->heightWord;
        const unsigned width = Item(row)->widthWord;
        void* const image = Item(row)->image;
        CodeAt<Pair>(0x005155e0u)(image, width, height);
        void* const freshImage = Item(row)->image;
        CodeAt<Pair>(0x00524cc0u)(freshImage, 0x492a2890u, 0x492a2890u);
        row = Record(Item(row)->next);
    }
    for (void* entry = At<void*>(ring, 0); entry != ring; entry = At<void*>(ring, 0)) {
        void* const next = At<void*>(entry, 0);
        void* const previous = At<void*>(entry, 4);
        At<void*>(previous, 0) = next;
        At<void*>(next, 4) = previous;
        void* const object = ::nfs::Opaque(reinterpret_cast<void*>(reinterpret_cast<unsigned>(entry) - 4u));
        if (object != nullptr) {
            Slot<Delete>(object, 0)(object, 1);
        }
    }
    fields->itemCount = 1;
    At<Word>(this, 0xe0) = 0;
}

void* NFS_THISCALL IconScroller::AddOptionStorage(IconScroller* scroller, void* option) {
    return scroller->AddOptionArgument(option);
}

void NFS_THISCALL IconScroller::RebuildWindowStorage(IconScroller* scroller, int index) {
    scroller->RebuildWindowArgument(index);
}

void NFS_THISCALL IconScroller::FillWindowStorage(IconScroller* scroller) {
    scroller->FillWindow();
}

void NFS_THISCALL IconScroller::ClearItemsStorage(IconScroller* scroller) {
    scroller->ClearItems();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005877a0, nfs::frontend::IconScroller::AddOptionStorage);
NFS_DIAGNOSTIC_CODE(0x005877a0, nfs::frontend::IconScroller::AddOptionStorage);
NFS_BIND_CODE(0x00592c90, nfs::frontend::IconScroller::RebuildWindowStorage);
NFS_DIAGNOSTIC_CODE(0x00592c90, nfs::frontend::IconScroller::RebuildWindowStorage);
NFS_BIND_CODE(0x00592bc0, nfs::frontend::IconScroller::FillWindowStorage);
NFS_DIAGNOSTIC_CODE(0x00592bc0, nfs::frontend::IconScroller::FillWindowStorage);
NFS_BIND_CODE(0x00592e70, nfs::frontend::IconScroller::ClearItemsStorage);
NFS_DIAGNOSTIC_CODE(0x00592e70, nfs::frontend::IconScroller::ClearItemsStorage);
