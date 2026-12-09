#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/garage/paint_selection_detail.h"
#include "game/frontend/garage/car_render_record_index.h"

namespace nfs::frontend {
unsigned PaintSelectionScreen::PaletteMessage(unsigned category) {
    switch (category) {
    case 0x501: return 0x301dedd3u;
    case 0x502: return 0x48e6ca49u;
    case 0x505: return 0x8a7697d6u;
    case 0x506: return 0xb1f9b0c9u;
    case 0x601: return 0x7d212cfau;
    case 0x602: return 0x7d212cfbu;
    case 0x603: return 0x7d212cfcu;
    case 0x604: return 0x7d212cfdu;
    case 0x605: return 0x7d212cfeu;
    case 0x606: return 0x7d212cffu;
    default: return 0;
    }
}
void PaintSelectionScreen::PublishPaintCounters() {
    SetTagged_515bb0(FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Package(this)), 0x091c4a50u, FEObjectKind::Image),0x5bc);
    SetTagged_515bb0(FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(Package(this)), 0x2d145be3u, FEObjectKind::Image),0x682);
}
void PaintSelectionScreen::CompareNamedPalette(void* part) {
    const unsigned own=ReadAttribute(part,0xebb03e66u);
    const unsigned name=str::Hash(reinterpret_cast<const char*>(NFS_AT(nameFieldToken)));
    const unsigned named=ReadAttribute(part,name);
    View(this)->namedPalette=own==named ? 1 : 0;
}
unsigned PaintSelectionScreen::ReadCurrentPalette(unsigned slot) {
    void* const holder=CodeAt<void* NFS_THISCALL(void*,unsigned)>(0x007aec00u)(Menu(),slot);
    void* part=nullptr;
    if (holder!=nullptr) part=At<void*>(At<void*>(holder,0xc),0xc);
    if (part==nullptr) {
        void* const table=reinterpret_cast<unsigned char*>(At<void*>(Profile(),0x10))+0x414;
        const unsigned carIndex=At<unsigned char>(Car(),0x10);
        void* const record=CodeAt<void* NFS_THISCALL(void*,unsigned)>(0x0056f100u)(table,carIndex);
        const unsigned resolved=FindCarRenderRecordIndex(Car());
        part=CodeAt<void* NFS_THISCALL(void*,unsigned,unsigned)>(0x0056f250u)(record,resolved,slot);
    }
    if (part==nullptr) return 0;
    CompareNamedPalette(part);
    return ReadAttribute(part,0xebb03e66u);
}
void PaintSelectionScreen::RefreshSelection() {
    const unsigned slot=sweep51::Slot_7a7030(this);
    PublishPaintCounters();
    // The observed word at +0x15C carries this page's message.
    At<unsigned>(&parts,0x15c)=PaletteMessage(View(this)->parts.category);
    const unsigned own=ReadCurrentPalette(slot);
    const int pending=Global<int>(NFS_AT(data_00905E38));
    if (pending!=-1) {
        View(this)->namedPalette=pending!=0 ? 1 : 0;
        Global<int>(NFS_AT(data_00905E38))=-1;
    }
    BuildPaintRows(own);
    RefreshSlot(this);
}
} // namespace nfs::frontend
