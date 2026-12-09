#include "core/original_data/shared/online_mixed_operands.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashFormatted(const char*, ...);
}
namespace nfs::sweep22 {
void NFS_THISCALL DropRing_586d40(void*);
void NFS_THISCALL Relayout_5926b0(void*, unsigned char);
}
namespace nfs::frontend {
unsigned FindOrFallback(unsigned);
int Printf_5252d0(void*, unsigned, const char*, ...);
bool NFS_THISCALL PickStatusText_53fcd0(void*, char*);
void NFS_THISCALL SelectInEveryChild_586760(void*, const void*);
void* NFS_THISCALL AddText_51dcf0(void*, const char*, unsigned);
void* NFS_THISCALL PushEntry_5868e0(void*, void*);
void NFS_THISCALL MarkPeer_592710(void*, void*);
bool NFS_THISCALL ResetToFirst_59b710(void*, unsigned char);
unsigned NFS_THISCALL IndexOf_586ca0(void*, const void*);
void NFS_THISCALL StepForward_5a8d10(void*, unsigned);

namespace {
template <class T>
volatile T& Field(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(storage) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
void* OptionList(OnlinePlayerOptionsScreen* self) {
    return reinterpret_cast<unsigned char*>(self) + 0x34;
}
void* NodeFromLink(void* link) {
    unsigned address = reinterpret_cast<unsigned>(link);
    if (address != 0u) {
        address -= 4u;
    }
    return reinterpret_cast<void*>(address);
}

// The native caption calls retain their actual argument homes on the stack.
// Lookup's key becomes Printf's fourth word; the complete Printf packet and
// second lookup key then become Format's tail. These narrow boundaries keep
// those same physical homes, including callback writes, without new varargs.
#define ROW_PACKET_BEGIN \
    "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -8\n\t" \
    "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t" \
    "pushl %%ebx\n\t.cfi_offset 3, -12\n\t" \
    "pushl %%esi\n\t.cfi_offset 6, -16\n\t" \
    "pushl %%edi\n\t.cfi_offset 7, -20\n\t"
#define ROW_PACKET_END \
    "popl %%edi\n\t.cfi_restore 7\n\t" \
    "popl %%esi\n\t.cfi_restore 6\n\t" \
    "popl %%ebx\n\t.cfi_restore 3\n\t" \
    "popl %%ebp\n\t.cfi_def_cfa 4, 4\n\t.cfi_restore 5\n\tret"

void __attribute__((naked, noipa)) PublishLocalizedCaption(
    void*, unsigned, unsigned, char*) {
    asm volatile(
        ROW_PACKET_BEGIN
        "movl 8(%%ebp), %%ebx\n\t"
        "movl 12(%%ebp), %%esi\n\t"
        "movl 16(%%ebp), %%edi\n\t"
        "pushl %%edi\n\tcall %P0\n\t"
        "pushl %%eax\n\tpushl %%esi\n\tpushl %%ebx\n\tcall %P1\n\t"
        "pushl %%edi\n\tcall %P0\n\t"
        "pushl %%eax\n\tpushl $64\n\tpushl 20(%%ebp)\n\tcall %P2\n\t"
        "addl $32, %%esp\n\t"
        ROW_PACKET_END
        : : "i"(&FindOrFallback), "i"(&Printf_5252d0),
            "i"(&::nfs::str::FormatIgnoringSize));
}

void __attribute__((naked, noipa)) PublishLiteralCaption(
    void*, unsigned, const char*, unsigned, char*) {
    asm volatile(
        ROW_PACKET_BEGIN
        "movl 8(%%ebp), %%ebx\n\t"
        "movl 12(%%ebp), %%esi\n\t"
        "movl 20(%%ebp), %%edi\n\t"
        "pushl 16(%%ebp)\n\tpushl %%esi\n\tpushl %%ebx\n\tcall %P0\n\t"
        "pushl %%edi\n\tcall %P1\n\t"
        "pushl %%eax\n\tpushl $64\n\tpushl 24(%%ebp)\n\tcall %P2\n\t"
        "addl $28, %%esp\n\t"
        ROW_PACKET_END
        : : "i"(&Printf_5252d0), "i"(&FindOrFallback),
            "i"(&::nfs::str::FormatIgnoringSize));
}

void __attribute__((naked, noipa)) FormatOnlyCaption(unsigned, char*) {
    asm volatile(
        ROW_PACKET_BEGIN
        "pushl 8(%%ebp)\n\tcall %P0\n\t"
        "pushl %%eax\n\tpushl $64\n\tpushl 12(%%ebp)\n\tcall %P1\n\t"
        "addl $16, %%esp\n\t"
        ROW_PACKET_END
        : : "i"(&FindOrFallback), "i"(&::nfs::str::FormatIgnoringSize));
}

void __attribute__((naked, noipa)) ClearOptionWidget(
    OnlinePlayerOptionsScreen*, unsigned) {
    asm volatile(
        ROW_PACKET_BEGIN
        "movl 8(%%ebp), %%ebx\n\t"
        "pushl 12(%%ebp)\n\tpushl $%c0\n\tcall %P1\n\t"
        // Package is read after the hash callback. Its two actual words stay
        // behind Printf's three named words until the common cleanup.
        "movl 16(%%ebx), %%ecx\n\t"
        "pushl $%c2\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P3\n\t"
        "addl $20, %%esp\n\t"
        ROW_PACKET_END
        : : "i"(NFS_AT(rdata_0089E2AC)), "i"(&::nfs::str::HashFormatted),
            "i"(NFS_AT(rdata_0089DFA0)), "i"(&Printf_5252d0));
}
#undef ROW_PACKET_BEGIN
#undef ROW_PACKET_END
}  // namespace

bool OnlinePlayerOptionsScreen::BuildOptionCaption(
    unsigned slot, unsigned key, char* text) {
    switch (slot) {
        case 0: {
            if (Global<unsigned>(NFS_AT(bss_0091C388)) != 0u) {
                void* const screen = Field<void*>(this, 0x10);
                PublishLocalizedCaption(screen, key, 0x748bc8b9u, text);
                return true;
            }
            if (Global<unsigned>(NFS_AT(bss_0091C370)) == 0u &&
                Global<unsigned>(NFS_AT(bss_0091C358)) != 0u) {
                if (Global<unsigned>(NFS_AT(bss_0091C368)) != 0u) {
                    void* const screen = Field<void*>(this, 0x10);
                    PublishLiteralCaption(screen, key,
                        Text(NFS_AT(rdata_0089E940)), 0xb8ed90f3u, text);
                } else {
                    void* const screen = Field<void*>(this, 0x10);
                    PublishLiteralCaption(screen, key,
                        Text(NFS_AT(rdata_0089E930)), 0x12107ffeu, text);
                }
                return true;
            }
            void* const screen = Field<void*>(this, 0x10);
            PublishLiteralCaption(screen, key,
                Text(NFS_AT(rdata_0089E954)), 0x7087ce45u, text);
            return false;
        }
        case 1:
            return PickStatusText_53fcd0(this, text);
        case 2:
            return false;
        case 3: {
            if (Global<unsigned>(NFS_AT(bss_0091C370)) != 0u) {
                return false;
            }
            const unsigned hasMessage = Global<unsigned>(NFS_AT(bss_0091C358));
            void* const screen = Field<void*>(this, 0x10);
            unsigned textKey;
            if (hasMessage != 0u) {
                textKey = 0xab6c5a1eu;
            } else if (Global<unsigned>(NFS_AT(bss_0091C360)) != 0u) {
                textKey = 0xe59bfb1eu;
            } else if (Global<unsigned>(NFS_AT(bss_0091C35C)) != 0u) {
                textKey = 0xf8bcee28u;
            } else {
                textKey = 0x333f7902u;
            }
            PublishLocalizedCaption(screen, key, textKey, text);
            return true;
        }
        case 4:
            FormatOnlyCaption(0x9633e6c2u, text);
            return true;
        case 5: {
            const unsigned blocked = Global<unsigned>(NFS_AT(bss_0091C370));
            void* const screen = Field<void*>(this, 0x10);
            PublishLocalizedCaption(screen, key,
                blocked != 0u ? 0x452383e7u : 0x308db484u, text);
            return true;
        }
        default: {
            void* const screen = Field<void*>(this, 0x10);
            PublishLocalizedCaption(screen, key, 0x6353f07eu, text);
            return true;
        }
    }
}

void OnlinePlayerOptionsScreen::AttachOptionRow(
    void* list, unsigned slot, char* text) {
    void* node = ::nfs::memory::runtime::Allocate(0x1c);
    if (node != nullptr) {
        void* const empty = static_cast<unsigned char*>(node) + 0x0c;
        Field<void*>(empty, 0x00) = empty;
        Field<void*>(empty, 0x04) = empty;
        Field<unsigned char>(node, 0x14) = 1u;
        Field<unsigned>(node, 0x00) = NFS_AT(onlinePlayerOptionsRingDispatch);
        Field<int>(node, 0x18) = -1;
    }
    // Native deliberately calls and writes through a failed allocation.
    node = ::nfs::Opaque(node);
    AddText_51dcf0(node, text, 0u);
    Field<unsigned>(node, 0x18) = slot;
    PushEntry_5868e0(list, node);
    MarkPeer_592710(list, node);
}

void OnlinePlayerOptionsScreen::ClearUnusedOptionWidgets(unsigned built) {
    for (unsigned row = built + 1; row <= 7; ++row) {
        ClearOptionWidget(this, row);
    }
}

void OnlinePlayerOptionsScreen::RestoreOptionSelection(void* list, int wanted) {
    if (wanted == -1) {
        return;
    }
    void* node = NodeFromLink(Field<void*>(this, 0x44));
    const unsigned count = Field<unsigned>(this, 0x50);
    for (unsigned seen = 0; seen < count; ++seen) {
        if (Field<int>(node, 0x18) == wanted) {
            StepForward_5a8d10(list, IndexOf_586ca0(list, node) - 1u);
            break;
        }
        node = NodeFromLink(Field<void*>(node, 0x04));
    }
}

void OnlinePlayerOptionsScreen::FinishOptionRows(void* list) {
    void* const tail = Field<void*>(list, 0x2c);
    if (tail != nullptr) {
        SelectInEveryChild_586760(tail, reinterpret_cast<void*>(0x249db7b7u));
    }
    ::nfs::sweep22::Relayout_5926b0(list, 1u);
}

// 0x0054C0F0..0x0054C54C, ECX receiver, no incoming stack words, RET0.
// No local EH handler or new cleanup policy; row storage is transferred to
// the accepted list only after its caption constructor and slot publication.
void NFS_THISCALL OnlinePlayerOptionsScreen::RebuildOptionRows(
    OnlinePlayerOptionsScreen* self) {
    int wanted = -1;
    void* const previous = Field<void*>(self, 0x58);
    if (previous != nullptr) {
        wanted = Field<int>(previous, 0x18);
    }
    char text[0x40];
    text[0] = '\0';
    ::nfs::FillBlock(text + 1, 0u, 0x3f);
    ::nfs::str::FormatIgnoringSize(text, 0x40, Text(NFS_AT(rdata_0089DFA0)));

    void* const list = OptionList(self);
    void* const sink = Field<void*>(self, 0x60);
    if (sink != nullptr) {
        SelectInEveryChild_586760(sink, reinterpret_cast<void*>(0x7ab5521au));
    }
    ::nfs::sweep22::DropRing_586d40(list);

    unsigned built = 0;
    for (unsigned slot = 0; slot < 7; ++slot) {
        const unsigned key = ::nfs::str::HashFormatted(
            Text(NFS_AT(rdata_0089E2AC)), slot + 1);
        if (self->BuildOptionCaption(slot, key, text)) {
            AttachOptionRow(list, slot, text);
            ++built;
        }
    }
    self->ClearUnusedOptionWidgets(built);
    ResetToFirst_59b710(list, 1u);
    self->RestoreOptionSelection(list, wanted);
    FinishOptionRows(list);
}
}  // namespace nfs::frontend
