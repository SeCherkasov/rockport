#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_catalog.h"
#include "game/init/build_identity.h"
#include "game/text/game_language.h"
#include "game/frontend/screens/credits_roll_screen.h"

#include "core/hook.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Assign_5121f0(void* self, const void* source);
void* SelectNodeOfKind2_5251e0(const char* screen, const void* key);
void NFS_THISCALL RemoveCachedRender_59aae0(void* self, void* object, void* with);
}
namespace nfs::shape21 {
bool StateIsOneOfSix();
}
namespace nfs::str {
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::memory {
void HeapFree(void* block);
}
namespace nfs::sweep18 {
void NextEndScreen_532dd0();
}
namespace nfs::stl {
void NFS_THISCALL UnlinkAndPoison(void* self, unsigned* node);
}

namespace nfs::frontend {
namespace {
constexpr unsigned kEndGameRollStarted = 0x406415e3u;
constexpr unsigned kBroadcastRollStarted = 0x911ab364u;
constexpr unsigned kLoadCreditsText = 0x35f8620bu;
constexpr unsigned kParkLineNode = 0x29161540u;
constexpr unsigned kAdvanceCreditsLine = 0xe6e946b8u;
constexpr unsigned kFinishCreditsRoll = 0xe1fde1d1u;
constexpr unsigned kRetireParkedLine = 0xc98356bau;

template <class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned>(object) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
#define CREDITS_FRAME \
    volatile unsigned frameAnchor = 0; \
    asm volatile("" : : "m"(frameAnchor) : "memory")
#define CREDITS_X87 \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

void* __attribute__((noipa, optimize("no-omit-frame-pointer")))
FindArea(const char* package) {
    CREDITS_FRAME;
    void* area;
    // The hash word stays pending through the two-word node lookup.
    asm volatile("push %[name]\n\tcall %P[hash]\n\tpush %%eax\n\t"
        "push %%esi\n\tcall %P[select]\n\tadd $12, %%esp"
        : "=a"(area)
        : "S"(package), [name] "i"(NFS_AT(rdata_0089DB18)),
          [hash] "i"(&str::HashUpperUnsigned), [select] "i"(&SelectNodeOfKind2_5251e0)
        : "ecx", "edx", "cc", "memory", CREDITS_X87);
    return area;
}
void* __attribute__((noipa, optimize("no-omit-frame-pointer")))
CloneLine(void* area, void* heldTable) {
    CREDITS_FRAME;
    void* node;
    // The table and tree are already held. The virtual slot is read only
    // after zero is pending, as 533205..533207; the callee removes it.
    asm volatile("push $0\n\tmov %%esi, %%ecx\n\tcall *4(%%edi)"
        : "=a"(node)
        : "S"(area), "D"(heldTable)
        : "ecx", "edx", "cc", "memory", CREDITS_X87);
    return node;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
DestroyParkedNode(void* object, void* heldTable) {
    CREDITS_FRAME;
    // Native5332F4 holds the table; slot0 is read after PUSH1 at5332F6.
    // The scalar deleting destructor removes its one outgoing word.
    asm volatile("push $1\n\tmov %%esi, %%ecx\n\tcall *(%%edi)"
        : : "S"(object), "D"(heldTable)
        : "eax", "ecx", "edx", "cc", "memory", CREDITS_X87);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
CopyLineStyle(CreditsRollScreen* screen, void* node) {
    CREDITS_FRAME;
    // Load the source from the fresh template, then push it before reading
    // the destination holder. Assign removes its one outgoing word.
    asm volatile("mov 48(%%esi), %%eax\n\tmov 44(%%eax), %%ecx\n\t"
        "push %%ecx\n\tmov 44(%%edi), %%ecx\n\tcall %P[assign]"
        : : "S"(screen), "D"(node), [assign] "i"(&Assign_5121f0)
        : "eax", "ecx", "edx", "cc", "memory", CREDITS_X87);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
StartLineAnimation(void* node, const char* name) {
    CREDITS_FRAME;
    // force=0 is already pending during hashing; only the hash argument is
    // popped before SetScript consumes the hash and the original force word.
    asm volatile("push $0\n\tpush %%esi\n\tcall %P[hash]\n\t"
        "add $4, %%esp\n\tmov %%edi, %%ecx\n\tpush %%eax\n\tcall %P[script]"
        : : "S"(name), "D"(node), [hash] "i"(&str::HashUpperUnsigned),
          [script] "i"(&::nfs::frontend::FEObject::SetScriptStorage)
        : "eax", "ecx", "edx", "cc", "memory", CREDITS_X87);
}
}

bool CreditsRollScreen::IsEndGameRoll() {
    void* const record = Global<void*>(NFS_AT(bss_0091CF90));
    return (Field<unsigned>(record, 0x12c) & 0x40000u) != 0;
}
void CreditsRollScreen::BroadcastRollStarted() {
    void* const sink = Global<void*>(NFS_AT(publishedFrontendController));
    const unsigned head = Field<unsigned>(sink, 0) + 0xd8u;
    if (head == 0) return;
    void* node = Field<void*>(reinterpret_cast<void*>(head), 8);
    while (node != nullptr) {
        auto* const engine = Field<FEngine*>(sink, 0);
        engine->QueueMessage(reinterpret_cast<void*>(0x587c018bu), nullptr, node,
                             reinterpret_cast<void*>(0xfffffffcu), nullptr);
        node = Field<void*>(node, 4);
    }
}
void CreditsRollScreen::LoadText() {
    const char* language = language::LanguageCatalog::NameForKey(::nfs::text::GameLanguage::Current());
    const char* region = Text(NFS_AT(sharedZeroSentinel));
    if (::nfs::text::GameLanguage::Current() == 0) {
        if (static_cast<unsigned char>(init::BuildIdentity::NorthAmericaReply()) != 0) {
            region = Text(NFS_AT(rdata_0089DB38, 0xc));
        } else if (shape21::StateIsOneOfSix()) {
            region = Text(NFS_AT(rdata_0089DB38, 8));
        } else {
            language = Text(NFS_AT(rdata_0089DB38));
        }
    }
    char path[0x20];
    str::FormatIgnoringSize(path, 0x20, Text(NFS_AT(rdata_0089DB24)), region, language);
    UnicodeFile::Load(&text, path);
    UnicodeFile::Wrap(&text, 0x2d);
    const char* const heldPackage = package;
    areaTemplate = FindArea(heldPackage);
    rolling = 1;
}
void CreditsRollScreen::AdvanceLine() {
    if (rolling == 0) return;
    void* line = text.Next();
    if (line == nullptr) {
        line = text.Begin();
        if (line == nullptr) return;
    }
    void* const area = areaTemplate;
    void* const table = Field<void*>(area, 0);
    void* const heldTree = objectTree;
    void* const node = CloneLine(area, table);
    Field<unsigned>(node, 0x58) = 0;
    CopyLineStyle(this, node);
    static_cast<FEString*>(node)->SetWideText(line);
    const char* const animation = Text(IsEndGameRoll()
        ? NFS_AT(rdata_0089DAF8) : NFS_AT(rdata_0089DB0C));
    StartLineAnimation(node, animation);
    FEPackage::AdoptObject(static_cast<FEPackage*>(heldTree),
                           static_cast<FEObject*>(node));
}
void CreditsRollScreen::FinishRoll() {
    void* const storage = text.storage;
    if (storage != nullptr) {
        memory::HeapFree(storage);
        text.storage = nullptr;
    }
    rolling = 0;
    if (IsEndGameRoll()) {
        sweep18::NextEndScreen_532dd0();
    } else {
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089D1F0)),
                         nullptr, nullptr, 0);
    }
}
void CreditsRollScreen::RetireParkedNode() {
    void* const parked = parkedNode;
    if (parked == nullptr) return;
    void* const tree = objectTree;
    stl::UnlinkAndPoison(reinterpret_cast<void*>(reinterpret_cast<unsigned>(tree) + 0x44u),
                         static_cast<unsigned*>(parked));
    void* const renderObject = parkedNode;
    void* const renderPool = Global<void*>(NFS_AT(bss_0091CFA8));
    RemoveCachedRender_59aae0(renderPool, renderObject, nullptr);
    void* const again = parkedNode;
    if (again != nullptr) {
        void* const table = Field<void*>(again, 0);
        DestroyParkedNode(again, table);
    }
    parkedNode = nullptr;
}
void CreditsRollScreen::Route(CreditsRollScreen* screen, unsigned message,
                              const volatile unsigned* incoming) {
    switch (message) {
    case kEndGameRollStarted:
        if (IsEndGameRoll()) BroadcastRollStarted();
        return;
    case kBroadcastRollStarted:
        BroadcastRollStarted();
        return;
    case kLoadCreditsText:
        screen->LoadText();
        return;
    case kParkLineNode:
        screen->parkedNode = reinterpret_cast<void*>(incoming[1]);
        return;
    case kAdvanceCreditsLine:
        screen->AdvanceLine();
        return;
    case kFinishCreditsRoll:
        screen->FinishRoll();
        return;
    case kRetireParkedLine:
        screen->RetireParkedNode();
        return;
    default:
        return;
    }
}
void NFS_THISCALL __attribute__((naked, noipa)) CreditsRollScreen::Notify(
    CreditsRollScreen*, unsigned, void*, unsigned, unsigned) {
    // Message is held from original entry, payload is borrowed until its arm.
    asm volatile("mov 4(%%esp), %%eax\n\tlea 4(%%esp), %%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[route]\n\t"
        "add $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $16"
        : : [route] "i"(&Route) : "eax", "ecx", "edx", "cc", "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00533030, nfs::frontend::CreditsRollScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x00533030, nfs::frontend::CreditsRollScreen::Notify);
