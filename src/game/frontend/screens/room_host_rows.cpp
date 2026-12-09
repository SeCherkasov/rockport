#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/packages/package_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/room_host_screen.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void MarkSubtree(void*);
void* NFS_THISCALL FindByName_5b5b70(void*, const char*);
void* NFS_THISCALL FindByName_5b7580(void*, const char*);
void* NFS_THISCALL SlotAt8_78bbe0(void*);
void NFS_THISCALL Select_5929d0(void*, void*);
}
namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}

namespace nfs::frontend {
namespace {
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
const char* Package(RoomHostScreen* screen) {
    return Field<const char*>(screen, 0x10);
}
#define ROOM_CLOBBERS "eax", "ecx", "edx", "cc", "memory", \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

struct __attribute__((may_alias)) RowCell {
    unsigned volatile table;
    RoomHostLink link;
    void* volatile widget;
};
struct __attribute__((may_alias)) CaptionRow {
    unsigned volatile table;
    unsigned char unk_04[8];
    RoomHostLink links;
    unsigned char volatile enabled;
    unsigned char unk_15[3];
    unsigned volatile message;
};
static_assert(sizeof(RowCell) == 0x10);
static_assert(offsetof(RowCell, widget) == 0xc);
static_assert(sizeof(CaptionRow) == 0x1c);
static_assert(offsetof(CaptionRow, message) == 0x18);

unsigned char __attribute__((noipa, optimize("no-omit-frame-pointer")))
PublishPanels(RoomHostScreen* screen) {
    unsigned flags;
    // Place leaves three words. SetPanels reuses those cells for raw values;
    // the following three publications retain all 17 outgoing words until ADD68.
    asm volatile("movl %[self],%%eax\n\t"
        "leal 472(%%eax),%%esi\n\tleal 336(%%eax),%%edi\n\tleal 404(%%eax),%%ebx\n\t"
        "movl 16(%%eax),%%eax\n\tpushl %%esi\n\tpushl %%edi\n\tpushl %%ebx\n\tpushl %%eax\n\t"
        "call " NFS_ASM_CODE(5322736) "\n\t"
        "movl " NFS_ASM_AT(bss_0091CA80, +0x0, 0x0091ca80) ",%%ecx\n\taddl $4,%%esp\n\taddl $28,%%ecx\n\t"
        "movl (%%ecx),%%eax\n\tmovl %%esp,%%edx\n\tmovl %%eax,(%%edx)\n\t"
        "movl 4(%%ecx),%%eax\n\tmovl 8(%%ecx),%%ecx\n\tpushl %%esi\n\t"
        "movl %%eax,4(%%edx)\n\tpushl %%edi\n\tmovl %%ecx,8(%%edx)\n\t"
        "movl %[self],%%eax\n\tmovl 16(%%eax),%%edx\n\tpushl %%ebx\n\tpushl %%edx\n\t"
        "call " NFS_ASM_CODE(5322848) "\n\t"
        "movl " NFS_ASM_AT(bss_0091CA80, +0x0, 0x0091ca80) ",%%eax\n\tmovl 24(%%eax),%%ecx\n\t"
        "movl %[self],%%eax\n\tmovl 16(%%eax),%%edx\n\t"
        "pushl %%ecx\n\tpushl $0xb2756356\n\tpushl %%edx\n\tcall " NFS_ASM_CODE(5394976) "\n\t"
        "movl " NFS_ASM_AT(bss_0091CA80, +0x0, 0x0091ca80) ",%%eax\n\t"
        "movl %[self],%%ecx\n\tmovl 16(%%ecx),%%ecx\n\taddl $42,%%eax\n\t"
        "pushl %%eax\n\tpushl $0xeb406fec\n\tpushl %%ecx\n\tcall " NFS_ASM_CODE(5395152) "\n\t"
        "movl " NFS_ASM_AT(bss_0091CA80, +0x0, 0x0091ca80) ",%%edx\n\tmovl 60(%%edx),%%eax\n\t"
        "movl %[self],%%ecx\n\tmovl 16(%%ecx),%%ecx\n\tpushl %%eax\n\t"
        "pushl $" NFS_ASM_AT(rdata_0089D748, +0x0, 0x0089d748) "+28\n\tpushl $0x03b32a3e\n\tpushl %%ecx\n\t"
        "call " NFS_ASM_CODE(5395152) "\n\t"
        "movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ",%%edx\n\tmovb 351(%%edx),%%al\n\taddl $68,%%esp"
        : "=a"(flags) : [self] "m"(screen)
        : "ebx", "esi", "edi", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(flags);
}

void* FindWidget(const char* package, unsigned hash) {
    if (!package) {
        return nullptr;
    }
    void* const owner = ScreenPackageStack::FindCurrentPackage(package);
    return owner ? static_cast<FEPackage*>(owner)->FindObjectByHash(hash) : nullptr;
}
void SelectAndClear(const char* package, unsigned hash, unsigned key) {
    auto* const widget = static_cast<FEObject*>(FindWidget(package, hash));
    if (!widget) {
        return;
    }
    void* const script = widget->FindScript(reinterpret_cast<const void*>(key));
    if (script) {
        widget->MakeScriptCurrent(script, 0);
        Field<unsigned>(script, 0x10) = 0;
    }
}
struct RowName {
    const char* package;
    unsigned hash;
};
RowName __attribute__((noipa, optimize("no-omit-frame-pointer")))
FormatRowName(RoomHostScreen* screen, char* name, unsigned index) {
    RowName result;
    asm volatile("pushl %[index]\n\tpushl $" NFS_ASM_AT(rdata_0089DFA4, +0x0, 0x0089dfa4) "\n\t"
        "pushl $36\n\tpushl %[name]\n\tcall %P[format]\n\t"
        "movl %[self],%%esi\n\tmovl 16(%%esi),%%esi\n\t"
        "pushl %[name]\n\tcall %P[hash]\n\taddl $20,%%esp"
        : "=a"(result.hash), "=S"(result.package)
        : [self] "m"(screen), [name] "m"(name), [index] "m"(index),
          [format] "i"(&nfs::str::FormatIgnoringSize), [hash] "i"(&nfs::str::HashUpperUnsigned)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
void* __attribute__((noipa, optimize("no-omit-frame-pointer")))
LookupNamedChannel(const char* package) {
    void* owner;
    asm volatile("pushl %[package]\n\tcall %P[current]\n\t"
        "movl %%eax,%%ecx\n\tcall " NFS_ASM_CODE(5840272)
        : "=a"(owner) : [package] "m"(package), [current] "i"(&FEPackageManager::Current)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return owner;
}
void* LookupRowWidget(const RowName& name) {
    if (!name.package) {
        return nullptr;
    }
    void* registry = Global<void*>(NFS_AT(publishedFrontendController));
    asm volatile("" : "+r"(registry) :: "memory");
    unsigned length = 0;
    const volatile char* const bytes = name.package;
    while (bytes[length] != '\0') {
        ++length;
    }
    if (!length) {
        return nullptr;
    }
    void* owner;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        owner = LookupNamedChannel(name.package);
    } else {
        owner = FindByName_5b5b70(static_cast<unsigned char*>(Field<void*>(registry, 0)) + 0xd8,
                                 name.package);
        if (!owner) {
            owner = FindByName_5b7580(Field<void*>(registry, 0), name.package);
        }
    }
    if (!owner) {
        return nullptr;
    }
    void* const widget = static_cast<FEPackage*>(owner)->FindObjectByHash(name.hash);
    return widget && Field<unsigned>(widget, 0x18) == 2 ? widget : nullptr;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
SpliceAndAppend(RoomHostMenu* menu, RoomHostRow* row, RoomHostLink* link) {
    asm volatile("movl %[row],%%esi\n\tmovl %[menu],%%edi\n\tmovl %[link],%%eax\n\t"
        "movl 16(%%esi),%%edx\n\tleal 12(%%esi),%%ecx\n\t"
        "movl %%eax,(%%edx)\n\tmovl %%eax,4(%%ecx)\n\tmovl %%ecx,(%%eax)\n\t"
        "pushl %%esi\n\tmovl %%edi,%%ecx\n\tmovl %%edx,4(%%eax)\n\t"
        "call " NFS_ASM_CODE(5841584)
        : : [menu] "m"(menu), [row] "m"(row), [link] "m"(link)
        : "esi", "edi", ROOM_CLOBBERS);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
AppendCaption(RoomHostMenu* menu, CaptionRow* row) {
    asm volatile("movl %[row],%%esi\n\tmovl %[menu],%%edi\n\t"
        "pushl $0\n\tpushl $0x69b36b15\n\tcall " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        "addl $4,%%esp\n\tpushl %%eax\n\tmovl %%esi,%%ecx\n\t"
        "call " NFS_ASM_CODE(5364976) "\n\t"
        "pushl %%esi\n\tmovl %%edi,%%ecx\n\tmovl $0xc3dad747,24(%%esi)\n\t"
        "call " NFS_ASM_CODE(5794016) "\n\t"
        "pushl %%esi\n\tmovl %%edi,%%ecx\n\tcall " NFS_ASM_CODE(5842704)
        : : [menu] "m"(menu), [row] "m"(row) : "esi", "edi", ROOM_CLOBBERS);
}
void* __attribute__((noipa, optimize("no-omit-frame-pointer")))
MarkAndNext(void* child) {
    void* next;
    asm volatile("movl %[child],%%esi\n\tpushl %%esi\n\tcall %P[mark]\n\t"
        "movl 4(%%esi),%%eax\n\taddl $4,%%esp"
        : "=a"(next) : [child] "m"(child), [mark] "i"(&MarkSubtree)
        : "esi", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return next;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
BlankCaption(RoomHostScreen* screen, char* name, unsigned index) {
    asm volatile("pushl %[index]\n\tpushl $" NFS_ASM_AT(rdata_0089DFA4, +0x0, 0x0089dfa4) "\n\t"
        "pushl $36\n\tpushl %[name]\n\tcall %P[format]\n\t"
        "movl %[self],%%esi\n\tmovl 16(%%esi),%%esi\n\taddl $16,%%esp\n\t"
        "pushl $" NFS_ASM_AT(rdata_0089DFA0, +0x0, 0x0089dfa0) "\n\t"
        "pushl $" NFS_ASM_AT(singleStringFormat, +0x0, 0x008941f8) "\n\tpushl %[name]\n\t"
        "call %P[hash]\n\taddl $4,%%esp\n\tpushl %%eax\n\tpushl %%esi\n\t"
        "call " NFS_ASM_CODE(5395152) "\n\taddl $16,%%esp"
        : : [self] "m"(screen), [name] "m"(name), [index] "m"(index),
          [format] "i"(&nfs::str::FormatIgnoringSize), [hash] "i"(&nfs::str::HashUpperUnsigned)
        : "esi", ROOM_CLOBBERS);
}
}  // namespace

void NFS_THISCALL RoomHostScreen::BuildRows(RoomHostScreen* screen) {
    const unsigned char sessionFlag = PublishPanels(screen);
    SelectAndClear(Package(screen), 0x3755e286, sessionFlag ? 0x1ca7c0 : 0x16a259);
    auto* const menu = &screen->menu;
    char name[36];
    for (unsigned index = 0; index != 3; ++index) {
        auto* const row = Opaque(static_cast<RoomHostRow*>(::nfs::memory::runtime::Allocate(0x2c)));
        if (row) {
            row->table = NFS_AT(rdata_0089D344, 4);
            row->links.next = &row->links;
            row->links.previous = &row->links;
            row->unk_14 = 0;
            row->unk_24 = 0;
            row->unk_20 = 0;
            row->unk_1c = 0;
            row->message = 0;
            row->enabled = 1;
        }
        const RowName label = FormatRowName(screen, name, index + 1);
        void* const widget = LookupRowWidget(label);
        auto* const cell = static_cast<RowCell*>(::nfs::memory::runtime::Allocate(0x10));
        RoomHostLink* link = nullptr;
        if (cell) {
            cell->table = NFS_AT(rdata_0089C2BC);
            cell->widget = widget;
            link = &cell->link;
        }
        // Native deliberately dereferences failed row/cell allocations here.
        SpliceAndAppend(menu, row, link);
        if (!index) {
            Select_5929d0(menu, row);
        }
    }
    unsigned blankFrom = 1;
    if (SlotAt8_78bbe0(::nfs::net::RosterOwnerPrefix::Instance())) {
        auto* const row = Opaque(static_cast<CaptionRow*>(::nfs::memory::runtime::Allocate(0x1c)));
        if (row) {
            row->links.next = &row->links;
            row->links.previous = &row->links;
            row->enabled = 1;
            row->table = NFS_AT(rdata_0089DF90);
            row->message = 0;
        }
        AppendCaption(menu, row);
        blankFrom = 2;
    } else {
        void* const node = FindWidget(Package(screen), 0x06745352);
        if (node) {
            const unsigned flags = Field<unsigned>(node, 0x1c);
            const unsigned kind = Field<unsigned>(node, 0x18);
            Field<unsigned>(node, 0x1c) = flags | 0x02400001;
            if (kind == 5) {
                void* child = Field<void*>(node, 0x64);
                int left = Field<int>(node, 0x60);
                while (left > 0) {
                    child = MarkAndNext(child);
                    --left;
                }
            }
        }
    }
    for (unsigned index = blankFrom; index <= 3; ++index) {
        BlankCaption(screen, name, index);
    }
    RoomHostRow* const current = menu->currentRow;
    if (current) {
        CodeAt<void NFS_THISCALL(void*, unsigned)>(0x586760)(current, 0x249db7b7);
    }
    CodeAt<void NFS_THISCALL(void*, int)>(0x5926b0)(menu, 1);
}

NFS_BIND_CODE(0x0053ab30, RoomHostScreen::BuildRows);
NFS_DIAGNOSTIC_CODE(0x0053ab30, RoomHostScreen::BuildRows);

}  // namespace nfs::frontend
