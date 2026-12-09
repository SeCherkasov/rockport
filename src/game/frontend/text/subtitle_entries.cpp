#include "game/frontend/widgets/feobject.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/legacy/subtitler.h"
#include "game/frontend/text/subtitle_detail.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
// These provider boundaries preserve physical EAX and raw coordinate words.
// They do not change the accepted provider implementations or typed interfaces.
namespace subtitle_detail {
int FormatPath(char* out, unsigned room, const char* format, const char* file) {
    return CodeAt<int(char*, unsigned, const char*, ...)>(0x004647e0u)(out, room, format, file);
}
unsigned MakeCurrent(void* widget, void* script) {
    return reinterpret_cast<unsigned>(static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(script, 0));
}
unsigned KnownText(unsigned hash) { return CodeAt<unsigned(unsigned)>(0x0056bc00u)(hash); }
unsigned PublishText(void* widget, unsigned hash) {
    return CodeAt<unsigned(void*, unsigned)>(0x00515c00u)(widget, hash);
}
void ReadCoordinates(void* widget, unsigned* first, unsigned* second) {
    CodeAt<void(void*, unsigned*, unsigned*)>(0x00514fd0u)(widget, first, second);
}
unsigned SetSecondCoordinate(void* widget, unsigned second) {
    return CodeAt<unsigned(void*, unsigned)>(0x00527e30u)(widget, second);
}
void SetCoordinates(void* widget, unsigned first, unsigned second) {
    CodeAt<void(void*, unsigned, unsigned)>(0x00524cc0u)(widget, first, second);
}
unsigned QueueClear(void* engine, void* node) {
    return static_cast<FEngine*>(engine)->QueueMessage(
        reinterpret_cast<void*>(0xdbdf2888u), nullptr, node,
        reinterpret_cast<void*>(0xfffffffcu), nullptr);
}
}  // namespace subtitle_detail
struct SubtitleEntries {
    static unsigned __attribute__((noipa, force_align_arg_pointer)) Load(SubTitler* self, const volatile unsigned* words) {
        return self->LoadArguments(words);
    }
    static unsigned __attribute__((noipa, force_align_arg_pointer)) Open(SubTitler* self, const volatile unsigned* words) {
        return self->OpenArguments(words);
    }
};
#define SUBTITLE_WORDS(name, helper) \
    __attribute__((naked, noipa)) unsigned NFS_THISCALL name(void*, const char*, const char*) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
                     "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8" \
                     :: "i"(&SubtitleEntries::helper)); \
    }
SUBTITLE_WORDS(LoadSubtitleEntry, Load)
SUBTITLE_WORDS(OpenSubtitleEntry, Open)
#undef SUBTITLE_WORDS
SubTitler* __attribute__((force_align_arg_pointer)) NFS_THISCALL InitializeSubtitleEntry(void* self) {
    return static_cast<SubTitler*>(self)->Initialize();
}
unsigned __attribute__((force_align_arg_pointer)) NFS_THISCALL SettleSubtitleEntry(void* self) {
    return static_cast<SubTitler*>(self)->Settle();
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00517a50, nfs::frontend::InitializeSubtitleEntry);
NFS_DIAGNOSTIC_CODE(0x00517a50, nfs::frontend::InitializeSubtitleEntry);
NFS_BIND_CODE(0x00526080, nfs::frontend::LoadSubtitleEntry);
NFS_DIAGNOSTIC_CODE(0x00526080, nfs::frontend::LoadSubtitleEntry);
NFS_BIND_CODE(0x00542da0, nfs::frontend::OpenSubtitleEntry);
NFS_DIAGNOSTIC_CODE(0x00542da0, nfs::frontend::OpenSubtitleEntry);
NFS_BIND_CODE(0x00542dd0, nfs::frontend::SettleSubtitleEntry);
NFS_DIAGNOSTIC_CODE(0x00542dd0, nfs::frontend::SettleSubtitleEntry);
