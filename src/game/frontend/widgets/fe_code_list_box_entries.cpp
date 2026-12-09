#include "game/frontend/widgets/fe_code_list_box.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include <bit>

namespace nfs::frontend {
unsigned NFS_THISCALL FECodeListBox_Initialize(void* self, unsigned columns,
                                             unsigned rows) {
    return static_cast<FECodeListBox*>(self)->Resize(columns, rows);
}

void NFS_THISCALL SetTextPool_5b42d0(void* self, unsigned slots, unsigned width) {
    static_cast<FECodeListBox*>(self)->SetTextPool(slots, width);
}

template <unsigned Limit, unsigned Count, unsigned Half, unsigned Result>
void NFS_THISCALL WrapCoordinate(void* self, unsigned period) {
    if constexpr (Limit == 0x7c && Count == 0x6c && Half == 0x60 && Result == 0x74) {
        static_cast<FECodeListBox*>(self)->SetColumnCount(period);
    } else {
        static_assert(Limit == 0x80 && Count == 0x70 && Half == 0x64 && Result == 0x78);
        static_cast<FECodeListBox*>(self)->SetRowCount(period);
    }
}

void NFS_THISCALL SetGridPosition_5b4130(void* self, int column, int row) {
    static_cast<FECodeListBox*>(self)->SetPosition(column, row);
}

void NFS_THISCALL Select_5b41f0(void* self, unsigned index) {
    static_cast<FECodeListBox*>(self)->SelectColumn(index);
}

void NFS_THISCALL Centre_5b4490(void* self) {
    static_cast<FECodeListBox*>(self)->CenterPosition();
}

void NFS_THISCALL VisitWindow_5add30(void* self) {
    static_cast<FECodeListBox*>(self)->VisitWindow();
}

unsigned char NFS_THISCALL CheckClamp_5b4510(void* self, int base, int far, int near,
    int upper, int margin) {
    return static_cast<FECodeListBox*>(self)->CheckClamp(base, far, near, upper, margin);
}

bool NFS_THISCALL AdvanceRingCursors_5ae140(void* self, int delta, int* first, int* second,
    int modulus, unsigned room) {
    return static_cast<FECodeListBox*>(self)->AdvanceRingCursors(delta, first, second,
        modulus, room);
}

bool NFS_THISCALL SlideGridWindow_5b45b0(void* self, int delta, int* first, int* second,
    int modulus, unsigned room, unsigned char sideways) {
    return static_cast<FECodeListBox*>(self)->SlideWindow(delta, first, second, modulus,
        room, sideways);
}

void NFS_THISCALL Configure_5b9c80(void* self, int column, int row) {
    static_cast<FECodeListBox*>(self)->MoveWindow(column, row);
}

void NFS_THISCALL SetRegionPair_5b4e70(void* self, unsigned column, unsigned row,
    const void* pair, unsigned columns, unsigned rows) {
    static_cast<FECodeListBox*>(self)->SetRegionPair(column, row, pair, columns, rows);
}

void NFS_THISCALL SetRegionTriple_5b4f90(void* self, unsigned column, unsigned row,
    unsigned first, unsigned second, unsigned third, unsigned columns, unsigned rows) {
    static_cast<FECodeListBox*>(self)->SetRegionTriple(column, row, first, second, third,
        columns, rows);
}

void NFS_THISCALL SetRegionState_5b51e0(void* self, unsigned column, unsigned row,
    int state, unsigned columns, unsigned rows) {
    static_cast<FECodeListBox*>(self)->SetRegionState(column, row, state, columns, rows);
}

template <unsigned Field>
void NFS_THISCALL SetRegionWord(void* self, unsigned column, unsigned row,
                                unsigned value, unsigned columns, unsigned rows) {
    if constexpr (Field == 0) {
        static_cast<FECodeListBox*>(self)->SetRegionWord(column, row, value, columns, rows);
    } else {
        static_assert(Field == 0x1c);
        static_cast<FECodeListBox*>(self)->SetRegionWord1C(column, row, value, columns, rows);
    }
}

void NFS_THISCALL SetFlags_5adcc0(void* self, unsigned bits, bool set) {
    static_cast<FECodeListBox*>(self)->SetFlags(bits, set);
}

int NFS_THISCALL Matches_5adeb0(void* self, int column, int row) {
    return static_cast<FECodeListBox*>(self)->MatchesSelection(column, row) ? 1 : 0;
}

void NFS_THISCALL Advance_5adf20(void* self, float step) {
    static_cast<FECodeListBox*>(self)->AdvancePulse(std::bit_cast<unsigned>(step));
}

void* NFS_THISCALL Take_5adfa0(void* self) {
    return static_cast<FECodeListBox*>(self)->TakeTextSlot();
}

void NFS_THISCALL Give_5adfc0(void* self, void* slot) {
    static_cast<FECodeListBox*>(self)->ReturnTextSlot(
        static_cast<unsigned short*>(slot));
}

int Wrap_5adfe0(int value, int span, int offset, int modulus) {
    return FECodeListBox::MapAxis(value, span, offset, modulus);
}

int NFS_THISCALL Wrap_5ae030Body(void* self, int value) {
    return static_cast<FECodeListBox*>(self)->MapColumn(value);
}

int NFS_THISCALL Wrap_5ae080Body(void* self, int value) {
    return static_cast<FECodeListBox*>(self)->MapRow(value);
}

NFS_KEEP_ECX_THISCALL_R(1, int, Wrap_5ae030, (void*, int), Wrap_5ae030Body)
NFS_KEEP_ECX_THISCALL_R(1, int, Wrap_5ae080, (void*, int), Wrap_5ae080Body)

int NFS_THISCALL StepAndFlag_5ae0d0(void* self, int step, int value,
                                 int modulus, unsigned sign, unsigned always) {
    return static_cast<FECodeListBox*>(self)->StepAndFlag(
        step, value, modulus, sign, always);
}

int NFS_THISCALL Clamp_5ae2a0(void* self, unsigned index, unsigned count,
                           unsigned span) {
    return static_cast<FECodeListBox*>(self)->ClampSelection(index, count, span);
}

void NFS_THISCALL SetState_5ae2f0(void* self, void* cell, int state) {
    static_cast<FECodeListBox*>(self)->SetCellState(
        static_cast<FECodeListBox::Cell*>(cell), state);
}

void NFS_THISCALL SetAllStates_5ae360(void* self, int state, unsigned first,
                                   unsigned second, unsigned third) {
    static_cast<FECodeListBox*>(self)->SetAllCellStatesAndWords(
        state, first, second, third);
}

void NFS_THISCALL SetAllStates_5ae440(void* self, int state) {
    static_cast<FECodeListBox*>(self)->SetAllCellStates(state);
}

template <unsigned Field>
void NFS_THISCALL FillCells(void* self, void* value) {
    if constexpr (Field == 0) {
        static_cast<FECodeListBox*>(self)->FillCellWord(
            reinterpret_cast<unsigned>(value));
    } else {
        static_assert(Field == 0x1c);
        static_cast<FECodeListBox*>(self)->FillCellWord1C(
            reinterpret_cast<unsigned>(value));
    }
}

void NFS_THISCALL FillCells_5ae550(void* self, void* pair) {
    static_cast<FECodeListBox*>(self)->FillCellPair(pair);
}

void NFS_THISCALL Select_5b4260(void* self, unsigned index) {
    static_cast<FECodeListBox*>(self)->SelectRow(index);
}

bool NFS_THISCALL Sample_5b9b30(void* self, int column, int row,
                             float* bounds, unsigned* record) {
    return static_cast<FECodeListBox*>(self)->SampleCell(
        column, row, bounds, reinterpret_cast<FECodeListBox::Cell*>(record));
}
}  // namespace nfs::frontend


NFS_BIND_CODE(0x005b98f0, nfs::frontend::FECodeListBox_Initialize);
NFS_DIAGNOSTIC_CODE(0x005b98f0, nfs::frontend::FECodeListBox_Initialize);

NFS_BIND_CODE(0x005b42d0, nfs::frontend::SetTextPool_5b42d0);
NFS_DIAGNOSTIC_CODE(0x005b42d0, nfs::frontend::SetTextPool_5b42d0);

NFS_BIND_CODE(0x005b4080, nfs::frontend::WrapCoordinate<0x7c, 0x6c, 0x60, 0x74>);
NFS_DIAGNOSTIC_CODE(0x005b4080, nfs::frontend::WrapCoordinate<0x7c, 0x6c, 0x60, 0x74>);

NFS_BIND_CODE(0x005b40d0, nfs::frontend::WrapCoordinate<0x80, 0x70, 0x64, 0x78>);
NFS_DIAGNOSTIC_CODE(0x005b40d0, nfs::frontend::WrapCoordinate<0x80, 0x70, 0x64, 0x78>);

NFS_BIND_CODE(0x005b4130, nfs::frontend::SetGridPosition_5b4130);
NFS_DIAGNOSTIC_CODE(0x005b4130, nfs::frontend::SetGridPosition_5b4130);

NFS_BIND_CODE(0x005b41f0, nfs::frontend::Select_5b41f0);
NFS_DIAGNOSTIC_CODE(0x005b41f0, nfs::frontend::Select_5b41f0);

NFS_BIND_CODE(0x005b4490, nfs::frontend::Centre_5b4490);
NFS_DIAGNOSTIC_CODE(0x005b4490, nfs::frontend::Centre_5b4490);

NFS_BIND_CODE(0x005add30, nfs::frontend::VisitWindow_5add30);
NFS_DIAGNOSTIC_CODE(0x005add30, nfs::frontend::VisitWindow_5add30);

NFS_BIND_CODE(0x005b4510, nfs::frontend::CheckClamp_5b4510);
NFS_DIAGNOSTIC_CODE(0x005b4510, nfs::frontend::CheckClamp_5b4510);

NFS_BIND_CODE(0x005ae140, nfs::frontend::AdvanceRingCursors_5ae140);
NFS_DIAGNOSTIC_CODE(0x005ae140, nfs::frontend::AdvanceRingCursors_5ae140);

NFS_BIND_CODE(0x005b45b0, nfs::frontend::SlideGridWindow_5b45b0);
NFS_DIAGNOSTIC_CODE(0x005b45b0, nfs::frontend::SlideGridWindow_5b45b0);

NFS_BIND_CODE(0x005b9c80, nfs::frontend::Configure_5b9c80);
NFS_DIAGNOSTIC_CODE(0x005b9c80, nfs::frontend::Configure_5b9c80);

NFS_BIND_CODE(0x005b4d50, nfs::frontend::SetRegionWord<0x0>);
NFS_DIAGNOSTIC_CODE(0x005b4d50, nfs::frontend::SetRegionWord<0x0>);

NFS_BIND_CODE(0x005b50c0, nfs::frontend::SetRegionWord<0x1c>);
NFS_DIAGNOSTIC_CODE(0x005b50c0, nfs::frontend::SetRegionWord<0x1c>);

NFS_BIND_CODE(0x005b4e70, nfs::frontend::SetRegionPair_5b4e70);
NFS_DIAGNOSTIC_CODE(0x005b4e70, nfs::frontend::SetRegionPair_5b4e70);

NFS_BIND_CODE(0x005b4f90, nfs::frontend::SetRegionTriple_5b4f90);
NFS_DIAGNOSTIC_CODE(0x005b4f90, nfs::frontend::SetRegionTriple_5b4f90);

NFS_BIND_CODE(0x005b51e0, nfs::frontend::SetRegionState_5b51e0);
NFS_DIAGNOSTIC_CODE(0x005b51e0, nfs::frontend::SetRegionState_5b51e0);

namespace nfs::shape2 {
template <unsigned Stride, unsigned Base, unsigned Shift>
void* NFS_THISCALL GridSlot(void* self, unsigned column, unsigned row);

template <>
void* NFS_THISCALL GridSlot<0x60u, 0x8cu, 0x4u>(
    void* self, unsigned column, unsigned row) {
    return static_cast<frontend::FECodeListBox*>(self)->RawCell(column, row);
}
}  // namespace nfs::shape2

namespace nfs::shape10 {
template <unsigned FirstTarget, unsigned Row, unsigned SecondTarget,
          unsigned Table>
void* NFS_THISCALL RecordAt(void* self, unsigned column, unsigned row) {
    static_assert(FirstTarget == 0x5ae080u && Row == 0x60u &&
                  SecondTarget == 0x5ae030u && Table == 0x8cu);
    return static_cast<frontend::FECodeListBox*>(self)->MappedCell(column, row);
}
}  // namespace nfs::shape10

NFS_BIND_CODE(0x005adcc0, nfs::frontend::SetFlags_5adcc0);
NFS_DIAGNOSTIC_CODE(0x005adcc0, nfs::frontend::SetFlags_5adcc0);

NFS_BIND_CODE(0x005adcf0, nfs::frontend::FECodeListBox::SelectionColorWords);
NFS_DIAGNOSTIC_CODE(0x005adcf0, nfs::frontend::FECodeListBox::SelectionColorWords);

NFS_BIND_CODE(0x005add00, nfs::shape2::GridSlot<0x60u, 0x8cu, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x005add00, nfs::shape2::GridSlot<0x60u, 0x8cu, 0x4u>);

NFS_BIND_CODE(0x005add20, nfs::frontend::FECodeListBox::ReadSink);
NFS_DIAGNOSTIC_CODE(0x005add20, nfs::frontend::FECodeListBox::ReadSink);

NFS_BIND_CODE(0x005adeb0, nfs::frontend::Matches_5adeb0);
NFS_DIAGNOSTIC_CODE(0x005adeb0, nfs::frontend::Matches_5adeb0);

NFS_BIND_CODE(0x005adf20, nfs::frontend::Advance_5adf20);
NFS_DIAGNOSTIC_CODE(0x005adf20, nfs::frontend::Advance_5adf20);

NFS_BIND_CODE(0x005adfa0, nfs::frontend::Take_5adfa0);
NFS_DIAGNOSTIC_CODE(0x005adfa0, nfs::frontend::Take_5adfa0);

NFS_BIND_CODE(0x005adfc0, nfs::frontend::Give_5adfc0);
NFS_DIAGNOSTIC_CODE(0x005adfc0, nfs::frontend::Give_5adfc0);

NFS_BIND_CODE(0x005adfe0, nfs::frontend::Wrap_5adfe0);
NFS_DIAGNOSTIC_CODE(0x005adfe0, nfs::frontend::Wrap_5adfe0);

NFS_BIND_CODE(0x005ae030, nfs::frontend::Wrap_5ae030);
NFS_DIAGNOSTIC_CODE(0x005ae030, nfs::frontend::Wrap_5ae030);

NFS_BIND_CODE(0x005ae080, nfs::frontend::Wrap_5ae080);
NFS_DIAGNOSTIC_CODE(0x005ae080, nfs::frontend::Wrap_5ae080);

NFS_BIND_CODE(0x005ae0d0, nfs::frontend::StepAndFlag_5ae0d0);
NFS_DIAGNOSTIC_CODE(0x005ae0d0, nfs::frontend::StepAndFlag_5ae0d0);

NFS_BIND_CODE(0x005ae2a0, nfs::frontend::Clamp_5ae2a0);
NFS_DIAGNOSTIC_CODE(0x005ae2a0, nfs::frontend::Clamp_5ae2a0);

NFS_BIND_CODE(0x005ae2f0, nfs::frontend::SetState_5ae2f0);
NFS_DIAGNOSTIC_CODE(0x005ae2f0, nfs::frontend::SetState_5ae2f0);

NFS_BIND_CODE(0x005ae360, nfs::frontend::SetAllStates_5ae360);
NFS_DIAGNOSTIC_CODE(0x005ae360, nfs::frontend::SetAllStates_5ae360);

NFS_BIND_CODE(0x005ae440, nfs::frontend::SetAllStates_5ae440);
NFS_DIAGNOSTIC_CODE(0x005ae440, nfs::frontend::SetAllStates_5ae440);

NFS_BIND_CODE(0x005ae500, nfs::frontend::FillCells<0x0>);
NFS_DIAGNOSTIC_CODE(0x005ae500, nfs::frontend::FillCells<0x0>);

NFS_BIND_CODE(0x005ae550, nfs::frontend::FillCells_5ae550);
NFS_DIAGNOSTIC_CODE(0x005ae550, nfs::frontend::FillCells_5ae550);

NFS_BIND_CODE(0x005ae5b0, nfs::frontend::FillCells<0x1c>);
NFS_DIAGNOSTIC_CODE(0x005ae5b0, nfs::frontend::FillCells<0x1c>);

NFS_BIND_CODE(0x005b4050, nfs::shape10::RecordAt<0x5ae080u, 0x60u, 0x5ae030u, 0x8cu>);
NFS_DIAGNOSTIC_CODE(0x005b4050, nfs::shape10::RecordAt<0x5ae080u, 0x60u, 0x5ae030u, 0x8cu>);

NFS_BIND_CODE(0x005b4260, nfs::frontend::Select_5b4260);
NFS_DIAGNOSTIC_CODE(0x005b4260, nfs::frontend::Select_5b4260);

NFS_BIND_CODE(0x005b98c0, nfs::shape10::RecordAt<0x5ae080u, 0x60u, 0x5ae030u, 0x8cu>);
NFS_DIAGNOSTIC_CODE(0x005b98c0, nfs::shape10::RecordAt<0x5ae080u, 0x60u, 0x5ae030u, 0x8cu>);

NFS_BIND_CODE(0x005b9b30, nfs::frontend::Sample_5b9b30);
NFS_DIAGNOSTIC_CODE(0x005b9b30, nfs::frontend::Sample_5b9b30);
