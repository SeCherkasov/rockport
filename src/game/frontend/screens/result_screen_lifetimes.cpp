#include "game/frontend/screens/pursuit_summary_screen.h"
#include "game/frontend/screens/career_event_result_screen.h"
#include "game/frontend/screens/dday_time_lapse_screen.h"

#include "game/frontend/screens/base_screen.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

unsigned PursuitSummaryScreen::Destroy() {
    static_cast<volatile PursuitSummaryScreen*>(this)->base.table = NFS_AT(rdata_008A0ECC, 0x18);
    return base.Destroy();
}

PursuitSummaryScreen* PursuitSummaryScreen::Release(const volatile unsigned char& flags) {
    Destroy();
    if ((flags & 1u) != 0) memory::runtime::Release(this);
    return this;
}

unsigned NFS_THISCALL PursuitSummaryScreen::DestroyStorage(PursuitSummaryScreen* self) {
    return self->Destroy();
}

PursuitSummaryScreen* NFS_THISCALL PursuitSummaryScreen::DeleteStorage(PursuitSummaryScreen* self, unsigned flags) {
    // Borrow the actual incoming byte; do not snapshot it before Destroy.
    return self->Release(*reinterpret_cast<const volatile unsigned char*>(&flags));
}

unsigned CareerEventResultScreen::Destroy() {
    static_cast<volatile CareerEventResultScreen*>(this)->base.table = NFS_AT(rdata_008A0EFC, 0x10);
    return base.Destroy();
}

CareerEventResultScreen* CareerEventResultScreen::Release(const volatile unsigned char& flags) {
    Destroy();
    if ((flags & 1u) != 0) memory::runtime::Release(this);
    return this;
}

unsigned NFS_THISCALL CareerEventResultScreen::DestroyStorage(CareerEventResultScreen* self) {
    return self->Destroy();
}

CareerEventResultScreen* NFS_THISCALL CareerEventResultScreen::DeleteStorage(CareerEventResultScreen* self, unsigned flags) {
    // Borrow the actual incoming byte; do not snapshot it before Destroy.
    return self->Release(*reinterpret_cast<const volatile unsigned char*>(&flags));
}

unsigned DdayTimeLapseScreen::Destroy() {
    static_cast<volatile DdayTimeLapseScreen*>(this)->base.table = NFS_AT(rdata_008A179C, 0x14);
    return base.Destroy();
}

DdayTimeLapseScreen* DdayTimeLapseScreen::Release(const volatile unsigned char& flags) {
    Destroy();
    if ((flags & 1u) != 0) memory::runtime::Release(this);
    return this;
}

unsigned NFS_THISCALL DdayTimeLapseScreen::DestroyStorage(DdayTimeLapseScreen* self) {
    return self->Destroy();
}

DdayTimeLapseScreen* NFS_THISCALL DdayTimeLapseScreen::DeleteStorage(DdayTimeLapseScreen* self, unsigned flags) {
    // Borrow the actual incoming byte; do not snapshot it before Destroy.
    return self->Release(*reinterpret_cast<const volatile unsigned char*>(&flags));
}

} // namespace nfs::frontend

NFS_BIND_CODE(0x0057d430, nfs::frontend::PursuitSummaryScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0057d430, nfs::frontend::PursuitSummaryScreen::DestroyStorage);
NFS_BIND_CODE(0x0058d5a0, nfs::frontend::PursuitSummaryScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0058d5a0, nfs::frontend::PursuitSummaryScreen::DeleteStorage);
NFS_BIND_CODE(0x0057d740, nfs::frontend::CareerEventResultScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0057d740, nfs::frontend::CareerEventResultScreen::DestroyStorage);
NFS_BIND_CODE(0x0058e500, nfs::frontend::CareerEventResultScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0058e500, nfs::frontend::CareerEventResultScreen::DeleteStorage);
NFS_BIND_CODE(0x0058e8e0, nfs::frontend::DdayTimeLapseScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0058e8e0, nfs::frontend::DdayTimeLapseScreen::DestroyStorage);
NFS_BIND_CODE(0x0058e8c0, nfs::frontend::DdayTimeLapseScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0058e8c0, nfs::frontend::DdayTimeLapseScreen::DeleteStorage);
