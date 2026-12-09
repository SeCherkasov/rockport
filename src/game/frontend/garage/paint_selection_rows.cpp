#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/garage/selectable_part_record.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/paint_selection_detail.h"
#include "game/frontend/garage/carcustomizemanager.h"

namespace nfs::frontend {
struct PaintSelectionScreen::PaintList {
    PaintSelectionScreen* screen;
    const volatile unsigned* wanted;
    unsigned slot;
    PaintRingLink head;
};
void PaintSelectionScreen::BuildDefaultPaint(unsigned slot) {
    auto* const option=static_cast<PaintOption*>(memory::runtime::Allocate(sizeof(PaintOption)));
    if (option!=nullptr) {
        At<void*>(option,0xc)=nullptr;
        At<unsigned>(option,0x14)=0;
        At<unsigned>(option,0x24)=0;
        At<unsigned>(option,0)=NFS_AT(rdata_008B7518);
        At<unsigned>(option,0x10)=slot;
        At<unsigned>(option,0x18)=7;
        At<unsigned char>(option,0x1c)=0;
        At<unsigned>(option,0x20)=1;
        At<unsigned char>(option,0x28)=0;
    }
    unsigned flags=1;
    if (CodeAt<unsigned char NFS_THISCALL(void*,void*)>(0x007a4df0u)(Menu(),option)!=0) flags=0x11;
    else if (CodeAt<unsigned NFS_THISCALL(void*,void*)>(0x007aeca0u)(Menu(),option)!=0) flags=0x21;
    At<unsigned>(option,0x20)=flags;
    AppendOption(this,option,0x60a662f5u,nullptr,0);
}
void PaintSelectionScreen::SelectPaintRow(int row) {
    if (View(this)->parts.menu.active!=0) {
        At<unsigned char>(&parts.menu.scroller,0xf0)=0;
        At<unsigned char>(&parts.menu.scroller,0xed)=1;
        At<unsigned char>(&parts.menu.scroller,0xee)=0;
        At<unsigned>(&parts.menu.scroller,0xe4)=0;
    }
    Slot<void NFS_THISCALL(void*,int)>(&parts.menu.scroller,0x40)(&parts.menu.scroller,row);
}
void PaintSelectionScreen::AppendMatchingPaints(PaintList& list,int swatchKind) {
    unsigned row=2;
    int selected=1;
    while (At<PaintRingLink*>(&list.head,0)!=&list.head) {
        auto* const first=Option(At<PaintRingLink*>(&list.head,0));
        unsigned hash=ReadAttribute(At<void*>(first,0xc),0xebb03e66u);
        if (View(this)->namedPalette==0) hash=str::HashSeeded(reinterpret_cast<const char*>(NFS_AT(rdata_008B7D94)),hash);
        // The first candidate is fetched again after the attribute/hash calls.
        void* const part=At<void*>(Option(At<PaintRingLink*>(&list.head,0)),0xc);
        const unsigned name=str::Hash(reinterpret_cast<const char*>(NFS_AT(nameFieldToken)));
        const unsigned brand=ReadAttribute(part,name);
        if (hash!=brand) {
            DeleteOption(UnlinkFirst(list.head));
            continue;
        }
        void* const swatch=CodeAt<void* NFS_THISCALL(void*,unsigned,int)>(0x007b5ef0u)(Menu(),View(this)->parts.category,swatchKind);
        auto* const taken=UnlinkFirst(list.head);
        const unsigned extra = CustomizationPartOffers::SelectionStatus(
            reinterpret_cast<const SelectablePartRecord*>(taken), 0);
        AppendOption(this,taken,hash,swatch,extra);
        const unsigned value=ReadAttribute(At<void*>(taken,0xc),0xebb03e66u);
        if (value==*list.wanted) selected=__builtin_bit_cast(int,row);
        ++row;
    }
    const int pending=Global<int>(NFS_AT(bss_009B9E84));
    SelectPaintRow(pending!=0 ? pending : selected);
    if (pending!=0) Global<int>(NFS_AT(bss_009B9E84))=0;
}
void PaintSelectionScreen::GatherAndAppend(void* payload) {
    auto& list=*static_cast<PaintList*>(payload);
    unsigned collectionKey = list.slot;
    auto* const partList = reinterpret_cast<SelectablePartList*>(&list.head);
    const unsigned wanted = 0u;
    static_cast<CarCustomizeManager*>(Menu())->CollectSelectableParts(collectionKey, partList, wanted);
    int kind=CodeAt<int(unsigned,int)>(0x005768a0u)(list.slot,0);
    if (kind==0x2c) kind=1;
    else if (kind==0x2e) kind=2;
    else if (kind==0x30) kind=3;
    list.screen->AppendMatchingPaints(list,kind);
}
void PaintSelectionScreen::ReleaseCandidates(void* payload) {
    auto& list=*static_cast<PaintList*>(payload);
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(&list.head)->Clear();
}
void PaintSelectionScreen::BuildPaintRows(const volatile unsigned& wanted) {
    View(this)->parts.closeTick=0;
    View(this)->parts.closePending=1;
    auto* const options=&parts.menu.scroller;
    Slot<void NFS_THISCALL(void*)>(options,0xc)(options);
    Slot<void NFS_THISCALL(void*)>(options,0x3c)(options);
    const unsigned slot=sweep51::Slot_7a7030(this);
    BuildDefaultPaint(slot);
    PaintList list{this,&wanted,slot,{nullptr,nullptr}};
    list.head.next=&list.head;
    list.head.previous=&list.head;
    platform::RunWithRuntimeCleanup(GatherAndAppend,ReleaseCandidates,&list);
}
} // namespace nfs::frontend
