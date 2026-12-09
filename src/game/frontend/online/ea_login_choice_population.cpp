#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/ea_login_screen.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
using FormatIgnoringSizeFn = int(char* destination, int size, const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}
namespace nfs::sweep22 {
void NFS_THISCALL DropRing_586d40(void* self);
}
namespace nfs::frontend {
void NFS_THISCALL MarkPeer_592710(void* self, void* item);
void NFS_THISCALL Unmark_5a5790(void* self, void* datum);

// One invocation keeps the borrowed names and both original 0x21-byte scratch
// arrays alive through all three row publications and their callbacks.
struct OnlineEALoginScreen::ChoicePopulation {
    const char* left;
    const char* right;
    bool both;
    char name[0x21];
    char text[0x21];
    int index;
    void* row;
};

namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using HashFn = unsigned(const char*);
using TextOfFn = const char* NFS_THISCALL(void*);
using ClearRowsFn = void NFS_THISCALL(void*);
using SetCaptionFn = void NFS_THISCALL(void*, const char*, int);
using AttachRowFn = void NFS_THISCALL(void*, void*);
}

void OnlineEALoginScreen::ResolveChoiceSources(ChoicePopulation& population) {
    void* const self = this;
    void* const source = reinterpret_cast<void*>(Global<unsigned>(NFS_AT(bss_0091CF90)) +
                                                 0x134u);
    population.left = ::nfs::CodeAt<TextOfFn>(0x0056e320u)(source);
    population.right = ::nfs::CodeAt<TextOfFn>(0x0056e360u)(source);
    ::nfs::Named<ClearRowsFn>(&::nfs::sweep22::DropRing_586d40)(&At<unsigned char>(self, 0x34));
    population.both = *population.left != '\0' && *population.right != '\0';
}

void OnlineEALoginScreen::PrepareChoiceRow(ChoicePopulation& population) {
    auto& name = population.name;
    auto& text = population.text;
    const int index = population.index;
    const bool both = population.both;
    const char* const left = population.left;
    ::nfs::Named<::nfs::str::FormatIgnoringSizeFn>(&::nfs::str::FormatIgnoringSize)(name, 0x21,
                                       reinterpret_cast<const char*>(
                                           NFS_AT(rdata_0089DB94)),
                                       static_cast<unsigned>(index) + 1u);

    void* const row = ::nfs::memory::runtime::Allocate(0x1c);
    population.row = row;
    if (row != nullptr) {
        unsigned char* const links = &At<unsigned char>(row, 0xc);
        At<void*>(links, 0x0) = links;
        At<void*>(links, 0x4) = links;
        At<unsigned char>(row, 0x14) = 1u;
        At<unsigned>(row, 0x0) = NFS_AT(rdata_0089DB64, 0x10);
        At<int>(row, 0x18) = -1;
    }

    if (index == 0) {
        if (both) {
            const char* const fallback =
                ::nfs::frontend::language::LookupText(0x3d0447aau);
            ::nfs::Named<::nfs::str::FormatIgnoringSizeFn>(&::nfs::str::FormatIgnoringSize)(text, 0x21, fallback, left);
            At<int>(row, 0x18) = 2;
        } else {
            ::nfs::CopyText(text,
                            ::nfs::frontend::language::LookupText(
                                0xed21b47fu));
            At<int>(row, 0x18) = 0;
        }
    } else if (index == 1) {
        if (both) {
            ::nfs::CopyText(text,
                            ::nfs::frontend::language::LookupText(
                                0xed21b47fu));
            At<int>(row, 0x18) = 0;
        } else {
            ::nfs::CopyText(text,
                            ::nfs::frontend::language::LookupText(
                                0x036e79b9u));
            At<int>(row, 0x18) = 1;
        }
    } else {
        if (both) {
            ::nfs::CopyText(text,
                            ::nfs::frontend::language::LookupText(
                                0x036e79b9u));
            At<int>(row, 0x18) = 1;
        } else {
            text[0] = '\0';
            At<int>(row, 0x18) = -1;
        }
    }

}

void OnlineEALoginScreen::PublishChoiceRow(ChoicePopulation& population) {
    auto* const obj = this;
    void* const self = this;
    auto& name = population.name;
    auto& text = population.text;
    void* const row = population.row;
    const unsigned key = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(name);
    ::nfs::frontend::FormatPackageText(
        const_cast<char*>(obj->base.packageName), key,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), text);

    ::nfs::CodeAt<SetCaptionFn>(0x0051dcf0u)(row, text, 0);
    ::nfs::CodeAt<AttachRowFn>(0x005868e0u)(&At<unsigned char>(self, 0x34), row);
    if (At<int>(row, 0x18) == -1) {
        ::nfs::Named<AttachRowFn>(&::nfs::frontend::Unmark_5a5790)(&At<unsigned char>(self, 0x34),
                                         row);
    } else {
        ::nfs::Named<AttachRowFn>(&::nfs::frontend::MarkPeer_592710)(&At<unsigned char>(self, 0x34),
                                         row);
    }
}

// 0x00533DB0: thiscall0/RET0, source void. The distinct accepted BuildChoiceRows
// operation creates the widget rows before this caption/action population.
// This canonical entry can be called from a native four-byte-aligned seat.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL OnlineEALoginScreen::PopulateChoices(OnlineEALoginScreen* self) {
    ChoicePopulation population;
    self->ResolveChoiceSources(population);
    for (population.index = 0; population.index < 3; ++population.index) {
        self->PrepareChoiceRow(population);
        self->PublishChoiceRow(population);
    }
}

} // namespace nfs::frontend

NFS_BIND_CODE(0x00533db0, nfs::frontend::OnlineEALoginScreen::PopulateChoices);
NFS_DIAGNOSTIC_CODE(0x00533db0, nfs::frontend::OnlineEALoginScreen::PopulateChoices);
