#include "game/world/original_data/world_object_slots.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/tutorial_movie_names.h"
#include "game/world/roads/trackstreamer.h"
#include "game/frontend/screens/movie_request_state.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/text/game_language.h"
#include "game/frontend/screens/feanytutorialscreen.h"
#include "game/frontend/screens/ingameanytutorialscreen.h"
#include "game/runtime/frame.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::leaf18 { bool TestGlobals_4b8c40(); }
namespace nfs::sweep48 {
}
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void*, const char*);
void CopyName_515e60(void*, const char*);
void* SelectByName(const char*, const void*);
void NFS_THISCALL MarkTutorial_517b30(void*, const char*);
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
void* ScreenStack() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}
const char* RequestedFEName() {
    return reinterpret_cast<const char*>(NFS_AT(data_008F3790,
        __builtin_offsetof(::nfs::copy::Data_008F3790, text)));
}
const char* RequestedInGameName() {
    return MovieRequestState::TutorialName();
}
struct Tutorial {
    const char* name;
    unsigned bit;
    const char* label;
};
const Tutorial tutorials[] = {
    {frontend::kTutorialMovieNames->drag, 0x40,
     reinterpret_cast<const char*>(NFS_AT(rdata_0089EA70))},
    {frontend::kTutorialMovieNames->speedtrap, 0x80,
     reinterpret_cast<const char*>(NFS_AT(rdata_0089EA58))},
    {frontend::kTutorialMovieNames->tollbooth, 0x100,
     reinterpret_cast<const char*>(NFS_AT(rdata_0089EA44))},
    {reinterpret_cast<const char*>(NFS_AT(rdata_0089B018)), 0x400,
     reinterpret_cast<const char*>(NFS_AT(rdata_0089EA34))},
    {reinterpret_cast<const char*>(NFS_AT(rdata_0089B028)), 0x200,
     reinterpret_cast<const char*>(NFS_AT(rdata_0089EA20))},
};
struct TutorialSelection {
    unsigned seed;
    bool matched;
};
TutorialSelection MarkFirstTutorial(const char* name, volatile unsigned char& untouched) {
    void* const card = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    // The native word addition precedes its null test and can wrap to zero.
    const unsigned flags = reinterpret_cast<unsigned>(Field<void*>(card, 0x10)) + 0xa8u;
    for (const auto& tutorial : tutorials) {
        if (str::Compare(name, tutorial.name) != 0) continue;
        if (flags != 0) {
            auto& word = *reinterpret_cast<volatile unsigned*>(flags + 4);
            const unsigned previous = word;
            if ((previous & tutorial.bit) == 0) {
                untouched = 0;
                word = previous | tutorial.bit;
            }
        }
        return {CodeAt<unsigned(const char*)>(0x00573140u)(tutorial.label), true};
    }
    return {0, false};
}

// The name is already the next call's physical argument while selection runs.
__attribute__((naked)) void SelectAndCopyName(const char*, const char*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\t"
        "pushl 8(%%esp)\n\tpushl $0x0348ff9f\n\tpushl %%eax\n\t"
        "call %c0\n\taddl $8, %%esp\n\tpushl %%eax\n\t"
        "call %c1\n\taddl $8, %%esp\n\tret\n\t"
        : : "i"(&SelectByName), "i"(&CopyName_515e60) : "memory");
}

// Retain both hash words and all four binding triplets until the final load.
// A callback may inspect or change an earlier pending packet on this stack.
__attribute__((naked)) const char* BindTutorialLabels(BaseScreen*, unsigned) {
    asm volatile(
        "pushl %%esi\n\tpushl %%edi\n\tmovl 12(%%esp), %%esi\n\t"
        "pushl 16(%%esp)\n\tpushl $%c0\n\tcall %c1\n\tmovl %%eax, %%edi\n\t"
        "movl 0x10(%%esi), %%eax\n\tpushl %%edi\n\tpushl $0x5a0ee0d9\n\tpushl %%eax\n\tcall %c2\n\t"
        "movl 0x10(%%esi), %%eax\n\tpushl %%edi\n\tpushl $0xf414bf3e\n\tpushl %%eax\n\tcall %c2\n\t"
        "movl 0x10(%%esi), %%eax\n\tpushl %%edi\n\tpushl $0x5a0ee0d8\n\tpushl %%eax\n\tcall %c2\n\t"
        "movl 0x10(%%esi), %%eax\n\tpushl %%edi\n\tpushl $0x07d2ea5d\n\tpushl %%eax\n\tcall %c2\n\t"
        "movl 0x10(%%esi), %%eax\n\taddl $0x38, %%esp\n\t"
        "popl %%edi\n\tpopl %%esi\n\tret\n\t"
        : : "i"(NFS_AT(rdata_0089EA18)), "i"(&str::HashSeeded),
            "i"(&::nfs::frontend::language::SetObjectTextKey) : "memory");
}
void EmitFE(BaseScreen& base, unsigned message) {
    const char* const name = static_cast<volatile BaseScreen&>(base).packageName;
    void* const stack = ScreenStack();
    ScreenEventQueue::QueueForName(static_cast<ScreenPackageStack*>(stack),
                                   reinterpret_cast<void*>(message), name, -4, 0xff);
}
void EmitInGame(BaseScreen& base, unsigned message) {
    const char* const name = static_cast<volatile BaseScreen&>(base).packageName;
    void* const stack = ScreenStack();
    ScreenEventQueue::QueueWithDefaultCommand(static_cast<ScreenPackageStack*>(stack),
                                              reinterpret_cast<void*>(message), name, 0);
}
}

void FEAnyTutorialScreen::PrepareTutorial(volatile unsigned char& untouched) {
    CodeAt<void()>(0x00569cc0u)();
    const char* const name = static_cast<volatile BaseScreen&>(base).packageName;
    if (name != nullptr) {
        void* const package = ScreenPackageStack::FindCurrentPackage(name);
        if (package != nullptr) {
            void* const record = static_cast<FEPackage*>(package)->FindObjectByHash(0x0348ff9fu);
            if (record != nullptr) {
                str::CopyN(Field<char*>(record, 0x24), RequestedFEName(), 0x100);
                Field<unsigned>(record, 0x1c) |= 0x400000u;
            }
        }
    }
    if (widescreen::UseRetailWidescreenAssets()) EmitFE(base, 0x70d2183bu);
    const TutorialSelection selection = MarkFirstTutorial(RequestedFEName(), untouched);
    // The fifth name mismatch branches straight to the emit, bypassing AL.
    if (!selection.matched || untouched != 0) EmitFE(base, 0x59291f95u);
    const char* const package = BindTutorialLabels(&base, selection.seed);
    MarkTutorial_517b30(&subtitles, RequestedFEName());
    if (::nfs::text::GameLanguage::Current() != 0 ||
        static_cast<volatile SubTitler&>(subtitles).field_1c != 0) {
        subtitles.Load(RequestedFEName(), package);
    }
}

void InGameAnyTutorialScreen::WaitForLoading() {
    while (*reinterpret_cast<volatile unsigned*>(NFS_AT(carLoaderStorage, 0x14)) != 0 ||
           world::TrackLoadingInProgress(&::nfs::world::TrackStreamer::Current()) ||
           leaf18::TestGlobals_4b8c40()) {
        game::UpdateLoadingFrame();
    }
}
void InGameAnyTutorialScreen::PrepareTutorial() {
    const char* const trax = reinterpret_cast<const char*>(NFS_AT(rdata_00897414));
    if (NameExists_516b50(ScreenStack(), trax))
        ScreenPackageStack::Current()->PopUncontrolledPackage(trax);
    SelectAndCopyName(static_cast<volatile BaseScreen&>(base).packageName, RequestedInGameName());
    if (widescreen::UseRetailWidescreenAssets()) EmitInGame(base, 0x70d2183bu);
    volatile unsigned char untouched = 1;
    const TutorialSelection selection = MarkFirstTutorial(RequestedInGameName(), untouched);
    if (!selection.matched || untouched != 0) EmitInGame(base, 0x59291f95u);
    const char* const package = BindTutorialLabels(&base, selection.seed);
    subtitles.OpenWhenEnabled(RequestedInGameName(), package);
}
}  // namespace nfs::frontend
