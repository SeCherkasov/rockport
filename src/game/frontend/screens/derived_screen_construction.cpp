#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/screens/web_offer_screen.h"

#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

BaseScreen* __attribute__((force_align_arg_pointer, noinline))
BaseScreen::InitializeDerived(void* setup, unsigned derivedTable) {
    Initialize(setup);
    static_cast<volatile BaseScreen*>(this)->table = derivedTable;
    return this;
}

WebOfferScreen* __attribute__((force_align_arg_pointer, noinline))
WebOfferScreen::InitializeDerived(void* setup, unsigned derivedTable) {
    // Preserve the existing native setup-cell and cleanup boundary.
    Initialize(this, setup);
    static_cast<volatile WebOfferScreen*>(this)->base.table = derivedTable;
    return this;
}

namespace {

BaseScreen* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
InitializeDerivedBaseScreen(BaseScreen* screen, void* setup) {
    return screen->InitializeDerived(setup, NFS_AT(rdata_0089B230, 0x58));
}

WebOfferScreen* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
InitializeDerivedWebOfferScreen(WebOfferScreen* screen, void* setup) {
    return screen->InitializeDerived(setup, NFS_AT(rdata_0089B230, 0x70));
}

BaseScreen* NFS_THISCALL
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
InitializeDerivedBaseScreenWithAlternateTable(BaseScreen* screen, void* setup) {
    return screen->InitializeDerived(setup, NFS_AT(rdata_008A0ECC, 0xc));
}

}  // namespace

namespace {

__attribute__((naked, noipa, no_icf))
unsigned NFS_THISCALL DestroyDerivedBaseScreen(BaseScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089B230, 0x58)),
            [base] "i"(&BaseScreen::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
BaseScreen* NFS_THISCALL DeleteDerivedBaseScreen(BaseScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyDerivedBaseScreen, &memory::runtime::Release);
}

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyDerivedWebOfferScreen(WebOfferScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089B230, 0x70)),
            [base] "i"(&WebOfferScreen::Destroy) : "memory");
}

__attribute__((naked, noipa, no_icf))
WebOfferScreen* NFS_THISCALL DeleteDerivedWebOfferScreen(WebOfferScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyDerivedWebOfferScreen, &memory::runtime::Release);
}

__attribute__((naked, noipa, no_icf))
unsigned NFS_THISCALL DestroyDerivedBaseScreenWithAlternateTable(BaseScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A0ECC, 0xc)),
            [base] "i"(&BaseScreen::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
BaseScreen* NFS_THISCALL DeleteDerivedBaseScreenWithAlternateTable(BaseScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyDerivedBaseScreenWithAlternateTable, &memory::runtime::Release);
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00512610, nfs::frontend::InitializeDerivedBaseScreen);
NFS_DIAGNOSTIC_CODE(0x00512610, nfs::frontend::InitializeDerivedBaseScreen);
NFS_BIND_CODE(0x00512A40, nfs::frontend::InitializeDerivedWebOfferScreen);
NFS_DIAGNOSTIC_CODE(0x00512A40, nfs::frontend::InitializeDerivedWebOfferScreen);
NFS_BIND_CODE(0x0058D300, nfs::frontend::InitializeDerivedBaseScreenWithAlternateTable);
NFS_DIAGNOSTIC_CODE(0x0058D300, nfs::frontend::InitializeDerivedBaseScreenWithAlternateTable);

NFS_BIND_CODE(0x00512630, nfs::frontend::DestroyDerivedBaseScreen);
NFS_DIAGNOSTIC_CODE(0x00512630, nfs::frontend::DestroyDerivedBaseScreen);
NFS_BIND_CODE(0x00520240, nfs::frontend::DeleteDerivedBaseScreen);
NFS_DIAGNOSTIC_CODE(0x00520240, nfs::frontend::DeleteDerivedBaseScreen);
NFS_BIND_CODE(0x00512a80, nfs::frontend::DestroyDerivedWebOfferScreen);
NFS_DIAGNOSTIC_CODE(0x00512a80, nfs::frontend::DestroyDerivedWebOfferScreen);
NFS_BIND_CODE(0x00512a60, nfs::frontend::DeleteDerivedWebOfferScreen);
NFS_DIAGNOSTIC_CODE(0x00512a60, nfs::frontend::DeleteDerivedWebOfferScreen);
NFS_BIND_CODE(0x0057d420, nfs::frontend::DestroyDerivedBaseScreenWithAlternateTable);
NFS_DIAGNOSTIC_CODE(0x0057d420, nfs::frontend::DestroyDerivedBaseScreenWithAlternateTable);
NFS_BIND_CODE(0x0058d320, nfs::frontend::DeleteDerivedBaseScreenWithAlternateTable);
NFS_DIAGNOSTIC_CODE(0x0058d320, nfs::frontend::DeleteDerivedBaseScreenWithAlternateTable);
