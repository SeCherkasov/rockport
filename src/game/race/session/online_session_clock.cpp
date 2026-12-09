#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/field.h"
#include "core/original.h"
#include "game/frontend/online/onlineracer.h"
#include "game/race/racers/racerslot.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time { unsigned NFS_THISCALL TicksSinceEpoch(void*); long double TickerDifference_45ce70(unsigned, unsigned); }
namespace nfs::net {
namespace {
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
int TruncateToInt(long double value) { return static_cast<int>(static_cast<long long>(value)); }
}

unsigned OnlineManager::Elapsed() {
    return nfs::time::TicksSinceEpoch(nullptr) - this->clockEpoch;
}

void OnlineManager::SetClockOffset(const volatile unsigned& stamp) {
    const unsigned now = nfs::time::TicksSinceEpoch(nullptr);
    this->clockOffset = stamp - now;
}

unsigned OnlineManager::ClockNow() {
    return nfs::time::TicksSinceEpoch(nullptr) + this->clockOffset;
}

void OnlineManager::StartClock(const ClockStartArguments& arguments) {
    if (this->clockRunning != 0 &&
        !(__builtin_bit_cast(float, arguments.limitBits) < this->clockLimit)) {
        return;
    }

    // These words remain borrowed from the original four stack cells.
    const unsigned first = arguments.first;
    const unsigned limit = arguments.limitBits;
    this->hasEntries = 0;
    this->field_112 = 0;
    const unsigned lead = arguments.leadBits;
    this->countdownStamp = first;
    const unsigned tag = arguments.tag;
    using RawWord = unsigned __attribute__((may_alias));
    *reinterpret_cast<volatile RawWord*>(&this->countdownSeconds) = lead;
    *reinterpret_cast<volatile RawWord*>(&this->clockLimit) = limit;
    this->clockTag = tag;

    const unsigned started = nfs::time::TicksSinceEpoch(nullptr);
    const int shift =
        TruncateToInt(static_cast<long double>(__builtin_bit_cast(float, arguments.leadBits)) * Constant(NFS_AT_INT(earlySharedFloatNegativeThousand)));
    this->clockEpoch = started - static_cast<unsigned>(shift);

    const unsigned checked = nfs::time::TicksSinceEpoch(nullptr);
    const unsigned span = checked - this->clockEpoch;
    const unsigned again = nfs::time::TicksSinceEpoch(nullptr);
    this->clockOffset = span - again;
    this->clockRunning = 1;
}

long double OnlineManager::Remaining(unsigned now) {
    if (this->clockRunning == 0) {
        return Constant(NFS_AT_INT(earlySharedFloatTwo));
    }
    // Nothing is stored between the call and the `ret`: 0x0045CE70 leaves its
    // answer in st(0) (`fmul ds:0x90dd40; ret`), 0x00735A08 multiplies it
    // there, 0x00735A11 subtracts it from the limit with `fsubr`, and the
    // answer goes back at the register's full width. Every narrowing on this
    // path -- the call's answer, the product, the difference -- is one the
    // original does not do.
    const long double difference =
        ::nfs::Named<long double(unsigned, unsigned)>(&::nfs::time::TickerDifference_45ce70)(
            this->countdownStamp, now);
    const long double elapsed = difference * Constant(NFS_AT_INT(earlySharedFloat0p001));
    return this->countdownSeconds - elapsed;
}

long double OnlineManager::HourPhase() {
    const unsigned tag = this->clockTag;
    const unsigned ticks = nfs::time::TicksSinceEpoch(nullptr);
    const unsigned seconds = tag % 0xe10u;
    const unsigned since =
        ticks + seconds * 0x3e8u - this->clockEpoch;
    const unsigned wrapped = since % 0x36ee80u;

    const long double phase =
        static_cast<long double>(wrapped) * Constant(NFS_AT_INT(millisecondHourPhaseScale));
    if (phase < Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
        return phase;
    }
    return Constant(NFS_AT_INT(earlySharedFloatTwo)) - phase;
}

}  // namespace nfs::net
