#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/save/memcard_list_detail.h"

namespace nfs::frontend {
namespace memcard_list_detail {
void* FindNamedPackage(const char* name,volatile unsigned* observedLength) {
    if (name == nullptr) return nullptr;
    void* const wrapper = Registry();
    unsigned length = 0;
    while (*reinterpret_cast<const volatile char*>(name+length)!=0) ++length;
    if (observedLength != nullptr) *observedLength = length;
    if (length == 0) return nullptr;
    if (Global<int>(NFS_AT(bss_0091D218))>0) return FEPackageManager::Current()->FindPackage(name);
    auto* const activeEngine = static_cast<FEngine*>(At<void*>(wrapper,0));
    void* const found = activeEngine->activePackages.FindByName(name);
    if (found != nullptr) return found;
    // Native keeps the wrapper, not the engine object across FindByName.
    auto* const idleEngine = static_cast<FEngine*>(At<void*>(wrapper,0));
    return idleEngine->FindIdlePackage(name);
}
} // namespace memcard_list_detail
namespace {
OptionRow* AllocateDisplayRow() {
    auto* row = static_cast<OptionRow*>(memory::runtime::Allocate(sizeof(OptionRow)));
    if (row != nullptr) {
        auto* fields = static_cast<volatile OptionRow*>(row);
        fields->table = NFS_AT(rdata_0089D344,4);
        fields->widgets.next = &row->widgets;
        fields->widgets.previous = &row->widgets;
        fields->mouseWidget = nullptr;
        fields->unk_24 = 0;
        fields->unk_20 = 0;
        fields->unk_1c = 0;
        fields->unk_18 = 0;
        fields->enabled = 1;
    }
    return row;
}
void AppendCaption(OptionRow* row,void* widget) {
    auto* holder = static_cast<OptionWidgetHolder*>(memory::runtime::Allocate(sizeof(OptionWidgetHolder)));
    OptionRowLink* cell = nullptr;
    if (holder != nullptr) {
        static_cast<volatile OptionWidgetHolder*>(holder)->table = NFS_AT(rdata_0089C2BC);
        static_cast<volatile OptionWidgetHolder*>(holder)->widget = widget;
        cell = &holder->link;
    }
    auto* head = reinterpret_cast<OptionRowLink*>(reinterpret_cast<unsigned>(row)+0xc);
    OptionRowLink* const tail = static_cast<volatile OptionRowLink*>(head)->previous;
    // Native allocation failures remain unchecked by this splice.
    static_cast<volatile OptionRowLink*>(tail)->next = cell;
    static_cast<volatile OptionRowLink*>(head)->previous = cell;
    static_cast<volatile OptionRowLink*>(cell)->previous = tail;
    static_cast<volatile OptionRowLink*>(cell)->next = head;
}
void* FindRowWidget(MemcardListScreen* screen,char* text,const char* format,unsigned row,bool caption) {
    str::FormatIgnoringSize(text,0x20,format,row);
    const char* const packageName = Package(screen);
    const unsigned key = str::HashUpperUnsigned(text);
    void* const package = FindNamedPackage(packageName);
    if (package == nullptr) return nullptr;
    void* const widget = FindByMatcher(package,reinterpret_cast<const void*>(key));
    return widget!=nullptr && caption && At<unsigned>(widget,0x18)!=2 ? nullptr : widget;
}
// The 0x24-byte data row has its own caption ring and borrowed file metadata.
struct __attribute__((may_alias)) FileRow {
    unsigned table;
    OptionRowLink listLink;
    OptionRowLink captions;
    unsigned char enabled;
    unsigned char unk_15[3];
    unsigned metadata18;
    unsigned metadata1C;
    unsigned unk_20;
};
static_assert(sizeof(FileRow)==0x24);
static_assert(offsetof(FileRow,metadata18)==0x18);
static_assert(offsetof(FileRow,metadata1C)==0x1c);
} // namespace
void MemcardListScreen::BuildDisplayRows(volatile unsigned& rowWord) {
    char text[0x20];
    unsigned heldRow = 1;
    rowWord = heldRow;
    do {
        OptionRow* const row = AllocateDisplayRow();
        void* const name = FindRowWidget(this,text,reinterpret_cast<const char*>(NFS_AT(rdata_0089E348)),heldRow,true);
        AppendCaption(row,name);
        void* const data = FindRowWidget(this,text,reinterpret_cast<const char*>(NFS_AT(rdata_0089E474)),rowWord,true);
        AppendCaption(row,data);
        void* const mouse = FindRowWidget(this,text,reinterpret_cast<const char*>(NFS_AT(rdata_0089E16C)),rowWord,false);
        static_cast<volatile OptionRow*>(row)->mouseWidget = mouse;
        sweep22::MarkSubtrees_586830(row);
        files.AdoptRow(row);
        heldRow = rowWord+1u;
        rowWord = heldRow;
    } while (__builtin_bit_cast(int,heldRow)<=8);
}
void MemcardListScreen::PublishDeviceChoice() {
    const unsigned choice = (Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags))&0xf0u)==0x30u ? 1u : 0u;
    View(this)->deviceChoice = choice;
    const auto* const words = reinterpret_cast<const volatile unsigned*>(NFS_AT(data_008F3A24));
    const unsigned first = words[choice];
    const char* const firstPackage = Package(this);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(firstPackage),0x48d4fcaeu,first);
    const unsigned second = words[View(this)->deviceChoice];
    const char* const secondPackage = Package(this);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(secondPackage),0x426c7b4du,second);
}
void MemcardListScreen::BindStartWidget(volatile unsigned& lengthWord) {
    const char* const packageName = Package(this);
    View(this)->files.unk_ac = 1;
    View(this)->files.inputMessage = 0x406415e3u;
    void* const package = FindNamedPackage(packageName,&lengthWord);
    void* const widget = package!=nullptr ? FindByMatcher(package,reinterpret_cast<const void*>(0xd276ba2fu)) : nullptr;
    files.pending = widget;
    files.MeasureBounds();
}
void* MemcardListScreen::AddRecord(const volatile unsigned* arguments) {
    auto* const row = static_cast<FileRow*>(memory::runtime::Allocate(sizeof(FileRow)));
    auto* const fields = static_cast<volatile FileRow*>(row);
    if (row != nullptr) {
        fields->captions.next = &row->captions;
        fields->captions.previous = &row->captions;
        fields->enabled = 1;
        fields->table = NFS_AT(rdata_0089E458,8);
    }
    const unsigned status = arguments[2];
    const unsigned name = arguments[0];
    const unsigned size = arguments[3];
    fields->metadata1C = status;
    fields->metadata18 = size;
    AddText_51dcf0(row,reinterpret_cast<const char*>(name),0);
    const unsigned description = arguments[1];
    AddText_51dcf0(row,reinterpret_cast<const char*>(description),0);
    PushEntry_5868e0(&files,row);
    MarkPeer_592710(&files,row);
    sweep22::Relayout_5926b0(&files,1);
    return row;
}
} // namespace nfs::frontend
