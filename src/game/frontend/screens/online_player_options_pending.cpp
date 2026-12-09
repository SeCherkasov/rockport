#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "core/fill.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::str {
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
}
namespace nfs::frontend {
void* NFS_THISCALL LookupName(void* self, const char* name);
void* SingletonAt9b4c08();
unsigned FindOrFallback(unsigned key);
void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned, unsigned,
                          unsigned, unsigned, ...);
void* PostWithFlag_598bb0(void*, void*, void*, void*, void*, void*, void*,
                        void*, void*, void*, ...);
void* ShowThreeButtons_598fa0(unsigned, unsigned, unsigned, unsigned, unsigned,
                            unsigned, unsigned, unsigned, unsigned, unsigned,
                            unsigned, unsigned, ...);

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
void* Address(unsigned word) { return reinterpret_cast<void*>(word); }
unsigned WordOf(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }

// The original call sites prove these exact ECX/stack packets. Return types
// expose only physical EAX from accepted void callees, without status policy.
unsigned NFS_THISCALL __attribute__((naked, noipa)) PushReply(
    void*, unsigned char*, void*, void*, char) {
    asm volatile("jmp %P0" : : "i"(&::nfs::frontend::screen_stack_entries::Push));
}

// These two scratch packets remain on the native stack after their calls and
// become the next dialog's variadic tail. Copy back the actual argument words
// so a callback's permitted incoming-cell changes remain visible there.
unsigned __attribute__((naked, noipa)) LookupTextPacket(unsigned*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3, -8\n\t"
        "movl 8(%%esp), %%ebx\n\t"
        "pushl (%%ebx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "movl (%%esp), %%edx\n\tmovl %%edx, (%%ebx)\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "ret" : : "i"(&FindOrFallback));
}
unsigned __attribute__((naked, noipa)) FormatRankingPacket(unsigned*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "movl 8(%%esp), %%ebx\n\t"
        "pushl 12(%%ebx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%ebx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%ebx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl (%%ebx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "movl (%%esp), %%edx\n\tmovl %%edx, (%%ebx)\n\t"
        "movl 4(%%esp), %%edx\n\tmovl %%edx, 4(%%ebx)\n\t"
        "movl 8(%%esp), %%edx\n\tmovl %%edx, 8(%%ebx)\n\t"
        "movl 12(%%esp), %%edx\n\tmovl %%edx, 12(%%ebx)\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "ret" : : "i"(&::nfs::str::FormatIgnoringSize));
}

unsigned PushScreen(unsigned name) {
    return PushReply(Global<void*>(NFS_AT(publishedFrontendController)),
                     reinterpret_cast<unsigned char*>(name), nullptr, nullptr, 0);
}
}  // namespace

unsigned OnlinePlayerOptionsScreen::WaitForDeadline() {
    const unsigned started = Global<Word>(NFS_AT(bss_0091D4A8));
    const unsigned now = Global<Word>(NFS_AT(publishedWallClockTicks));
    const int delta = std::bit_cast<int>(now - started);
    unsigned reply = started;
    // Native FCOMP, current precision/rounding and FNSTSW AX are retained:
    // an unordered comparison falls through; upper EAX still holds the stamp.
    asm volatile("fildl %1\n\tfmuls %2\n\tfcomps %3\n\tfnstsw %%ax"
        : "+a"(reply)
        : "m"(delta), "m"(Global<const float>(NFS_AT(sharedQuarterMillisecond))),
          "m"(Global<const float>(NFS_AT(data_008F42C0)))
        : "memory", "st");
    const unsigned comparison = (reply >> 8) & 5u;
    if (comparison == 1u || comparison == 4u) {
        return reply;
    }
    return PushScreen(NFS_AT(rdata_0089E234));
}

unsigned OnlinePlayerOptionsScreen::CompletePendingAction() {
    if ((Global<Word>(NFS_AT(bss_0091C390)) & 0x400000u) == 0 &&
        Global<Word>(NFS_AT(bss_0091C344)) == 0) {
        return ActOnSelectedEntry(this);
    }
    const unsigned pending = Global<Word>(NFS_AT(bss_0091C358));
    if (pending != 0) {
        return RefreshSavedProfile();
    }
    static_cast<volatile unsigned&>(::nfs::frontend::OnlineContactUiState::RefreshPending()) = 1;
    return pending;
}

unsigned OnlinePlayerOptionsScreen::ResolveReply() {
    if (Global<Word>(NFS_AT(bss_0091C358)) != 0) {
        void* const session = SingletonAt9b4c08();
        if (Field<unsigned char>(session, 0x968) != 0) {
            const char* const name = Global<const char*>(NFS_AT(data_008F32B0));
            void* const registry = Global<void*>(NFS_AT(publishedFrontendController));
            if (LookupName(registry, name) == nullptr) {
                const unsigned screen = Field<Word>(this, 0x10);
                unsigned tail = 0x713b9c46u;
                const unsigned text = LookupTextPacket(&tail);
                return WordOf(ShowOneButton_598970(
                    screen, NFS_AT(sharedZeroSentinel), 1, 0x417b2601u,
                    0xffffffffu, 0xffffffffu, text, tail));
            }
        }
        const unsigned screen = Field<Word>(this, 0x10);
        unsigned tail = 0xcd787311u;
        const unsigned text = LookupTextPacket(&tail);
        return WordOf(PostWithFlag_598bb0(
            Address(screen), Address(NFS_AT(sharedZeroSentinel)), Address(1),
            Address(0x70e01038u), Address(0x417b25e4u), Address(5),
            Address(0xffffffffu), Address(0xffffffffu), Address(1),
            Address(text), tail));
    }
    if (Global<Word>(NFS_AT(bss_0091C360)) != 0) {
        return SendPrivateMessage(this);
    }
    if (Global<Word>(NFS_AT(bss_0091C35C)) != 0) {
        return ShowMessageAction(this);
    }
    const unsigned blocked = Global<Word>(NFS_AT(bss_0091C370));
    if (blocked != 0) {
        return blocked;
    }
    return SendInvitation(this, Address(NFS_AT(bss_0091C39C)));
}

unsigned OnlinePlayerOptionsScreen::OpenOtherPlayer() {
    // Reuse the predecessor's bounded subject-prefix publication policy.
    constexpr unsigned capacity = sizeof(::nfs::copy::Bss_0091C39C::name_prefix);
    char* const destination = &reinterpret_cast<::nfs::copy::Bss_0091C39C*>(
        NFS_AT(bss_0091C39C))->name_prefix[0];
    const char* const source = &reinterpret_cast<::nfs::copy::Data_008F3300*>(
        NFS_AT(data_008F3300))->text_prefix[0];
    unsigned index = 0;
    for (; index + 1u < capacity; ++index) {
        const char value = source[index];
        destination[index] = value;
        if (value == '\0') {
            break;
        }
    }
    if (index + 1u >= capacity) {
        destination[capacity - 1u] = '\0';
    }
    void* const registry = Global<void*>(NFS_AT(publishedFrontendController));
    Global<unsigned char>(NFS_AT(bss_0091CA88)) = 1;
    return PushReply(registry, reinterpret_cast<unsigned char*>(
        NFS_AT(rdata_0089E8E4)), nullptr, nullptr, 0);
}

unsigned OnlinePlayerOptionsScreen::RaiseRankingOverlay(unsigned key, unsigned slot) {
    char text[0x200];
    text[0] = '\0';
    ::nfs::FillBlock(text + 1, 0, 0x1ff);
    const unsigned format = FindOrFallback(key);
    unsigned scratch[4] = {WordOf(text), 0x200, format, NFS_AT(bss_0091C39C)};
    FormatRankingPacket(scratch);
    const unsigned screen = Field<Word>(this, 0x10);
    return WordOf(PostWithFlag_598bb0(
        Address(screen), Address(NFS_AT(sharedZeroSentinel)), Address(1),
        Address(0x70e01038u), Address(0x417b25e4u), Address(slot),
        Address(0xffffffffu), Address(0xffffffffu), Address(1), text,
        scratch[0], scratch[1], scratch[2], scratch[3]));
}

unsigned OnlinePlayerOptionsScreen::ResolveRanking() {
    if (Global<Word>(NFS_AT(bss_0091C370)) != 0) {
        return RaiseRankingOverlay(0x121f05d4u, 9);
    }
    if (Global<Word>(NFS_AT(bss_0091C35C)) != 0) {
        const char* const screen = Field<const char*>(this, 0x10);
        auto* const registry = ScreenPackageStack::Current();
        auto* const node = ScreenPackageStack::FindPackage(registry, screen);
        return ScreenEventQueue::QueueForPackage(registry, Address(0xa), node, -1, 0);
    }
    return RaiseRankingOverlay(0x8d0a8371u, 8);
}

unsigned OnlinePlayerOptionsScreen::OpenFeedback() {
    const unsigned reply = PushScreen(NFS_AT(rdata_0089ECE8));
    static_cast<volatile OnlinePlayerOptionsScreen*>(this)->field_f5 = 1;
    return reply;
}

unsigned OnlinePlayerOptionsScreen::AdvancePendingBody(OnlinePlayerOptionsScreen* self) {
    void* const selected = static_cast<volatile OnlinePlayerOptionsScreen*>(self)->field_58;
    const unsigned state = Field<Word>(selected, 0x18);
    switch (state) {
        case 0: return self->WaitForDeadline();
        case 1: return self->CompletePendingAction();
        case 3: return self->ResolveReply();
        case 4: return self->OpenOtherPlayer();
        case 5: return self->ResolveRanking();
        case 6: return self->OpenFeedback();
        default: return state;
    }
}

unsigned NFS_THISCALL OnlinePlayerOptionsScreen::ShowMessageAction(
    OnlinePlayerOptionsScreen* self) {
    const unsigned screen = Field<Word>(self, 0x10);
    return WordOf(ShowThreeButtons_598fa0(
        screen, NFS_AT(rdata_0089B32C), 0, 0x308db484u, 0x2c119933u,
        0x4f876b6fu, 0xa, 3, 2, 0xffffffffu, 2, 0xf8bcee28u));
}
}  // namespace nfs::frontend
