#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/language/text_encoding.h"
#include "game/text/game_language.h"
#include "game/frontend/screens/scroll_text_screen2.h"

#include <bit>
#include "core/hook.h"
#include "game/frontend/text/fewidestring.h"
#include "game/frontend/widgets/festring.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);
void NFS_THISCALL SetUpDialogButtons_78d6d0(void*, unsigned, const void* const*, int);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void* SelectNodeOfKind2_5251e0(const char*, const void*);
void* FindKeyed_585b50(unsigned);
}
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Interior(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
using ListenerFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);
ListenerFn* ListenerTarget(void* table) { return At<ListenerFn*>(table, 4); }
void BindScript(const char* package, unsigned key) {
    SelectChildByKey_524920(package, reinterpret_cast<const void*>(key),
                          reinterpret_cast<const void*>(0x16a259u), 1);
}
void* FindString(const char* package, unsigned name) {
    const unsigned key = str::HashUpperUnsigned(Text(name));
    return SelectNodeOfKind2_5251e0(package, reinterpret_cast<const void*>(key));
}
// Native publishes the cleanup credit and table with all five words pending.
void __attribute__((naked, noipa)) InitializeBarAfterPendingPacket(
    ScrollTextScreen2*, const char*, volatile int*) {
    asm volatile("mov 4(%%esp),%%ecx\n\tmov 8(%%esp),%%eax\n\tmov 12(%%esp),%%edx\n\t"
                 "push $0\n\tpush $0\n\tpush $1\n\tpush $" NFS_ASM_AT(rdata_0089E490, +0x0, 0x0089e490) "\n\tpush %%eax\n\t"
                 "movl $0,(%%edx)\n\tmovl $" NFS_ASM_AT(rdata_008B69A4, +0x14, 0x008b69b8) ", (%%ecx)\n\t"
                 "lea 0x4c(%%ecx),%%ecx\n\tcall %P0\n\tret"
                 :: "i"(&::nfs::frontend::FEScrollBar::InitializeStorage));
}
// Publish the listener only after its last three callback words are pending.
void __attribute__((naked, noipa)) PublishListenerAfterPendingPacket(
    ScrollTextScreen2*, void*) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 8(%%esp),%%ecx\n\t"
                 "push $0\n\tpush %%eax\n\tpush $0\n\tmov %%ecx,0x48(%%eax)\n\t"
                 "mov (%%ecx),%%eax\n\tpush $0xb19b00b5\n\tcall *4(%%eax)\n\tret"
                 ::: "memory");
}
}

struct ScrollTextScreen2::Lifetime {
    ScrollTextScreen2* owner;
    void* setup;
    volatile int stage = -1;
};
struct ScrollTextScreen2::Creation {
    volatile unsigned* setup;
    ScrollTextScreen2* result;
    void* allocation;
    volatile int stage = -1;
};
struct ScrollTextScreen2::NotificationTail {
    void* listener;
    void* table;
    unsigned third;
};

ScrollTextScreen2* NFS_THISCALL ScrollTextScreen2::Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&ScrollTextScreen2::InitializeArguments));
}
ScrollTextScreen2* ScrollTextScreen2::InitializeArguments(ScrollTextScreen2* self,
                                                        volatile unsigned* setup) {
    // The constructor holds this pointer before calling its base.
    Lifetime state{self, reinterpret_cast<void*>(*setup)};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return self;
}
void ScrollTextScreen2::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    ScrollTextScreen2* const self = state.owner;
    auto* const fields = static_cast<volatile ScrollTextScreen2*>(self);
    ConstructBaseScreen_586290(self, state.setup);
    fields->buttonCount = 0;
    const char* package = fields->base.packageName;
    InitializeBarAfterPendingPacket(self, package, &state.stage);
    self->text.Initialize();
    void* const record = At<void*>(state.setup, 8);
    state.stage = 1;
    const int language = __builtin_bit_cast(int, ::nfs::text::GameLanguage::Current());
    if (language != 2 && language != 13) {
        auto* title = static_cast<volatile signed char*>(Interior(record, 8));
        if (*title != 0) {
            do {
                signed char c = *title;
                if (c >= 0x41 && c <= 0x5a) c = static_cast<signed char>(c | 0x20);
                *title++ = c;
            } while (*title != 0);
        }
    }
    void* const listener = At<void*>(record, 0);
    PublishListenerAfterPendingPacket(self, listener);
    const void* captions[2];
    unsigned count = 0;
    if (At<unsigned char>(record, 0x69) != 0) captions[count++] = Interior(record, 0x69);
    if (At<unsigned char>(record, 0x96) != 0) captions[count++] = Interior(record, 0x96);
    SetUpDialogButtons_78d6d0(self, count, captions, 0);

    package = fields->base.packageName;
    void* widget = FindString(package, NFS_AT(rdata_008B69A4));
    const char* const title = static_cast<const char*>(Interior(record, 8));
    static_cast<FEString*>(widget)->SetConvertedText(title);
    package = fields->base.packageName;
    widget = FindString(package, NFS_AT(rdata_008B6990));
    static_cast<FEString*>(widget)->SetConvertedText(title);
    package = fields->base.packageName;
    const unsigned key = str::HashUpperUnsigned(Text(NFS_AT(rdata_008B6988)));
    BindScript(package, key);
    BindScript(fields->base.packageName, 0x3df39a82u);
    BindScript(fields->base.packageName, 0xfcd5b255u);
    package = fields->base.packageName;
    widget = FindString(package, NFS_AT(rdata_008B6978));
    static_cast<FEWideString*>(Interior(widget, 0x64))->AssignNarrow(Text(NFS_AT(sharedZeroSentinel)));
    At<unsigned>(widget, 0x1c) = At<unsigned>(widget, 0x1c) | 0x400000u;
    package = fields->base.packageName;
    widget = FindString(package, NFS_AT(rdata_008B6968));
    void* const font = FindKeyed_585b50(At<unsigned>(widget, 0x24));
    const unsigned width = At<unsigned>(widget, 0x74);
    self->text.Configure(self, std::bit_cast<int>(width), 11, Text(NFS_AT(rdata_008B6958)), font);
    fields->text.scrollBar = &self->scrollBar;

    const char* const body = At<const char*>(record, 4);
    if (body != nullptr) {
        unsigned length = 0;
        while (*reinterpret_cast<volatile const char*>(reinterpret_cast<unsigned>(body) + length) != 0) ++length;
        const unsigned countWithTerminator = length + 1u;
        if (std::bit_cast<int>(countWithTerminator) > 0) {
            void* const buffer = ::nfs::memory::runtime::Allocate(countWithTerminator + countWithTerminator);
            const char* const freshBody = At<const char*>(record, 4);
            language::TextEncoding::DecodeUtf8Units(static_cast<unsigned short*>(buffer),
                std::bit_cast<int>(countWithTerminator), freshBody);
            self->text.Publish(static_cast<const unsigned short*>(buffer));
            memory::runtime::Release(buffer);
            state.stage = -1;
            return;
        }
    }
    self->text.Publish(nullptr);
    state.stage = -1;
}
void ScrollTextScreen2::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage == 1) {
        state.stage = 0;
        platform::RunWithRuntimeCleanup(DestroyTextForUnwind, ReleaseExceptionalBase, &state);
    } else {
        ReleaseExceptionalBase(&state);
    }
}
void ScrollTextScreen2::DestroyTextForUnwind(void* payload) {
    static_cast<Lifetime*>(payload)->owner->text.Destroy();
}
void ScrollTextScreen2::ReleaseExceptionalBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) state.owner->base.Destroy();
}

int NFS_THISCALL ScrollTextScreen2::LookupButton(ScrollTextScreen2* self, unsigned question,
                                               void* query) {
    int answer = 10;
    if (question != 0x0c407210u) return answer;
    const unsigned count = At<unsigned char>(self, 0x44);
    for (unsigned index = 0, offset = 0x34; index < count && answer == 10; ++index, offset += 0xc) {
        const unsigned key = At<unsigned>(query, 0x10);
        if (key == At<unsigned>(self, offset - 8)) answer = At<int>(self, offset);
    }
    return answer;
}
int NFS_THISCALL ScrollTextScreen2::QueryScroll(ScrollTextScreen2* self, unsigned question,
                                              int fallback) {
    if (question == 0x480df13fu) {
        const unsigned visible = At<unsigned>(self, 0xd8);
        const unsigned first = At<unsigned>(self, 0xf0);
        const int total = At<int>(self, 0xdc);
        if (std::bit_cast<int>(visible + first) >= total) return -1;
    } else if (question == 0xb205316cu && At<int>(self, 0xf0) <= 0) {
        return -1;
    }
    return fallback;
}
void NFS_THISCALL ScrollTextScreen2::Notify(ScrollTextScreen2*, unsigned, void*, unsigned, unsigned) {
    // The terminal listener reuses all four original words and its return address.
    // Hold the table, but read its slot only after publishing those words.
    asm volatile("sub $12,%%esp\n\tlea 16(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $12,%%esp\n\t"
                 "test %%al,%%al\n\tmov (%%esp),%%ecx\n\tmov 4(%%esp),%%edx\n\tmov 8(%%esp),%%eax\n\t"
                 "lea 12(%%esp),%%esp\n\tjz 1f\n\t"
                 "movl $0,16(%%esp)\n\tmov %%eax,12(%%esp)\n\tmovl $0,8(%%esp)\n\t"
                 "movl $0xdead900d,4(%%esp)\n\tjmp *4(%%edx)\n\t1: ret $16"
                 :: "i"(&ScrollTextScreen2::ProcessNotification));
}
bool ScrollTextScreen2::ProcessNotification(ScrollTextScreen2* self, volatile unsigned* packet,
                                           NotificationTail* tail) {
    const unsigned query = packet[1];
    const unsigned message = packet[0];
    *tail = {nullptr, nullptr, 0};
    const int answer = LookupButton(self, message, reinterpret_cast<void*>(query));
    if (answer != 10) {
        void* const listener = At<void*>(self, 0x48);
        void* const table = At<void*>(listener, 0);
        *tail = {listener, table, std::bit_cast<unsigned>(answer)};
        return true;
    }
    TextScroller* const text = &self->text;
    text->HandleMessage(message);
    if (message == 0x911ab364u) {
        void* const listener = At<void*>(self, 0x48);
        void* const table = At<void*>(listener, 0);
        *tail = {listener, table, 1};
        return true;
    } else if (message == 0x5073ef13u || message == 0xd9feec59u) {
        const unsigned step = message == 0x5073ef13u ? 0x72619778u : 0x911c0a4bu;
        for (unsigned count = 0; count < 10; ++count) text->HandleMessage(step);
    } else if (message == 0xb19ba115u) {
        void* const listener = At<void*>(self, 0x48);
        void* const table = At<void*>(listener, 0);
        ListenerTarget(table)(listener, 0xb19b00b5u, 0, 0, 0);
        void* const manager = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
        ::nfs::frontend::ScreenPackageStack::Pop(manager, 1);
    }
    return false;
}

void NFS_THISCALL ScrollTextScreen2::Destroy(ScrollTextScreen2* self) {
    Lifetime state{self, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseExceptionalBase, &state);
}
void ScrollTextScreen2::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    At<unsigned>(state.owner, 0) = NFS_AT(rdata_008B69A4, 0x14);
    state.stage = 0;
    state.owner->text.Destroy();
    state.stage = -1;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(state.owner)->Destroy();
}
void ScrollTextScreen2::CleanupAllocation(void*, unsigned, unsigned) {
    asm volatile("push 12(%%esp)\n\tpush 12(%%esp)\n\tpush 12(%%esp)\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tret" :: "i"(&::nfs::memory::runtime::Release));
}
ScrollTextScreen2* ScrollTextScreen2::Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&ScrollTextScreen2::CreateArguments));
}
ScrollTextScreen2* ScrollTextScreen2::CreateArguments(volatile unsigned* setup) {
    Creation state{setup, nullptr, nullptr};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
void ScrollTextScreen2::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    void* const allocation = ::nfs::memory::runtime::Allocate(0x100);
    state.allocation = allocation;
    state.stage = 0;
    if (allocation != nullptr) state.result = Initialize(allocation, reinterpret_cast<void*>(*state.setup));
    state.stage = -1;
}
void ScrollTextScreen2::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) CleanupAllocation(state.allocation, NFS_AT(rdata_008B69C4), 0);
}
ScrollTextScreen2* NFS_THISCALL ScrollTextScreen2::Delete(ScrollTextScreen2*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4" :: "i"(&ScrollTextScreen2::DeleteArguments));
}
ScrollTextScreen2* ScrollTextScreen2::DeleteArguments(ScrollTextScreen2* self,
                                                   volatile unsigned char* flags) {
    Destroy(self);
    if ((*flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0078d9d0, nfs::frontend::ScrollTextScreen2::Initialize);
NFS_DIAGNOSTIC_CODE(0x0078d9d0, nfs::frontend::ScrollTextScreen2::Initialize);
NFS_BIND_CODE(0x0078dc20, nfs::frontend::ScrollTextScreen2::Notify);
NFS_DIAGNOSTIC_CODE(0x0078dc20, nfs::frontend::ScrollTextScreen2::Notify);
NFS_BIND_CODE(0x0078dd30, nfs::frontend::ScrollTextScreen2::LookupButton);
NFS_DIAGNOSTIC_CODE(0x0078dd30, nfs::frontend::ScrollTextScreen2::LookupButton);
NFS_BIND_CODE(0x0078dd70, nfs::frontend::ScrollTextScreen2::QueryScroll);
NFS_DIAGNOSTIC_CODE(0x0078dd70, nfs::frontend::ScrollTextScreen2::QueryScroll);
NFS_BIND_CODE(0x0078ddb0, nfs::frontend::ScrollTextScreen2::Delete);
NFS_DIAGNOSTIC_CODE(0x0078ddb0, nfs::frontend::ScrollTextScreen2::Delete);
NFS_BIND_CODE(0x0078ddd0, nfs::frontend::ScrollTextScreen2::Destroy);
NFS_DIAGNOSTIC_CODE(0x0078ddd0, nfs::frontend::ScrollTextScreen2::Destroy);
NFS_BIND_CODE(0x0078de30, nfs::frontend::ScrollTextScreen2::Create);
NFS_DIAGNOSTIC_CODE(0x0078de30, nfs::frontend::ScrollTextScreen2::Create);
