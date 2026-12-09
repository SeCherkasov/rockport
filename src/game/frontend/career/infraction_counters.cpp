#include "game/frontend/career/infraction_counters.h"
#include "core/field.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {

// WORD access keeps the ordered, possibly overlapping additions of the old body.
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// Keep the original four DWORD clears before the bit-ordered WORD increments.
void FEInfractionsData::ClearCounters() {
    ::nfs::StoreWord<unsigned>(this, 0x0, 0);
    ::nfs::StoreWord<unsigned>(this, 0x4, 0);
    ::nfs::StoreWord<unsigned>(this, 0x8, 0);
    ::nfs::StoreWord<unsigned>(this, 0xc, 0);
}

void FEInfractionsData::ApplyMaskBits(unsigned char flags) {
    if ((flags & 0x08) != 0) {
        ++field_6;
    }
    if ((flags & 0x20) != 0) {
        ++field_a;
    }
    if ((flags & 0x10) != 0) {
        ++field_8;
    }
    if ((flags & 0x80) != 0) {
        ++field_e;
    }
    if ((flags & 0x02) != 0) {
        ++field_2;
    }
    if ((flags & 0x04) != 0) {
        ++field_4;
    }
    if ((flags & 0x40) != 0) {
        ++field_c;
    }
    if ((flags & 0x01) != 0) {
        ++field_0;
    }
}

__attribute__((force_align_arg_pointer))
void* NFS_THISCALL FEInfractionsData::SetFromMask(
    FEInfractionsData* self, unsigned char flags) {
    self->ClearCounters();
    self->ApplyMaskBits(flags);
    return self;
}

// Sum in the original high-to-low order, widening every unsigned WORD.
unsigned NFS_THISCALL FEInfractionsData::Total(const FEInfractionsData* self) {
    unsigned sum = At<unsigned short>(self, 0xe);
    sum += At<unsigned short>(self, 0xc);
    sum += At<unsigned short>(self, 0xa);
    sum += At<unsigned short>(self, 0x8);
    sum += At<unsigned short>(self, 0x6);
    sum += At<unsigned short>(self, 0x4);
    sum += At<unsigned short>(self, 0x2);
    sum += At<unsigned short>(self, 0x0);
    return sum;
}

// Keep each WORD read/add/store before the next pair; source may overlap self.
void NFS_THISCALL FEInfractionsData::AddCounters(
    FEInfractionsData* self, const FEInfractionsData* source) {
    At<unsigned short>(self, 0x0) += At<unsigned short>(source, 0x0);
    At<unsigned short>(self, 0x2) += At<unsigned short>(source, 0x2);
    At<unsigned short>(self, 0x4) += At<unsigned short>(source, 0x4);
    At<unsigned short>(self, 0x6) += At<unsigned short>(source, 0x6);
    At<unsigned short>(self, 0x8) += At<unsigned short>(source, 0x8);
    At<unsigned short>(self, 0xa) += At<unsigned short>(source, 0xa);
    At<unsigned short>(self, 0xc) += At<unsigned short>(source, 0xc);
    At<unsigned short>(self, 0xe) += At<unsigned short>(source, 0xe);
}

// Only a single standing bit selects a counter; every other mask returns zero.
unsigned short NFS_THISCALL FEInfractionsData::CounterForMask(
    const FEInfractionsData* self, unsigned mask) {
    switch (mask) {
        case 0x01:
            return At<unsigned short>(self, 0x0);
        case 0x02:
            return At<unsigned short>(self, 0x2);
        case 0x04:
            return At<unsigned short>(self, 0x4);
        case 0x08:
            return At<unsigned short>(self, 0x6);
        case 0x10:
            return At<unsigned short>(self, 0x8);
        case 0x20:
            return At<unsigned short>(self, 0xa);
        case 0x40:
            return At<unsigned short>(self, 0xc);
        case 0x80:
            return At<unsigned short>(self, 0xe);
        default:
            return 0;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056f410, nfs::frontend::FEInfractionsData::SetFromMask);
NFS_DIAGNOSTIC_CODE(0x0056f410, nfs::frontend::FEInfractionsData::SetFromMask);

NFS_BIND_CODE(0x0056f480, nfs::frontend::FEInfractionsData::Total);
NFS_DIAGNOSTIC_CODE(0x0056f480, nfs::frontend::FEInfractionsData::Total);

NFS_BIND_CODE(0x0056f4c0, nfs::frontend::FEInfractionsData::AddCounters);
NFS_DIAGNOSTIC_CODE(0x0056f4c0, nfs::frontend::FEInfractionsData::AddCounters);

NFS_BIND_CODE(0x0056f510, nfs::frontend::FEInfractionsData::CounterForMask);
NFS_DIAGNOSTIC_CODE(0x0056f510, nfs::frontend::FEInfractionsData::CounterForMask);
