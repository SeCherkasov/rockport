#include "game/text/game_language.h"

#include "core/hook.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "game/frontend/original_data/objects.h"
#endif

namespace nfs::text {
namespace {
using LanguageWord __attribute__((may_alias)) = unsigned;
static_assert(sizeof(LanguageWord) == 4);

volatile LanguageWord& SelectionWord() {
#if defined(__x86_64__)
    static volatile LanguageWord selection = GameLanguage::kUnselected;
    return selection;
#else
    return *reinterpret_cast<volatile LanguageWord*>(NFS_AT(data_008F41C0));
#endif
}
}  // namespace

unsigned GameLanguage::Current() {
    return SelectionWord();
}

void GameLanguage::PublishSelection(unsigned selection) {
    SelectionWord() = selection;
}

}  // namespace nfs::text

NFS_BIND_CODE(0x0056bb20, nfs::text::GameLanguage::Current);
NFS_DIAGNOSTIC_CODE(0x0056bb20, nfs::text::GameLanguage::Current);
