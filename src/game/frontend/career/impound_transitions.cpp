#include "game/frontend/legacy/feimpounddata.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void NFS_THISCALL FEImpoundData::Initialize(FEImpoundData* self) {
    self->field_0 = 3;
    self->field_1 = 0;
    self->field_2 = 0;
    self->field_3 = 0;
    self->field_4 = 0;
    self->field_6 = 0;
    self->field_5 = 0;
}

// Room left below the limit at 0x008F4314, and nothing in progress at +0x02.
// The counter is widened without sign and the limit is read as signed.
bool NFS_THISCALL FEImpoundData::CanAdvance(FEImpoundData* self) {
    if (static_cast<int>(self->field_0) >=
        *reinterpret_cast<const int*>(NFS_AT(data_008F4314))) {
        return false;
    }
    return self->field_2 == 0;
}

// The step that spends it, clamped to the same limit. The clamp stores the
// low byte of the limit dword, which is what the original writes.
void NFS_THISCALL FEImpoundData::Advance(FEImpoundData* self) {
    const unsigned char next =
        static_cast<unsigned char>(self->field_0 + 1);
    self->field_0 = next;
    const int limit = *reinterpret_cast<const int*>(NFS_AT(data_008F4314));
    if (static_cast<int>(next) > limit) {
        self->field_0 = static_cast<unsigned char>(limit);
    }
}


// The new state goes to +0x02 and the old +0x00 is remembered at +0x01. The
// read of +0x00 happens before either store, which is the only ordering that
// matters here.
void NFS_THISCALL FEImpoundData::Enter(FEImpoundData* self, unsigned char state) {
    const unsigned char previous = self->field_0;
    self->field_2 = state;
    self->field_1 = previous;
    self->field_3 = 5;
}

// Bytes +0x01..+0x03 cleared, +0x00 left alone. 0x0056F660 is the same
// function byte for byte, four bytes of padding away.
void NFS_THISCALL FEImpoundData::ClearTransition(FEImpoundData* self) {
    self->field_1 = 0;
    self->field_2 = 0;
    self->field_3 = 0;
}

// One step of a countdown: while +0x02 holds a state, the timer at +0x03
// walks down to zero and then the state becomes 4. The answer is true only on
// the step that makes that change, and state 4 never reports it again.
bool NFS_THISCALL FEImpoundData::StepTransition(FEImpoundData* self) {
    const unsigned char state = self->field_2;
    if (state == 0) {
        return false;
    }
    const unsigned char timer = self->field_3;
    if (timer != 0) {
        self->field_3 = static_cast<unsigned char>(timer - 1);
    }
    if (self->field_3 != 0) {
        return false;
    }
    if (state == 4) {
        return false;
    }
    self->field_2 = 4;
    return true;
}

// Increment the signed counter at +0x01, clear +0x04, and say whether the
// counter has caught up with the unsigned limit at +0x00. The widths are the
// point: the counter is sign-extended and the limit is not.
bool NFS_THISCALL FEImpoundData::NotifyBusted(FEImpoundData* self) {
    const signed char next = static_cast<signed char>(self->field_1 + 1);
    self->field_1 = next;
    self->field_4 = 0;
    return static_cast<int>(next) >= static_cast<int>(self->field_0);
}

// 0x0056F670 with an idle branch in front of it. While +0x02 is zero the
// phase at +0x04 counts 0,1,2 and every third step takes one off the signed
// counter at +0x01, which is floored at zero; that path always answers false,
// because the state it would have to check is the zero that brought it here.
bool NFS_THISCALL FEImpoundData::NotifyEvade(FEImpoundData* self) {
    const unsigned char state = self->field_2;
    if (state == 0) {
        const signed char phase =
            static_cast<signed char>(self->field_4 + 1);
        self->field_4 = phase;
        if (phase > 2) {
            --self->field_1;
            self->field_4 = 0;
        }
        if (self->field_1 < 0) {
            self->field_1 = 0;
        }
        return false;
    }
    const unsigned char timer = self->field_3;
    if (timer != 0) {
        self->field_3 = static_cast<unsigned char>(timer - 1);
    }
    if (self->field_3 != 0) {
        return false;
    }
    if (state == 4) {
        return false;
    }
    self->field_2 = 4;
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056f630, nfs::frontend::FEImpoundData::Enter);
NFS_DIAGNOSTIC_CODE(0x0056f630, nfs::frontend::FEImpoundData::Enter);
NFS_BIND_CODE(0x0056f650, nfs::frontend::FEImpoundData::ClearTransition);
NFS_DIAGNOSTIC_CODE(0x0056f650, nfs::frontend::FEImpoundData::ClearTransition);
NFS_BIND_CODE(0x0056f660, nfs::frontend::FEImpoundData::ClearTransition);
NFS_DIAGNOSTIC_CODE(0x0056f660, nfs::frontend::FEImpoundData::ClearTransition);
NFS_BIND_CODE(0x0056f670, nfs::frontend::FEImpoundData::StepTransition);
NFS_DIAGNOSTIC_CODE(0x0056f670, nfs::frontend::FEImpoundData::StepTransition);
NFS_BIND_CODE(0x0056f6a0, nfs::frontend::FEImpoundData::NotifyBusted);
NFS_DIAGNOSTIC_CODE(0x0056f6a0, nfs::frontend::FEImpoundData::NotifyBusted);
NFS_BIND_CODE(0x0056f6c0, nfs::frontend::FEImpoundData::NotifyEvade);
NFS_DIAGNOSTIC_CODE(0x0056f6c0, nfs::frontend::FEImpoundData::NotifyEvade);

NFS_BIND_CODE(0x0056f610, nfs::frontend::FEImpoundData::Initialize);
NFS_DIAGNOSTIC_CODE(0x0056f610, nfs::frontend::FEImpoundData::Initialize);

NFS_BIND_CODE(0x0056f710, nfs::frontend::FEImpoundData::CanAdvance);
NFS_DIAGNOSTIC_CODE(0x0056f710, nfs::frontend::FEImpoundData::CanAdvance);

NFS_BIND_CODE(0x0056f730, nfs::frontend::FEImpoundData::Advance);
NFS_DIAGNOSTIC_CODE(0x0056f730, nfs::frontend::FEImpoundData::Advance);
