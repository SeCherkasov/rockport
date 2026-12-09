#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/race/session/transfer_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/net/link/reporting_runtime.h"
#include "core/field.h"
#include "core/original.h"
#include "game/frontend/online/onlineracer.h"
#include "game/race/racers/racerslot.h"
#include "core/original_data/shared/objects.h"
#include "game/race/original_data/objects.h"

namespace nfs::net {
unsigned AnyPending_78eba0();
void Publish_7a1010();
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}

bool OnlineManager::ReadyForTransfer() {
    if (At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x141) == 0 &&
        NFS_OBJ(bss_00926064) == 0) {
        return false;
    }
    return this->transferThresholdReached == 0;
}

unsigned OnlineManager::HasPendingWork() {
    if (this->pendingWork != 0) {
        return 1;
    }
    if ((nfs::net::AnyPending_78eba0() & 0xff) != 0) {
        return 1;
    }
    return 0;
}

unsigned OnlineManager::ReadyToLeave() {
    const int kind = this->sessionKind;
    if (kind != 6) {
        return kind == 0 ? 1u : 0u;
    }

    void* const other = this->preferredParticipant;
    const int mode = static_cast<::nfs::frontend::OnlineRacer*>(other)->field_1144;
    if (mode != 4 && mode != 6 && mode != 0 && mode != 5) {
        return 1;
    }
    if (static_cast<::nfs::frontend::OnlineRacer*>(other)->field_1144 == 6) {
        return 1;
    }

    const unsigned stamp = this->readyStamp;
    if (stamp == 0 || stamp == 0x7fffffff) {
        return 0;
    }
    const long double age =
        static_cast<long double>(
            static_cast<int>(Global<unsigned>(NFS_AT(publishedWorldClockTicks)) - stamp)) *
        Constant(NFS_AT_INT(sharedQuarterMillisecond));
    return age > Constant(NFS_AT_INT(sharedFloat3)) ? 1u : 0u;
}

void OnlineManager::MarkKindFive() {
    if (this->sessionKind == 5) {
        this->kindFiveMarked = 1;
    }
}

unsigned OnlineManager::SetHasEntries(unsigned char ask) {
    unsigned answer = 0;
    if (ask != 0) {
        void* const holder = ReportingRuntime::Global();
        if (static_cast<int>(ReportingRuntime::PeerCount(holder)) > 0) {
            answer = 1;
        }
    }
    this->hasEntries = static_cast<unsigned char>(answer);
    return answer;
}

long double OnlineManager::TrackTransfer(const volatile float& value) {
    if (this->pendingWork == 0 &&
        (nfs::net::AnyPending_78eba0() & 0xff) == 0) {
        return value;
    }

    if (At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x141) != 0) {
        if (value > Constant(NFS_AT_INT(rdata_008B4748))) {
            const unsigned count = NFS_OBJ(bss_009B36E0);
            long double answer = value;
            // Native loads the reply before publishing the threshold flag.
            __asm__ volatile("" : "+t"(answer) : : "memory");
            this->transferThresholdReached = 1;
            const unsigned stamp = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
            NFS_OBJ(bss_009B36E0) = count + 1u;
            Global<unsigned>(NFS_AT(onlineSessionTransferTime)) = stamp;
            return answer;
        }
        this->transferThresholdReached = 0;
        NFS_OBJ(bss_009B36E0) = 0;
    }
    Global<unsigned>(NFS_AT(onlineSessionTransferTime)) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    return value;
}

void OnlineManager::ResetTransferState() {
    if (this->sessionKind != 3) {
        return;
    }
    this->field_6c = 0;
    __asm__ volatile("" ::: "memory");
    this->field_70 = 0;
    __asm__ volatile("" ::: "memory");
    this->field_74 = 0;
    __asm__ volatile("" ::: "memory");
    this->field_cc = 0;
    __asm__ volatile("" ::: "memory");
    this->field_c8 = 0;
    __asm__ volatile("" ::: "memory");
    this->readyStamp = 0;
    __asm__ volatile("" ::: "memory");
    this->transferThresholdReached = 0;
    __asm__ volatile("" ::: "memory");
    Global<unsigned>(NFS_AT(onlineSessionTransferTime)) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    __asm__ volatile("" ::: "memory");
    this->field_7c = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    __asm__ volatile("" ::: "memory");
    if ((nfs::net::AnyPending_78eba0() & 0xff) != 0) {
        ::nfs::Named<void()>(&::nfs::net::Publish_7a1010)();
    }
}

}  // namespace nfs::net
