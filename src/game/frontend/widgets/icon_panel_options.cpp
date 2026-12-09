#include "game/frontend/packages/fepackage.h"
#include "core/hook.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/widgets/icon_panel.h"

#include <bit>
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* Concat(char*, const char*, const char*);
unsigned HashUpperUnsigned(const char*);
}  // namespace nfs::str
namespace nfs::frontend {

namespace {
struct __attribute__((may_alias)) RingLink {
    void* next;
    void* previous;
};
using RawWord = unsigned __attribute__((may_alias));

void* Head(const IconPanel* panel) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(panel) + 4u);
}
IconPanelItem* Node(void* link) {
    return link == nullptr ? nullptr : reinterpret_cast<IconPanelItem*>(
        reinterpret_cast<unsigned>(link) - 4u);
}
unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile RawWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}
}  // namespace

IconPanelItem* IconPanel::First() {
    return Node(static_cast<volatile IconPanel*>(this)->firstLink);
}

bool IconPanel::IsFirst(const void* option) {
    return option == Node(static_cast<volatile IconPanel*>(this)->firstLink);
}

bool IconPanel::IsLast(const void* option) {
    return option == Node(static_cast<volatile IconPanel*>(this)->lastLink);
}

bool IconPanel::IsEnd(const void* option) {
    return option == Node(Head(this));
}

void IconPanel::ClearOptions() {
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(Head(this))->Clear();
    static_cast<volatile IconPanel*>(this)->nextImageIndex = 1;
}

void* IconPanel::AddOption(IconPanelItem* option) {
    void* argument = option;
    return AddOptionArgument(argument);
}

void* IconPanel::AddOptionArgument(void* const& argument) {
    auto* const fields = static_cast<volatile IconPanel*>(this);
    char pattern[0x20];
    char text[0x20];
    const char* const prefix = fields->imagePrefix;
    str::Concat(pattern, prefix,
                reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)));
    const unsigned index = fields->nextImageIndex;
    using Format = int(char*, unsigned, const char*, ...);
    CodeAt<Format>(0x00515e20u)(text, 0x20, pattern, index);
    void* const package = fields->package;
    const unsigned hash = str::HashUpperUnsigned(text);
    void* const image = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(package), hash, FEObjectKind::Image);
    if (image == nullptr) {
        return nullptr;
    }
    const unsigned previousIndex = fields->nextImageIndex;
    auto* const option = static_cast<IconPanelItem*>(
        static_cast<void* const volatile&>(argument));
    fields->nextImageIndex = previousIndex + 1u;
    if (option == nullptr) {
        return nullptr;
    }
    option->AdoptImage(image);
    auto* const tail = static_cast<volatile RingLink*>(fields->lastLink);
    void* const linkAddress = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(option) + 4u);
    auto* const link = static_cast<volatile RingLink*>(linkAddress);
    void* const head = Head(this);
    tail->next = linkAddress;
    static_cast<volatile RingLink*>(head)->previous = linkAddress;
    link->previous = const_cast<RingLink*>(tail);
    link->next = head;
    if (fields->selected == nullptr) {
        IconPanelItem* const first = Node(fields->firstLink);
        void* const currentPackage = fields->package;
        fields->selected = first;
        void* const firstImage = static_cast<volatile IconPanelItem*>(first)->image;
        const unsigned button = Word(firstImage, 0x10);
        using Current = void(void*, unsigned);
        CodeAt<Current>(0x00515e90u)(currentPackage, button);
    }
    return image;
}

IconPanelItem* IconPanel::OptionAt(int index) {
    if (index < 1) {
        return nullptr;
    }
    void* link = static_cast<volatile IconPanel*>(this)->firstLink;
    unsigned position = 1;
    for (;;) {
        IconPanelItem* const item = Node(link);
        if (item == Node(Head(this))) {
            return nullptr;
        }
        if (position == static_cast<unsigned>(index)) {
            return item;
        }
        link = static_cast<volatile IconPanelItem*>(item)->next;
        ++position;
    }
}

int IconPanel::IndexOf(const void* option) {
    if (option == nullptr) {
        return -1;
    }
    void* link = static_cast<volatile IconPanel*>(this)->firstLink;
    unsigned index = 1;
    for (;;) {
        IconPanelItem* const item = Node(link);
        if (item == Node(Head(this))) {
            return -1;
        }
        if (item == option) {
            return std::bit_cast<int>(index);
        }
        link = static_cast<volatile IconPanelItem*>(item)->next;
        ++index;
    }
}

void IconPanel::ForwardMessage(unsigned message, unsigned key, unsigned first,
                               unsigned second) {
    ForwardMessageArguments(message, key, first, second);
}

void IconPanel::ForwardMessageArguments(
    const unsigned& message, const unsigned& key, const unsigned& first,
    const unsigned& second) {
    auto* const fields = static_cast<volatile IconPanel*>(this);
    void* const listener = fields->selected;
    if (listener == nullptr) {
        return;
    }
    const unsigned currentKey = static_cast<const volatile unsigned&>(key);
    if (currentKey != Word(listener, 0x10)) {
        return;
    }
    const unsigned package = reinterpret_cast<unsigned>(fields->package);
    const unsigned table = Word(listener, 0);
    const unsigned secondWord = static_cast<const volatile unsigned&>(second);
    const unsigned firstWord = static_cast<const volatile unsigned&>(first);
    const unsigned currentMessage = static_cast<const volatile unsigned&>(message);
    using Notify = void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                     unsigned, unsigned);
    auto* const callback = reinterpret_cast<Notify*>(Word(
        reinterpret_cast<void*>(table), 4));
    callback(listener, package, currentMessage, currentKey, firstWord, secondWord);
}

IconPanelItem* NFS_THISCALL IconPanel::FirstStorage(IconPanel* panel) {
    return panel->First();
}
unsigned char NFS_THISCALL IconPanel::IsFirstStorage(IconPanel* panel, const void* option) {
    return panel->IsFirst(option);
}
unsigned char NFS_THISCALL IconPanel::IsLastStorage(IconPanel* panel, const void* option) {
    return panel->IsLast(option);
}
bool NFS_THISCALL IconPanel::IsEndStorage(IconPanel* panel, const void* option) {
    return panel->IsEnd(option);
}
void NFS_THISCALL IconPanel::ClearOptionsStorage(IconPanel* panel) {
    panel->ClearOptions();
}
void NFS_THISCALL IconPanel::ForwardMessageStorage(IconPanel* panel,
    unsigned message, unsigned key, unsigned first, unsigned second) {
    panel->ForwardMessageArguments(message, key, first, second);
}
void* NFS_THISCALL IconPanel::AddOptionStorage(IconPanel* panel, void* option) {
    return panel->AddOptionArgument(option);
}
IconPanelItem* NFS_THISCALL IconPanel::OptionAtStorage(IconPanel* panel, int index) {
    return panel->OptionAt(index);
}
int NFS_THISCALL IconPanel::IndexOfStorage(IconPanel* panel, const void* option) {
    return panel->IndexOf(option);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00528010, nfs::frontend::IconPanel::FirstStorage);
NFS_DIAGNOSTIC_CODE(0x00528010, nfs::frontend::IconPanel::FirstStorage);

NFS_BIND_CODE(0x00528020, nfs::frontend::IconPanel::IsFirstStorage);
NFS_DIAGNOSTIC_CODE(0x00528020, nfs::frontend::IconPanel::IsFirstStorage);

NFS_BIND_CODE(0x00528050, nfs::frontend::IconPanel::IsLastStorage);
NFS_DIAGNOSTIC_CODE(0x00528050, nfs::frontend::IconPanel::IsLastStorage);

NFS_BIND_CODE(0x00528080, nfs::frontend::IconPanel::IsEndStorage);
NFS_DIAGNOSTIC_CODE(0x00528080, nfs::frontend::IconPanel::IsEndStorage);

NFS_BIND_CODE(0x005280b0, nfs::frontend::IconPanel::ClearOptionsStorage);
NFS_DIAGNOSTIC_CODE(0x005280b0, nfs::frontend::IconPanel::ClearOptionsStorage);

NFS_BIND_CODE(0x005732f0, nfs::frontend::IconPanel::ForwardMessageStorage);
NFS_DIAGNOSTIC_CODE(0x005732f0, nfs::frontend::IconPanel::ForwardMessageStorage);

NFS_BIND_CODE(0x00587030, nfs::frontend::IconPanel::AddOptionStorage);
NFS_DIAGNOSTIC_CODE(0x00587030, nfs::frontend::IconPanel::AddOptionStorage);

NFS_BIND_CODE(0x005870f0, nfs::frontend::IconPanel::OptionAtStorage);
NFS_DIAGNOSTIC_CODE(0x005870f0, nfs::frontend::IconPanel::OptionAtStorage);

NFS_BIND_CODE(0x00587140, nfs::frontend::IconPanel::IndexOfStorage);
NFS_DIAGNOSTIC_CODE(0x00587140, nfs::frontend::IconPanel::IndexOfStorage);
