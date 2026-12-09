#include "game/frontend/widgets/widget_construction_prefix.h"
#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/frontend/widgets/fe_toggle_widget.h"

#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

WidgetConstructionPrefix* __attribute__((force_align_arg_pointer, noinline))
WidgetConstructionPrefix::Initialize(unsigned char flag) {
    auto* const fields = static_cast<volatile WidgetConstructionPrefix*>(this);
    fields->originXWord = 0;
    fields->originYWord = 0;
    fields->spanXWord = 0;
    fields->spanYWord = 0;
    fields->insetXWord = 0xc38a0000u;
    fields->insetYWord = 0xc1200000u;
    fields->frame = nullptr;
    fields->stateFlag = flag;
    fields->unk_29 = 0;
    fields->accepted = 0;
    fields->table = NFS_AT(rdata_008A139C);
    fields->unk_2c = 0;
    fields->unk_30 = 0;
    fields->unk_34 = 0;
    return this;
}

WidgetConstructionPrefix* __attribute__((force_align_arg_pointer, noinline))
WidgetConstructionPrefix::InitializeDerived(unsigned flagWord, unsigned derivedTable) {
    Initialize(static_cast<unsigned char>(flagWord));
    static_cast<volatile WidgetConstructionPrefix*>(this)->table = derivedTable;
    return this;
}

FESliderWidget* __attribute__((force_align_arg_pointer, noinline))
FESliderWidget::InitializeDerived(unsigned flagWord, unsigned derivedTable) {
    Initialize(flagWord);
    static_cast<volatile FESliderWidget*>(this)->table = derivedTable;
    return this;
}

FEToggleWidget* __attribute__((force_align_arg_pointer, noinline))
FEToggleWidget::InitializeDerived(unsigned flagWord, unsigned derivedTable) {
    Initialize(static_cast<unsigned char>(flagWord));
    static_cast<volatile FEToggleWidget*>(this)->table = derivedTable;
    return this;
}

namespace {

// Each front retains its native identity and full self result. Keep the aligned
// frame while calling normal C++ owners from the native four-byte boundary.
WidgetConstructionPrefix* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
InitializeWidgetPrefix(WidgetConstructionPrefix* widget, unsigned char flag) {
    return widget->Initialize(flag);
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a6a0(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x80));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a6f0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0xc0));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a710(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0xfc));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a730(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x138));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a750(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x178));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a770(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x1b8));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a790(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x1f8));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a7b0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x238));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a7d0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x274));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a7f0(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x2b0));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a810(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x2f0));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a830(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x330));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a850(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x36c));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a870(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x3a8));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a890(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x3e8));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a8b0(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x428));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a8d0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x468));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a8f0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x4a4));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a910(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x4e0));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a930(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x520));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a950(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x55c));
}

FESliderWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a970(FESliderWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x598));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a990(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x5d8));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a9b0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x614));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a9d0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x650));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51a9f0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x68c));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51aa10(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x6c8));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51aa30(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x704));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51aa50(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x740));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51aa70(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x77c));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51aa90(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x7b8));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51aab0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x7f4));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51aad0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x830));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51aaf0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x86c));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51ab10(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x8a8));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_51ab30(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089B890, 0x8e4));
}

WidgetConstructionPrefix* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_520d40(WidgetConstructionPrefix* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089C6A4));
}

WidgetConstructionPrefix* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_520e30(WidgetConstructionPrefix* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089C6A4, 0x38));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_5216a0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_0089C8E0));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7ab930(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B75E0));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7ab9f0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B75E0, 0x3c));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7abc20(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0x3c));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7abce0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0x78));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7abda0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0xb4));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7abfb0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0x12c));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7ac0c0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0x168));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7ac1b0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0x1a4));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7ac280(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0x1e0));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7ac380(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0x21c));
}

FEToggleWidget* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
Construct_7ac4d0(FEToggleWidget* widget, unsigned flagWord) {
    return widget->InitializeDerived(flagWord, NFS_AT(rdata_008B7670, 0x258));
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005890F0, nfs::frontend::InitializeWidgetPrefix);
NFS_DIAGNOSTIC_CODE(0x005890F0, nfs::frontend::InitializeWidgetPrefix);
NFS_BIND_CODE(0x0051A6A0, nfs::frontend::Construct_51a6a0);
NFS_DIAGNOSTIC_CODE(0x0051A6A0, nfs::frontend::Construct_51a6a0);
NFS_BIND_CODE(0x0051A6F0, nfs::frontend::Construct_51a6f0);
NFS_DIAGNOSTIC_CODE(0x0051A6F0, nfs::frontend::Construct_51a6f0);
NFS_BIND_CODE(0x0051A710, nfs::frontend::Construct_51a710);
NFS_DIAGNOSTIC_CODE(0x0051A710, nfs::frontend::Construct_51a710);
NFS_BIND_CODE(0x0051A730, nfs::frontend::Construct_51a730);
NFS_DIAGNOSTIC_CODE(0x0051A730, nfs::frontend::Construct_51a730);
NFS_BIND_CODE(0x0051A750, nfs::frontend::Construct_51a750);
NFS_DIAGNOSTIC_CODE(0x0051A750, nfs::frontend::Construct_51a750);
NFS_BIND_CODE(0x0051A770, nfs::frontend::Construct_51a770);
NFS_DIAGNOSTIC_CODE(0x0051A770, nfs::frontend::Construct_51a770);
NFS_BIND_CODE(0x0051A790, nfs::frontend::Construct_51a790);
NFS_DIAGNOSTIC_CODE(0x0051A790, nfs::frontend::Construct_51a790);
NFS_BIND_CODE(0x0051A7B0, nfs::frontend::Construct_51a7b0);
NFS_DIAGNOSTIC_CODE(0x0051A7B0, nfs::frontend::Construct_51a7b0);
NFS_BIND_CODE(0x0051A7D0, nfs::frontend::Construct_51a7d0);
NFS_DIAGNOSTIC_CODE(0x0051A7D0, nfs::frontend::Construct_51a7d0);
NFS_BIND_CODE(0x0051A7F0, nfs::frontend::Construct_51a7f0);
NFS_DIAGNOSTIC_CODE(0x0051A7F0, nfs::frontend::Construct_51a7f0);
NFS_BIND_CODE(0x0051A810, nfs::frontend::Construct_51a810);
NFS_DIAGNOSTIC_CODE(0x0051A810, nfs::frontend::Construct_51a810);
NFS_BIND_CODE(0x0051A830, nfs::frontend::Construct_51a830);
NFS_DIAGNOSTIC_CODE(0x0051A830, nfs::frontend::Construct_51a830);
NFS_BIND_CODE(0x0051A850, nfs::frontend::Construct_51a850);
NFS_DIAGNOSTIC_CODE(0x0051A850, nfs::frontend::Construct_51a850);
NFS_BIND_CODE(0x0051A870, nfs::frontend::Construct_51a870);
NFS_DIAGNOSTIC_CODE(0x0051A870, nfs::frontend::Construct_51a870);
NFS_BIND_CODE(0x0051A890, nfs::frontend::Construct_51a890);
NFS_DIAGNOSTIC_CODE(0x0051A890, nfs::frontend::Construct_51a890);
NFS_BIND_CODE(0x0051A8B0, nfs::frontend::Construct_51a8b0);
NFS_DIAGNOSTIC_CODE(0x0051A8B0, nfs::frontend::Construct_51a8b0);
NFS_BIND_CODE(0x0051A8D0, nfs::frontend::Construct_51a8d0);
NFS_DIAGNOSTIC_CODE(0x0051A8D0, nfs::frontend::Construct_51a8d0);
NFS_BIND_CODE(0x0051A8F0, nfs::frontend::Construct_51a8f0);
NFS_DIAGNOSTIC_CODE(0x0051A8F0, nfs::frontend::Construct_51a8f0);
NFS_BIND_CODE(0x0051A910, nfs::frontend::Construct_51a910);
NFS_DIAGNOSTIC_CODE(0x0051A910, nfs::frontend::Construct_51a910);
NFS_BIND_CODE(0x0051A930, nfs::frontend::Construct_51a930);
NFS_DIAGNOSTIC_CODE(0x0051A930, nfs::frontend::Construct_51a930);
NFS_BIND_CODE(0x0051A950, nfs::frontend::Construct_51a950);
NFS_DIAGNOSTIC_CODE(0x0051A950, nfs::frontend::Construct_51a950);
NFS_BIND_CODE(0x0051A970, nfs::frontend::Construct_51a970);
NFS_DIAGNOSTIC_CODE(0x0051A970, nfs::frontend::Construct_51a970);
NFS_BIND_CODE(0x0051A990, nfs::frontend::Construct_51a990);
NFS_DIAGNOSTIC_CODE(0x0051A990, nfs::frontend::Construct_51a990);
NFS_BIND_CODE(0x0051A9B0, nfs::frontend::Construct_51a9b0);
NFS_DIAGNOSTIC_CODE(0x0051A9B0, nfs::frontend::Construct_51a9b0);
NFS_BIND_CODE(0x0051A9D0, nfs::frontend::Construct_51a9d0);
NFS_DIAGNOSTIC_CODE(0x0051A9D0, nfs::frontend::Construct_51a9d0);
NFS_BIND_CODE(0x0051A9F0, nfs::frontend::Construct_51a9f0);
NFS_DIAGNOSTIC_CODE(0x0051A9F0, nfs::frontend::Construct_51a9f0);
NFS_BIND_CODE(0x0051AA10, nfs::frontend::Construct_51aa10);
NFS_DIAGNOSTIC_CODE(0x0051AA10, nfs::frontend::Construct_51aa10);
NFS_BIND_CODE(0x0051AA30, nfs::frontend::Construct_51aa30);
NFS_DIAGNOSTIC_CODE(0x0051AA30, nfs::frontend::Construct_51aa30);
NFS_BIND_CODE(0x0051AA50, nfs::frontend::Construct_51aa50);
NFS_DIAGNOSTIC_CODE(0x0051AA50, nfs::frontend::Construct_51aa50);
NFS_BIND_CODE(0x0051AA70, nfs::frontend::Construct_51aa70);
NFS_DIAGNOSTIC_CODE(0x0051AA70, nfs::frontend::Construct_51aa70);
NFS_BIND_CODE(0x0051AA90, nfs::frontend::Construct_51aa90);
NFS_DIAGNOSTIC_CODE(0x0051AA90, nfs::frontend::Construct_51aa90);
NFS_BIND_CODE(0x0051AAB0, nfs::frontend::Construct_51aab0);
NFS_DIAGNOSTIC_CODE(0x0051AAB0, nfs::frontend::Construct_51aab0);
NFS_BIND_CODE(0x0051AAD0, nfs::frontend::Construct_51aad0);
NFS_DIAGNOSTIC_CODE(0x0051AAD0, nfs::frontend::Construct_51aad0);
NFS_BIND_CODE(0x0051AAF0, nfs::frontend::Construct_51aaf0);
NFS_DIAGNOSTIC_CODE(0x0051AAF0, nfs::frontend::Construct_51aaf0);
NFS_BIND_CODE(0x0051AB10, nfs::frontend::Construct_51ab10);
NFS_DIAGNOSTIC_CODE(0x0051AB10, nfs::frontend::Construct_51ab10);
NFS_BIND_CODE(0x0051AB30, nfs::frontend::Construct_51ab30);
NFS_DIAGNOSTIC_CODE(0x0051AB30, nfs::frontend::Construct_51ab30);
NFS_BIND_CODE(0x00520D40, nfs::frontend::Construct_520d40);
NFS_DIAGNOSTIC_CODE(0x00520D40, nfs::frontend::Construct_520d40);
NFS_BIND_CODE(0x00520E30, nfs::frontend::Construct_520e30);
NFS_DIAGNOSTIC_CODE(0x00520E30, nfs::frontend::Construct_520e30);
NFS_BIND_CODE(0x005216A0, nfs::frontend::Construct_5216a0);
NFS_DIAGNOSTIC_CODE(0x005216A0, nfs::frontend::Construct_5216a0);
NFS_BIND_CODE(0x007AB930, nfs::frontend::Construct_7ab930);
NFS_DIAGNOSTIC_CODE(0x007AB930, nfs::frontend::Construct_7ab930);
NFS_BIND_CODE(0x007AB9F0, nfs::frontend::Construct_7ab9f0);
NFS_DIAGNOSTIC_CODE(0x007AB9F0, nfs::frontend::Construct_7ab9f0);
NFS_BIND_CODE(0x007ABC20, nfs::frontend::Construct_7abc20);
NFS_DIAGNOSTIC_CODE(0x007ABC20, nfs::frontend::Construct_7abc20);
NFS_BIND_CODE(0x007ABCE0, nfs::frontend::Construct_7abce0);
NFS_DIAGNOSTIC_CODE(0x007ABCE0, nfs::frontend::Construct_7abce0);
NFS_BIND_CODE(0x007ABDA0, nfs::frontend::Construct_7abda0);
NFS_DIAGNOSTIC_CODE(0x007ABDA0, nfs::frontend::Construct_7abda0);
NFS_BIND_CODE(0x007ABFB0, nfs::frontend::Construct_7abfb0);
NFS_DIAGNOSTIC_CODE(0x007ABFB0, nfs::frontend::Construct_7abfb0);
NFS_BIND_CODE(0x007AC0C0, nfs::frontend::Construct_7ac0c0);
NFS_DIAGNOSTIC_CODE(0x007AC0C0, nfs::frontend::Construct_7ac0c0);
NFS_BIND_CODE(0x007AC1B0, nfs::frontend::Construct_7ac1b0);
NFS_DIAGNOSTIC_CODE(0x007AC1B0, nfs::frontend::Construct_7ac1b0);
NFS_BIND_CODE(0x007AC280, nfs::frontend::Construct_7ac280);
NFS_DIAGNOSTIC_CODE(0x007AC280, nfs::frontend::Construct_7ac280);
NFS_BIND_CODE(0x007AC380, nfs::frontend::Construct_7ac380);
NFS_DIAGNOSTIC_CODE(0x007AC380, nfs::frontend::Construct_7ac380);
NFS_BIND_CODE(0x007AC4D0, nfs::frontend::Construct_7ac4d0);
NFS_DIAGNOSTIC_CODE(0x007AC4D0, nfs::frontend::Construct_7ac4d0);

namespace nfs::frontend {
namespace {

void NFS_THISCALL EnableWidgetState(WidgetConstructionPrefix* widget) {
    widget->stateFlag = 1;
}

void NFS_THISCALL DisableWidgetState(WidgetConstructionPrefix* widget) {
    widget->stateFlag = 0;
}

struct __attribute__((may_alias)) WidgetOriginWords {
    unsigned x;
    unsigned y;
};
static_assert(sizeof(WidgetOriginWords) == 8);

unsigned NFS_THISCALL CopyWidgetOrigin(volatile WidgetConstructionPrefix* widget,
                                       const volatile WidgetOriginWords* origin) {
    // The first write can overlap the second input word.
    widget->originXWord = origin->x;
    const unsigned y = origin->y;
    widget->originYWord = y;
    return y;
}

// The native base destructor leaves EAX, EDX and flags unchanged. Each entry
// retains its own identity because the original tables and EH can call it.
template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreWidgetBaseDispatch(WidgetConstructionPrefix*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_0089B890)),
                   [dispatch] "i"(offsetof(WidgetConstructionPrefix, table))
                 : "memory");
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051a400, nfs::frontend::RestoreWidgetBaseDispatch<0x0051a400>);
NFS_DIAGNOSTIC_CODE(0x0051a400, nfs::frontend::RestoreWidgetBaseDispatch<0x0051a400>);
NFS_BIND_CODE(0x0051a410, nfs::frontend::EnableWidgetState);
NFS_DIAGNOSTIC_CODE(0x0051a410, nfs::frontend::EnableWidgetState);
NFS_BIND_CODE(0x0051a420, nfs::frontend::DisableWidgetState);
NFS_DIAGNOSTIC_CODE(0x0051a420, nfs::frontend::DisableWidgetState);
NFS_BIND_CODE(0x0051a430, nfs::frontend::CopyWidgetOrigin);
NFS_DIAGNOSTIC_CODE(0x0051a430, nfs::frontend::CopyWidgetOrigin);
NFS_BIND_CODE(0x0051a470, nfs::memory::DeleteOwnedStorage<0x0051a470, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051a400>>);
NFS_DIAGNOSTIC_CODE(0x0051a470, nfs::memory::DeleteOwnedStorage<0x0051a470, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051a400>>);
NFS_BIND_CODE(0x0051f110, nfs::frontend::RestoreWidgetBaseDispatch<0x0051f110>);
NFS_DIAGNOSTIC_CODE(0x0051f110, nfs::frontend::RestoreWidgetBaseDispatch<0x0051f110>);
NFS_BIND_CODE(0x0051f0f0, nfs::memory::DeleteOwnedStorage<0x0051f0f0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051f110>>);
NFS_DIAGNOSTIC_CODE(0x0051f0f0, nfs::memory::DeleteOwnedStorage<0x0051f0f0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051f110>>);
NFS_BIND_CODE(0x00528300, nfs::frontend::RestoreWidgetBaseDispatch<0x00528300>);
NFS_DIAGNOSTIC_CODE(0x00528300, nfs::frontend::RestoreWidgetBaseDispatch<0x00528300>);
NFS_BIND_CODE(0x005282e0, nfs::memory::DeleteOwnedStorage<0x005282e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528300>>);
NFS_DIAGNOSTIC_CODE(0x005282e0, nfs::memory::DeleteOwnedStorage<0x005282e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528300>>);
NFS_BIND_CODE(0x00528330, nfs::frontend::RestoreWidgetBaseDispatch<0x00528330>);
NFS_DIAGNOSTIC_CODE(0x00528330, nfs::frontend::RestoreWidgetBaseDispatch<0x00528330>);
NFS_BIND_CODE(0x00528310, nfs::memory::DeleteOwnedStorage<0x00528310, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528330>>);
NFS_DIAGNOSTIC_CODE(0x00528310, nfs::memory::DeleteOwnedStorage<0x00528310, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528330>>);
NFS_BIND_CODE(0x00528420, nfs::frontend::RestoreWidgetBaseDispatch<0x00528420>);
NFS_DIAGNOSTIC_CODE(0x00528420, nfs::frontend::RestoreWidgetBaseDispatch<0x00528420>);
NFS_BIND_CODE(0x00528400, nfs::memory::DeleteOwnedStorage<0x00528400, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528420>>);
NFS_DIAGNOSTIC_CODE(0x00528400, nfs::memory::DeleteOwnedStorage<0x00528400, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528420>>);
NFS_BIND_CODE(0x00528450, nfs::frontend::RestoreWidgetBaseDispatch<0x00528450>);
NFS_DIAGNOSTIC_CODE(0x00528450, nfs::frontend::RestoreWidgetBaseDispatch<0x00528450>);
NFS_BIND_CODE(0x00528430, nfs::memory::DeleteOwnedStorage<0x00528430, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528450>>);
NFS_DIAGNOSTIC_CODE(0x00528430, nfs::memory::DeleteOwnedStorage<0x00528430, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528450>>);
NFS_BIND_CODE(0x005284e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005284e0>);
NFS_DIAGNOSTIC_CODE(0x005284e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005284e0>);
NFS_BIND_CODE(0x005284c0, nfs::memory::DeleteOwnedStorage<0x005284c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005284e0>>);
NFS_DIAGNOSTIC_CODE(0x005284c0, nfs::memory::DeleteOwnedStorage<0x005284c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005284e0>>);
NFS_BIND_CODE(0x00528510, nfs::frontend::RestoreWidgetBaseDispatch<0x00528510>);
NFS_DIAGNOSTIC_CODE(0x00528510, nfs::frontend::RestoreWidgetBaseDispatch<0x00528510>);
NFS_BIND_CODE(0x005284f0, nfs::memory::DeleteOwnedStorage<0x005284f0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528510>>);
NFS_DIAGNOSTIC_CODE(0x005284f0, nfs::memory::DeleteOwnedStorage<0x005284f0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528510>>);
NFS_BIND_CODE(0x005285d0, nfs::frontend::RestoreWidgetBaseDispatch<0x005285d0>);
NFS_DIAGNOSTIC_CODE(0x005285d0, nfs::frontend::RestoreWidgetBaseDispatch<0x005285d0>);
NFS_BIND_CODE(0x005285b0, nfs::memory::DeleteOwnedStorage<0x005285b0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005285d0>>);
NFS_DIAGNOSTIC_CODE(0x005285b0, nfs::memory::DeleteOwnedStorage<0x005285b0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005285d0>>);
NFS_BIND_CODE(0x00528600, nfs::frontend::RestoreWidgetBaseDispatch<0x00528600>);
NFS_DIAGNOSTIC_CODE(0x00528600, nfs::frontend::RestoreWidgetBaseDispatch<0x00528600>);
NFS_BIND_CODE(0x005285e0, nfs::memory::DeleteOwnedStorage<0x005285e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528600>>);
NFS_DIAGNOSTIC_CODE(0x005285e0, nfs::memory::DeleteOwnedStorage<0x005285e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528600>>);
NFS_BIND_CODE(0x00528660, nfs::frontend::RestoreWidgetBaseDispatch<0x00528660>);
NFS_DIAGNOSTIC_CODE(0x00528660, nfs::frontend::RestoreWidgetBaseDispatch<0x00528660>);
NFS_BIND_CODE(0x00528640, nfs::memory::DeleteOwnedStorage<0x00528640, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528660>>);
NFS_DIAGNOSTIC_CODE(0x00528640, nfs::memory::DeleteOwnedStorage<0x00528640, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528660>>);
NFS_BIND_CODE(0x00528690, nfs::frontend::RestoreWidgetBaseDispatch<0x00528690>);
NFS_DIAGNOSTIC_CODE(0x00528690, nfs::frontend::RestoreWidgetBaseDispatch<0x00528690>);
NFS_BIND_CODE(0x00528670, nfs::memory::DeleteOwnedStorage<0x00528670, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528690>>);
NFS_DIAGNOSTIC_CODE(0x00528670, nfs::memory::DeleteOwnedStorage<0x00528670, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528690>>);
NFS_BIND_CODE(0x005286f0, nfs::frontend::RestoreWidgetBaseDispatch<0x005286f0>);
NFS_DIAGNOSTIC_CODE(0x005286f0, nfs::frontend::RestoreWidgetBaseDispatch<0x005286f0>);
NFS_BIND_CODE(0x005286d0, nfs::memory::DeleteOwnedStorage<0x005286d0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005286f0>>);
NFS_DIAGNOSTIC_CODE(0x005286d0, nfs::memory::DeleteOwnedStorage<0x005286d0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005286f0>>);
NFS_BIND_CODE(0x00528720, nfs::frontend::RestoreWidgetBaseDispatch<0x00528720>);
NFS_DIAGNOSTIC_CODE(0x00528720, nfs::frontend::RestoreWidgetBaseDispatch<0x00528720>);
NFS_BIND_CODE(0x00528700, nfs::memory::DeleteOwnedStorage<0x00528700, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528720>>);
NFS_DIAGNOSTIC_CODE(0x00528700, nfs::memory::DeleteOwnedStorage<0x00528700, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528720>>);
NFS_BIND_CODE(0x00528750, nfs::frontend::RestoreWidgetBaseDispatch<0x00528750>);
NFS_DIAGNOSTIC_CODE(0x00528750, nfs::frontend::RestoreWidgetBaseDispatch<0x00528750>);
NFS_BIND_CODE(0x00528730, nfs::memory::DeleteOwnedStorage<0x00528730, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528750>>);
NFS_DIAGNOSTIC_CODE(0x00528730, nfs::memory::DeleteOwnedStorage<0x00528730, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528750>>);
NFS_BIND_CODE(0x00528780, nfs::frontend::RestoreWidgetBaseDispatch<0x00528780>);
NFS_DIAGNOSTIC_CODE(0x00528780, nfs::frontend::RestoreWidgetBaseDispatch<0x00528780>);
NFS_BIND_CODE(0x00528760, nfs::memory::DeleteOwnedStorage<0x00528760, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528780>>);
NFS_DIAGNOSTIC_CODE(0x00528760, nfs::memory::DeleteOwnedStorage<0x00528760, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528780>>);
NFS_BIND_CODE(0x005287b0, nfs::frontend::RestoreWidgetBaseDispatch<0x005287b0>);
NFS_DIAGNOSTIC_CODE(0x005287b0, nfs::frontend::RestoreWidgetBaseDispatch<0x005287b0>);
NFS_BIND_CODE(0x00528790, nfs::memory::DeleteOwnedStorage<0x00528790, &nfs::frontend::RestoreWidgetBaseDispatch<0x005287b0>>);
NFS_DIAGNOSTIC_CODE(0x00528790, nfs::memory::DeleteOwnedStorage<0x00528790, &nfs::frontend::RestoreWidgetBaseDispatch<0x005287b0>>);
NFS_BIND_CODE(0x005287e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005287e0>);
NFS_DIAGNOSTIC_CODE(0x005287e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005287e0>);
NFS_BIND_CODE(0x005287c0, nfs::memory::DeleteOwnedStorage<0x005287c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005287e0>>);
NFS_DIAGNOSTIC_CODE(0x005287c0, nfs::memory::DeleteOwnedStorage<0x005287c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005287e0>>);
NFS_BIND_CODE(0x00528810, nfs::frontend::RestoreWidgetBaseDispatch<0x00528810>);
NFS_DIAGNOSTIC_CODE(0x00528810, nfs::frontend::RestoreWidgetBaseDispatch<0x00528810>);
NFS_BIND_CODE(0x005287f0, nfs::memory::DeleteOwnedStorage<0x005287f0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528810>>);
NFS_DIAGNOSTIC_CODE(0x005287f0, nfs::memory::DeleteOwnedStorage<0x005287f0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528810>>);
NFS_BIND_CODE(0x00528840, nfs::frontend::RestoreWidgetBaseDispatch<0x00528840>);
NFS_DIAGNOSTIC_CODE(0x00528840, nfs::frontend::RestoreWidgetBaseDispatch<0x00528840>);
NFS_BIND_CODE(0x00528820, nfs::memory::DeleteOwnedStorage<0x00528820, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528840>>);
NFS_DIAGNOSTIC_CODE(0x00528820, nfs::memory::DeleteOwnedStorage<0x00528820, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528840>>);
NFS_BIND_CODE(0x00528870, nfs::frontend::RestoreWidgetBaseDispatch<0x00528870>);
NFS_DIAGNOSTIC_CODE(0x00528870, nfs::frontend::RestoreWidgetBaseDispatch<0x00528870>);
NFS_BIND_CODE(0x00528850, nfs::memory::DeleteOwnedStorage<0x00528850, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528870>>);
NFS_DIAGNOSTIC_CODE(0x00528850, nfs::memory::DeleteOwnedStorage<0x00528850, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528870>>);
NFS_BIND_CODE(0x005288a0, nfs::frontend::RestoreWidgetBaseDispatch<0x005288a0>);
NFS_DIAGNOSTIC_CODE(0x005288a0, nfs::frontend::RestoreWidgetBaseDispatch<0x005288a0>);
NFS_BIND_CODE(0x00528880, nfs::memory::DeleteOwnedStorage<0x00528880, &nfs::frontend::RestoreWidgetBaseDispatch<0x005288a0>>);
NFS_DIAGNOSTIC_CODE(0x00528880, nfs::memory::DeleteOwnedStorage<0x00528880, &nfs::frontend::RestoreWidgetBaseDispatch<0x005288a0>>);
NFS_BIND_CODE(0x005288d0, nfs::frontend::RestoreWidgetBaseDispatch<0x005288d0>);
NFS_DIAGNOSTIC_CODE(0x005288d0, nfs::frontend::RestoreWidgetBaseDispatch<0x005288d0>);
NFS_BIND_CODE(0x005288b0, nfs::memory::DeleteOwnedStorage<0x005288b0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005288d0>>);
NFS_DIAGNOSTIC_CODE(0x005288b0, nfs::memory::DeleteOwnedStorage<0x005288b0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005288d0>>);
NFS_BIND_CODE(0x00528900, nfs::frontend::RestoreWidgetBaseDispatch<0x00528900>);
NFS_DIAGNOSTIC_CODE(0x00528900, nfs::frontend::RestoreWidgetBaseDispatch<0x00528900>);
NFS_BIND_CODE(0x005288e0, nfs::memory::DeleteOwnedStorage<0x005288e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528900>>);
NFS_DIAGNOSTIC_CODE(0x005288e0, nfs::memory::DeleteOwnedStorage<0x005288e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528900>>);
NFS_BIND_CODE(0x00528930, nfs::frontend::RestoreWidgetBaseDispatch<0x00528930>);
NFS_DIAGNOSTIC_CODE(0x00528930, nfs::frontend::RestoreWidgetBaseDispatch<0x00528930>);
NFS_BIND_CODE(0x00528910, nfs::memory::DeleteOwnedStorage<0x00528910, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528930>>);
NFS_DIAGNOSTIC_CODE(0x00528910, nfs::memory::DeleteOwnedStorage<0x00528910, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528930>>);
NFS_BIND_CODE(0x00528960, nfs::frontend::RestoreWidgetBaseDispatch<0x00528960>);
NFS_DIAGNOSTIC_CODE(0x00528960, nfs::frontend::RestoreWidgetBaseDispatch<0x00528960>);
NFS_BIND_CODE(0x00528940, nfs::memory::DeleteOwnedStorage<0x00528940, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528960>>);
NFS_DIAGNOSTIC_CODE(0x00528940, nfs::memory::DeleteOwnedStorage<0x00528940, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528960>>);
NFS_BIND_CODE(0x00528990, nfs::frontend::RestoreWidgetBaseDispatch<0x00528990>);
NFS_DIAGNOSTIC_CODE(0x00528990, nfs::frontend::RestoreWidgetBaseDispatch<0x00528990>);
NFS_BIND_CODE(0x00528970, nfs::memory::DeleteOwnedStorage<0x00528970, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528990>>);
NFS_DIAGNOSTIC_CODE(0x00528970, nfs::memory::DeleteOwnedStorage<0x00528970, &nfs::frontend::RestoreWidgetBaseDispatch<0x00528990>>);
NFS_BIND_CODE(0x00533780, nfs::frontend::RestoreWidgetBaseDispatch<0x00533780>);
NFS_DIAGNOSTIC_CODE(0x00533780, nfs::frontend::RestoreWidgetBaseDispatch<0x00533780>);
NFS_BIND_CODE(0x00533760, nfs::memory::DeleteOwnedStorage<0x00533760, &nfs::frontend::RestoreWidgetBaseDispatch<0x00533780>>);
NFS_DIAGNOSTIC_CODE(0x00533760, nfs::memory::DeleteOwnedStorage<0x00533760, &nfs::frontend::RestoreWidgetBaseDispatch<0x00533780>>);
NFS_BIND_CODE(0x00534200, nfs::frontend::RestoreWidgetBaseDispatch<0x00534200>);
NFS_DIAGNOSTIC_CODE(0x00534200, nfs::frontend::RestoreWidgetBaseDispatch<0x00534200>);
NFS_BIND_CODE(0x005341e0, nfs::memory::DeleteOwnedStorage<0x005341e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534200>>);
NFS_DIAGNOSTIC_CODE(0x005341e0, nfs::memory::DeleteOwnedStorage<0x005341e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534200>>);
NFS_BIND_CODE(0x00534500, nfs::frontend::RestoreWidgetBaseDispatch<0x00534500>);
NFS_DIAGNOSTIC_CODE(0x00534500, nfs::frontend::RestoreWidgetBaseDispatch<0x00534500>);
NFS_BIND_CODE(0x005344e0, nfs::memory::DeleteOwnedStorage<0x005344e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534500>>);
NFS_DIAGNOSTIC_CODE(0x005344e0, nfs::memory::DeleteOwnedStorage<0x005344e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534500>>);
NFS_BIND_CODE(0x00534530, nfs::frontend::RestoreWidgetBaseDispatch<0x00534530>);
NFS_DIAGNOSTIC_CODE(0x00534530, nfs::frontend::RestoreWidgetBaseDispatch<0x00534530>);
NFS_BIND_CODE(0x00534510, nfs::memory::DeleteOwnedStorage<0x00534510, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534530>>);
NFS_DIAGNOSTIC_CODE(0x00534510, nfs::memory::DeleteOwnedStorage<0x00534510, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534530>>);
NFS_BIND_CODE(0x00534bc0, nfs::frontend::RestoreWidgetBaseDispatch<0x00534bc0>);
NFS_DIAGNOSTIC_CODE(0x00534bc0, nfs::frontend::RestoreWidgetBaseDispatch<0x00534bc0>);
NFS_BIND_CODE(0x00534ba0, nfs::memory::DeleteOwnedStorage<0x00534ba0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534bc0>>);
NFS_DIAGNOSTIC_CODE(0x00534ba0, nfs::memory::DeleteOwnedStorage<0x00534ba0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534bc0>>);
NFS_BIND_CODE(0x00534ec0, nfs::frontend::RestoreWidgetBaseDispatch<0x00534ec0>);
NFS_DIAGNOSTIC_CODE(0x00534ec0, nfs::frontend::RestoreWidgetBaseDispatch<0x00534ec0>);
NFS_BIND_CODE(0x00534ea0, nfs::memory::DeleteOwnedStorage<0x00534ea0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534ec0>>);
NFS_DIAGNOSTIC_CODE(0x00534ea0, nfs::memory::DeleteOwnedStorage<0x00534ea0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534ec0>>);
NFS_BIND_CODE(0x00534ef0, nfs::frontend::RestoreWidgetBaseDispatch<0x00534ef0>);
NFS_DIAGNOSTIC_CODE(0x00534ef0, nfs::frontend::RestoreWidgetBaseDispatch<0x00534ef0>);
NFS_BIND_CODE(0x00534ed0, nfs::memory::DeleteOwnedStorage<0x00534ed0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534ef0>>);
NFS_DIAGNOSTIC_CODE(0x00534ed0, nfs::memory::DeleteOwnedStorage<0x00534ed0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534ef0>>);
NFS_BIND_CODE(0x00534f20, nfs::frontend::RestoreWidgetBaseDispatch<0x00534f20>);
NFS_DIAGNOSTIC_CODE(0x00534f20, nfs::frontend::RestoreWidgetBaseDispatch<0x00534f20>);
NFS_BIND_CODE(0x00534f00, nfs::memory::DeleteOwnedStorage<0x00534f00, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534f20>>);
NFS_DIAGNOSTIC_CODE(0x00534f00, nfs::memory::DeleteOwnedStorage<0x00534f00, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534f20>>);
NFS_BIND_CODE(0x00534f80, nfs::frontend::RestoreWidgetBaseDispatch<0x00534f80>);
NFS_DIAGNOSTIC_CODE(0x00534f80, nfs::frontend::RestoreWidgetBaseDispatch<0x00534f80>);
NFS_BIND_CODE(0x00534f60, nfs::memory::DeleteOwnedStorage<0x00534f60, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534f80>>);
NFS_DIAGNOSTIC_CODE(0x00534f60, nfs::memory::DeleteOwnedStorage<0x00534f60, &nfs::frontend::RestoreWidgetBaseDispatch<0x00534f80>>);
NFS_BIND_CODE(0x00535350, nfs::frontend::RestoreWidgetBaseDispatch<0x00535350>);
NFS_DIAGNOSTIC_CODE(0x00535350, nfs::frontend::RestoreWidgetBaseDispatch<0x00535350>);
NFS_BIND_CODE(0x00535330, nfs::memory::DeleteOwnedStorage<0x00535330, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535350>>);
NFS_DIAGNOSTIC_CODE(0x00535330, nfs::memory::DeleteOwnedStorage<0x00535330, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535350>>);
NFS_BIND_CODE(0x00535380, nfs::frontend::RestoreWidgetBaseDispatch<0x00535380>);
NFS_DIAGNOSTIC_CODE(0x00535380, nfs::frontend::RestoreWidgetBaseDispatch<0x00535380>);
NFS_BIND_CODE(0x00535360, nfs::memory::DeleteOwnedStorage<0x00535360, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535380>>);
NFS_DIAGNOSTIC_CODE(0x00535360, nfs::memory::DeleteOwnedStorage<0x00535360, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535380>>);
NFS_BIND_CODE(0x005353b0, nfs::frontend::RestoreWidgetBaseDispatch<0x005353b0>);
NFS_DIAGNOSTIC_CODE(0x005353b0, nfs::frontend::RestoreWidgetBaseDispatch<0x005353b0>);
NFS_BIND_CODE(0x00535390, nfs::memory::DeleteOwnedStorage<0x00535390, &nfs::frontend::RestoreWidgetBaseDispatch<0x005353b0>>);
NFS_DIAGNOSTIC_CODE(0x00535390, nfs::memory::DeleteOwnedStorage<0x00535390, &nfs::frontend::RestoreWidgetBaseDispatch<0x005353b0>>);
NFS_BIND_CODE(0x005353e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005353e0>);
NFS_DIAGNOSTIC_CODE(0x005353e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005353e0>);
NFS_BIND_CODE(0x005353c0, nfs::memory::DeleteOwnedStorage<0x005353c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005353e0>>);
NFS_DIAGNOSTIC_CODE(0x005353c0, nfs::memory::DeleteOwnedStorage<0x005353c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005353e0>>);
NFS_BIND_CODE(0x00535470, nfs::frontend::RestoreWidgetBaseDispatch<0x00535470>);
NFS_DIAGNOSTIC_CODE(0x00535470, nfs::frontend::RestoreWidgetBaseDispatch<0x00535470>);
NFS_BIND_CODE(0x00535450, nfs::memory::DeleteOwnedStorage<0x00535450, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535470>>);
NFS_DIAGNOSTIC_CODE(0x00535450, nfs::memory::DeleteOwnedStorage<0x00535450, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535470>>);
NFS_BIND_CODE(0x005354e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005354e0>);
NFS_DIAGNOSTIC_CODE(0x005354e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005354e0>);
NFS_BIND_CODE(0x005354c0, nfs::memory::DeleteOwnedStorage<0x005354c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005354e0>>);
NFS_DIAGNOSTIC_CODE(0x005354c0, nfs::memory::DeleteOwnedStorage<0x005354c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005354e0>>);
NFS_BIND_CODE(0x00535510, nfs::frontend::RestoreWidgetBaseDispatch<0x00535510>);
NFS_DIAGNOSTIC_CODE(0x00535510, nfs::frontend::RestoreWidgetBaseDispatch<0x00535510>);
NFS_BIND_CODE(0x005354f0, nfs::memory::DeleteOwnedStorage<0x005354f0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535510>>);
NFS_DIAGNOSTIC_CODE(0x005354f0, nfs::memory::DeleteOwnedStorage<0x005354f0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535510>>);
NFS_BIND_CODE(0x00535600, nfs::frontend::RestoreWidgetBaseDispatch<0x00535600>);
NFS_DIAGNOSTIC_CODE(0x00535600, nfs::frontend::RestoreWidgetBaseDispatch<0x00535600>);
NFS_BIND_CODE(0x005355e0, nfs::memory::DeleteOwnedStorage<0x005355e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535600>>);
NFS_DIAGNOSTIC_CODE(0x005355e0, nfs::memory::DeleteOwnedStorage<0x005355e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00535600>>);
NFS_BIND_CODE(0x00537630, nfs::frontend::RestoreWidgetBaseDispatch<0x00537630>);
NFS_DIAGNOSTIC_CODE(0x00537630, nfs::frontend::RestoreWidgetBaseDispatch<0x00537630>);
NFS_BIND_CODE(0x00537610, nfs::memory::DeleteOwnedStorage<0x00537610, &nfs::frontend::RestoreWidgetBaseDispatch<0x00537630>>);
NFS_DIAGNOSTIC_CODE(0x00537610, nfs::memory::DeleteOwnedStorage<0x00537610, &nfs::frontend::RestoreWidgetBaseDispatch<0x00537630>>);
NFS_BIND_CODE(0x0053dce0, nfs::frontend::RestoreWidgetBaseDispatch<0x0053dce0>);
NFS_DIAGNOSTIC_CODE(0x0053dce0, nfs::frontend::RestoreWidgetBaseDispatch<0x0053dce0>);
NFS_BIND_CODE(0x0053dcc0, nfs::memory::DeleteOwnedStorage<0x0053dcc0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0053dce0>>);
NFS_DIAGNOSTIC_CODE(0x0053dcc0, nfs::memory::DeleteOwnedStorage<0x0053dcc0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0053dce0>>);
NFS_BIND_CODE(0x0053dd10, nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd10>);
NFS_DIAGNOSTIC_CODE(0x0053dd10, nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd10>);
NFS_BIND_CODE(0x0053dcf0, nfs::memory::DeleteOwnedStorage<0x0053dcf0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd10>>);
NFS_DIAGNOSTIC_CODE(0x0053dcf0, nfs::memory::DeleteOwnedStorage<0x0053dcf0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd10>>);
NFS_BIND_CODE(0x0053dd40, nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd40>);
NFS_DIAGNOSTIC_CODE(0x0053dd40, nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd40>);
NFS_BIND_CODE(0x0053dd20, nfs::memory::DeleteOwnedStorage<0x0053dd20, &nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd40>>);
NFS_DIAGNOSTIC_CODE(0x0053dd20, nfs::memory::DeleteOwnedStorage<0x0053dd20, &nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd40>>);
NFS_BIND_CODE(0x0053dd70, nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd70>);
NFS_DIAGNOSTIC_CODE(0x0053dd70, nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd70>);
NFS_BIND_CODE(0x0053dd50, nfs::memory::DeleteOwnedStorage<0x0053dd50, &nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd70>>);
NFS_DIAGNOSTIC_CODE(0x0053dd50, nfs::memory::DeleteOwnedStorage<0x0053dd50, &nfs::frontend::RestoreWidgetBaseDispatch<0x0053dd70>>);
NFS_BIND_CODE(0x0051a490, nfs::frontend::RestoreWidgetBaseDispatch<0x0051a490>);
NFS_DIAGNOSTIC_CODE(0x0051a490, nfs::frontend::RestoreWidgetBaseDispatch<0x0051a490>);
NFS_BIND_CODE(0x00589130, nfs::memory::DeleteOwnedStorage<0x00589130, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051a490>>);
NFS_DIAGNOSTIC_CODE(0x00589130, nfs::memory::DeleteOwnedStorage<0x00589130, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051a490>>);
NFS_BIND_CODE(0x005894b0, nfs::frontend::RestoreWidgetBaseDispatch<0x005894b0>);
NFS_DIAGNOSTIC_CODE(0x005894b0, nfs::frontend::RestoreWidgetBaseDispatch<0x005894b0>);
NFS_BIND_CODE(0x00589490, nfs::memory::DeleteOwnedStorage<0x00589490, &nfs::frontend::RestoreWidgetBaseDispatch<0x005894b0>>);
NFS_DIAGNOSTIC_CODE(0x00589490, nfs::memory::DeleteOwnedStorage<0x00589490, &nfs::frontend::RestoreWidgetBaseDispatch<0x005894b0>>);
NFS_BIND_CODE(0x0051a4d0, nfs::frontend::RestoreWidgetBaseDispatch<0x0051a4d0>);
NFS_DIAGNOSTIC_CODE(0x0051a4d0, nfs::frontend::RestoreWidgetBaseDispatch<0x0051a4d0>);
NFS_BIND_CODE(0x005896d0, nfs::memory::DeleteOwnedStorage<0x005896d0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051a4d0>>);
NFS_DIAGNOSTIC_CODE(0x005896d0, nfs::memory::DeleteOwnedStorage<0x005896d0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051a4d0>>);
NFS_BIND_CODE(0x0051a4e0, nfs::frontend::RestoreWidgetBaseDispatch<0x0051a4e0>);
NFS_DIAGNOSTIC_CODE(0x0051a4e0, nfs::frontend::RestoreWidgetBaseDispatch<0x0051a4e0>);
NFS_BIND_CODE(0x00589750, nfs::memory::DeleteOwnedStorage<0x00589750, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051a4e0>>);
NFS_DIAGNOSTIC_CODE(0x00589750, nfs::memory::DeleteOwnedStorage<0x00589750, &nfs::frontend::RestoreWidgetBaseDispatch<0x0051a4e0>>);
NFS_BIND_CODE(0x0057add0, nfs::frontend::RestoreWidgetBaseDispatch<0x0057add0>);
NFS_DIAGNOSTIC_CODE(0x0057add0, nfs::frontend::RestoreWidgetBaseDispatch<0x0057add0>);
NFS_BIND_CODE(0x0058e0a0, nfs::memory::DeleteOwnedStorage<0x0058e0a0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0057add0>>);
NFS_DIAGNOSTIC_CODE(0x0058e0a0, nfs::memory::DeleteOwnedStorage<0x0058e0a0, &nfs::frontend::RestoreWidgetBaseDispatch<0x0057add0>>);
NFS_BIND_CODE(0x00594fc0, nfs::frontend::RestoreWidgetBaseDispatch<0x00594fc0>);
NFS_DIAGNOSTIC_CODE(0x00594fc0, nfs::frontend::RestoreWidgetBaseDispatch<0x00594fc0>);
NFS_BIND_CODE(0x00594fa0, nfs::memory::DeleteOwnedStorage<0x00594fa0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00594fc0>>);
NFS_DIAGNOSTIC_CODE(0x00594fa0, nfs::memory::DeleteOwnedStorage<0x00594fa0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00594fc0>>);
NFS_BIND_CODE(0x005950e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005950e0>);
NFS_DIAGNOSTIC_CODE(0x005950e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005950e0>);
NFS_BIND_CODE(0x005950c0, nfs::memory::DeleteOwnedStorage<0x005950c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005950e0>>);
NFS_DIAGNOSTIC_CODE(0x005950c0, nfs::memory::DeleteOwnedStorage<0x005950c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005950e0>>);
NFS_BIND_CODE(0x005951d0, nfs::frontend::RestoreWidgetBaseDispatch<0x005951d0>);
NFS_DIAGNOSTIC_CODE(0x005951d0, nfs::frontend::RestoreWidgetBaseDispatch<0x005951d0>);
NFS_BIND_CODE(0x005951b0, nfs::memory::DeleteOwnedStorage<0x005951b0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005951d0>>);
NFS_DIAGNOSTIC_CODE(0x005951b0, nfs::memory::DeleteOwnedStorage<0x005951b0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005951d0>>);
NFS_BIND_CODE(0x0057ade0, nfs::frontend::RestoreWidgetBaseDispatch<0x0057ade0>);
NFS_DIAGNOSTIC_CODE(0x0057ade0, nfs::frontend::RestoreWidgetBaseDispatch<0x0057ade0>);
NFS_BIND_CODE(0x00595250, nfs::memory::DeleteOwnedStorage<0x00595250, &nfs::frontend::RestoreWidgetBaseDispatch<0x0057ade0>>);
NFS_DIAGNOSTIC_CODE(0x00595250, nfs::memory::DeleteOwnedStorage<0x00595250, &nfs::frontend::RestoreWidgetBaseDispatch<0x0057ade0>>);
NFS_BIND_CODE(0x005953b0, nfs::frontend::RestoreWidgetBaseDispatch<0x005953b0>);
NFS_DIAGNOSTIC_CODE(0x005953b0, nfs::frontend::RestoreWidgetBaseDispatch<0x005953b0>);
NFS_BIND_CODE(0x00595390, nfs::memory::DeleteOwnedStorage<0x00595390, &nfs::frontend::RestoreWidgetBaseDispatch<0x005953b0>>);
NFS_DIAGNOSTIC_CODE(0x00595390, nfs::memory::DeleteOwnedStorage<0x00595390, &nfs::frontend::RestoreWidgetBaseDispatch<0x005953b0>>);
NFS_BIND_CODE(0x00595500, nfs::frontend::RestoreWidgetBaseDispatch<0x00595500>);
NFS_DIAGNOSTIC_CODE(0x00595500, nfs::frontend::RestoreWidgetBaseDispatch<0x00595500>);
NFS_BIND_CODE(0x005954e0, nfs::memory::DeleteOwnedStorage<0x005954e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00595500>>);
NFS_DIAGNOSTIC_CODE(0x005954e0, nfs::memory::DeleteOwnedStorage<0x005954e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x00595500>>);
NFS_BIND_CODE(0x00595660, nfs::frontend::RestoreWidgetBaseDispatch<0x00595660>);
NFS_DIAGNOSTIC_CODE(0x00595660, nfs::frontend::RestoreWidgetBaseDispatch<0x00595660>);
NFS_BIND_CODE(0x00595640, nfs::memory::DeleteOwnedStorage<0x00595640, &nfs::frontend::RestoreWidgetBaseDispatch<0x00595660>>);
NFS_DIAGNOSTIC_CODE(0x00595640, nfs::memory::DeleteOwnedStorage<0x00595640, &nfs::frontend::RestoreWidgetBaseDispatch<0x00595660>>);
NFS_BIND_CODE(0x005956e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005956e0>);
NFS_DIAGNOSTIC_CODE(0x005956e0, nfs::frontend::RestoreWidgetBaseDispatch<0x005956e0>);
NFS_BIND_CODE(0x005956c0, nfs::memory::DeleteOwnedStorage<0x005956c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005956e0>>);
NFS_DIAGNOSTIC_CODE(0x005956c0, nfs::memory::DeleteOwnedStorage<0x005956c0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005956e0>>);
NFS_BIND_CODE(0x005958d0, nfs::frontend::RestoreWidgetBaseDispatch<0x005958d0>);
NFS_DIAGNOSTIC_CODE(0x005958d0, nfs::frontend::RestoreWidgetBaseDispatch<0x005958d0>);
NFS_BIND_CODE(0x005958b0, nfs::memory::DeleteOwnedStorage<0x005958b0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005958d0>>);
NFS_DIAGNOSTIC_CODE(0x005958b0, nfs::memory::DeleteOwnedStorage<0x005958b0, &nfs::frontend::RestoreWidgetBaseDispatch<0x005958d0>>);
NFS_BIND_CODE(0x00595a30, nfs::frontend::RestoreWidgetBaseDispatch<0x00595a30>);
NFS_DIAGNOSTIC_CODE(0x00595a30, nfs::frontend::RestoreWidgetBaseDispatch<0x00595a30>);
NFS_BIND_CODE(0x00595a10, nfs::memory::DeleteOwnedStorage<0x00595a10, &nfs::frontend::RestoreWidgetBaseDispatch<0x00595a30>>);
NFS_DIAGNOSTIC_CODE(0x00595a10, nfs::memory::DeleteOwnedStorage<0x00595a10, &nfs::frontend::RestoreWidgetBaseDispatch<0x00595a30>>);
NFS_BIND_CODE(0x007b4a00, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a00>);
NFS_DIAGNOSTIC_CODE(0x007b4a00, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a00>);
NFS_BIND_CODE(0x007b49e0, nfs::memory::DeleteOwnedStorage<0x007b49e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a00>>);
NFS_DIAGNOSTIC_CODE(0x007b49e0, nfs::memory::DeleteOwnedStorage<0x007b49e0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a00>>);
NFS_BIND_CODE(0x007b4a30, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a30>);
NFS_DIAGNOSTIC_CODE(0x007b4a30, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a30>);
NFS_BIND_CODE(0x007b4a10, nfs::memory::DeleteOwnedStorage<0x007b4a10, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a30>>);
NFS_DIAGNOSTIC_CODE(0x007b4a10, nfs::memory::DeleteOwnedStorage<0x007b4a10, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a30>>);
NFS_BIND_CODE(0x007b4a60, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a60>);
NFS_DIAGNOSTIC_CODE(0x007b4a60, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a60>);
NFS_BIND_CODE(0x007b4a40, nfs::memory::DeleteOwnedStorage<0x007b4a40, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a60>>);
NFS_DIAGNOSTIC_CODE(0x007b4a40, nfs::memory::DeleteOwnedStorage<0x007b4a40, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a60>>);
NFS_BIND_CODE(0x007b4a90, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a90>);
NFS_DIAGNOSTIC_CODE(0x007b4a90, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a90>);
NFS_BIND_CODE(0x007b4a70, nfs::memory::DeleteOwnedStorage<0x007b4a70, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a90>>);
NFS_DIAGNOSTIC_CODE(0x007b4a70, nfs::memory::DeleteOwnedStorage<0x007b4a70, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4a90>>);
NFS_BIND_CODE(0x007b4ac0, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4ac0>);
NFS_DIAGNOSTIC_CODE(0x007b4ac0, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4ac0>);
NFS_BIND_CODE(0x007b4aa0, nfs::memory::DeleteOwnedStorage<0x007b4aa0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4ac0>>);
NFS_DIAGNOSTIC_CODE(0x007b4aa0, nfs::memory::DeleteOwnedStorage<0x007b4aa0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4ac0>>);
NFS_BIND_CODE(0x007b4af0, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4af0>);
NFS_DIAGNOSTIC_CODE(0x007b4af0, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4af0>);
NFS_BIND_CODE(0x007b4ad0, nfs::memory::DeleteOwnedStorage<0x007b4ad0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4af0>>);
NFS_DIAGNOSTIC_CODE(0x007b4ad0, nfs::memory::DeleteOwnedStorage<0x007b4ad0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4af0>>);
NFS_BIND_CODE(0x007b4b20, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b20>);
NFS_DIAGNOSTIC_CODE(0x007b4b20, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b20>);
NFS_BIND_CODE(0x007b4b00, nfs::memory::DeleteOwnedStorage<0x007b4b00, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b20>>);
NFS_DIAGNOSTIC_CODE(0x007b4b00, nfs::memory::DeleteOwnedStorage<0x007b4b00, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b20>>);
NFS_BIND_CODE(0x007b4b50, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b50>);
NFS_DIAGNOSTIC_CODE(0x007b4b50, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b50>);
NFS_BIND_CODE(0x007b4b30, nfs::memory::DeleteOwnedStorage<0x007b4b30, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b50>>);
NFS_DIAGNOSTIC_CODE(0x007b4b30, nfs::memory::DeleteOwnedStorage<0x007b4b30, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b50>>);
NFS_BIND_CODE(0x007b4b80, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b80>);
NFS_DIAGNOSTIC_CODE(0x007b4b80, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b80>);
NFS_BIND_CODE(0x007b4b60, nfs::memory::DeleteOwnedStorage<0x007b4b60, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b80>>);
NFS_DIAGNOSTIC_CODE(0x007b4b60, nfs::memory::DeleteOwnedStorage<0x007b4b60, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4b80>>);
NFS_BIND_CODE(0x007b4bb0, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4bb0>);
NFS_DIAGNOSTIC_CODE(0x007b4bb0, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4bb0>);
NFS_BIND_CODE(0x007b4b90, nfs::memory::DeleteOwnedStorage<0x007b4b90, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4bb0>>);
NFS_DIAGNOSTIC_CODE(0x007b4b90, nfs::memory::DeleteOwnedStorage<0x007b4b90, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4bb0>>);
NFS_BIND_CODE(0x007b4be0, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4be0>);
NFS_DIAGNOSTIC_CODE(0x007b4be0, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4be0>);
NFS_BIND_CODE(0x007b4bc0, nfs::memory::DeleteOwnedStorage<0x007b4bc0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4be0>>);
NFS_DIAGNOSTIC_CODE(0x007b4bc0, nfs::memory::DeleteOwnedStorage<0x007b4bc0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4be0>>);
NFS_BIND_CODE(0x007b4c10, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4c10>);
NFS_DIAGNOSTIC_CODE(0x007b4c10, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4c10>);
NFS_BIND_CODE(0x007b4bf0, nfs::memory::DeleteOwnedStorage<0x007b4bf0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4c10>>);
NFS_DIAGNOSTIC_CODE(0x007b4bf0, nfs::memory::DeleteOwnedStorage<0x007b4bf0, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4c10>>);
NFS_BIND_CODE(0x007b4c40, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4c40>);
NFS_DIAGNOSTIC_CODE(0x007b4c40, nfs::frontend::RestoreWidgetBaseDispatch<0x007b4c40>);
NFS_BIND_CODE(0x007b4c20, nfs::memory::DeleteOwnedStorage<0x007b4c20, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4c40>>);
NFS_DIAGNOSTIC_CODE(0x007b4c20, nfs::memory::DeleteOwnedStorage<0x007b4c20, &nfs::frontend::RestoreWidgetBaseDispatch<0x007b4c40>>);
