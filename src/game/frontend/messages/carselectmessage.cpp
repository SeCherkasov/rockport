#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/postpursuitinfractionsscreen.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SelectAttachedByKey_515e90(const char*, const void*);
void* PostLocalisedText_598a60(void*, void*, void*, void*, void*, unsigned, ...);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void NFS_THISCALL FECareerRecord_ServeAllIncractions(void*);
void NFS_THISCALL FECareerRecord_WaiveIncractions(void*, unsigned char);
}

namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> T Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* Word(unsigned word) { return reinterpret_cast<void*>(word); }
void Log(const char* package, unsigned second, unsigned reason) {
    PostLocalisedText_598a60(const_cast<char*>(package), Word(NFS_AT(sharedZeroSentinel)),
                            Word(1), Word(0x417b2601u), Word(second), reason);
}
void Announce(const char* package, unsigned key) {
    SelectChildByKey_524920(package, Word(key), Word(0x163c76u), 1);
}
}

struct PostPursuitInfractionsScreen::MessageRoute {
    unsigned open;
    void* receiver;
};

void NFS_THISCALL PostPursuitInfractionsScreen::Notify(
    PostPursuitInfractionsScreen*, unsigned, void*, unsigned, unsigned) {
    // Preserve all four original words for the native OpenScreen tail packet.
    asm volatile("lea 4(%%esp),%%eax\n\tsub $8,%%esp\n\tmov %%esp,%%edx\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tcmpl $0,(%%esp)\n\tje 1f\n\t"
                 "mov 4(%%esp),%%ecx\n\tlea 8(%%esp),%%esp\n\tjmp %P1\n"
                 "1:\tlea 8(%%esp),%%esp\n\tret $16"
                 :: "i"(&PostPursuitInfractionsScreen::NotifyArguments),
                    "i"(&::nfs::frontend::screen_stack_entries::Switch));
}
void NFS_THISCALL PostPursuitInfractionsScreen::WaiveRecord(void*, unsigned) {
    // The native pushes the entire tracker DWORD, not a widened byte copy.
    asm volatile("jmp %P0" :: "i"(&FECareerRecord_WaiveIncractions));
}
void PostPursuitInfractionsScreen::NotifyArguments(PostPursuitInfractionsScreen* self,
                                                  volatile unsigned* packet,
                                                  MessageRoute* route) {
    auto* const fields = static_cast<volatile PostPursuitInfractionsScreen*>(self);
    route->open = 0;
    const unsigned key = packet[0];
    if (key == 0x35f8620bu) {
        if (fields->seededWanted != 0) {
            SelectAttachedByKey_515e90(fields->base.packageName, Word(0xb8a7c6ccu));
            Log(fields->base.packageName, 0xb4edeb6du, 0x9c14b5f1u);
        } else {
            SelectAttachedByKey_515e90(fields->base.packageName, Word(0xb8a7c6cdu));
        }
        return;
    }
    if (key == 0x34dc1becu) {
        packet[1] = 0x200;
    } else {
        if (key != 0x0c407210u) return;
        const unsigned subject = At<unsigned>(Word(packet[1]), 0x10);
        const bool counting = subject == 0xb8a7c6ccu;
        if (subject == 0xb8a7c6cdu) {
            void* const owner = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
            const unsigned reached = fields->total;
            const unsigned limit = At<unsigned>(owner, 0xb4);
            At<unsigned>(owner, 0xb4) = reached > limit ? 0u : limit - reached;

            void* const record = fields->record;
            const unsigned char stepped = static_cast<unsigned char>(At<unsigned char>(record, 3) + 1u);
            At<unsigned char>(record, 3) = stepped;
            At<unsigned char>(record, 6) = 0;
            const unsigned char end = At<unsigned char>(record, 2);
            void* const rewindRecord = fields->record;
            fields->limitReached = static_cast<int>(static_cast<signed char>(stepped)) >= end ? 1 : 0;
            FECareerRecord_ServeAllIncractions(rewindRecord);
            At<unsigned>(fields->record, 0xc) = 0x3f800000u;
        } else if (counting) {
            MarkerRecordBank(&CareerMarkerRecords()).Clear(0x11, 0);
            int found = 0;
            for (const volatile FEMarkerRecord& row : CareerMarkerRecords().primary) {
                if (row.key_0 == 0x11u && row.key_1 == 0u && row.active == 1u) ++found;
            }
            FormatPackageText(const_cast<char*>(fields->base.packageName), 0x5b875870u,
                         reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), found);
            FormatPackageText(const_cast<char*>(fields->base.packageName), 0xea8aecd9u,
                         reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), found);
            if (found <= 0) {
                Announce(fields->base.packageName, 0x6b6973c1u);
                Announce(fields->base.packageName, 0x39f11e5cu);
            }
            const unsigned flags = race::InfractionTracker::Current()->OccurredKinds();
            void* const record = fields->record;
            WaiveRecord(record, flags);
        }

        bool past = false;
        if (!counting) {
            const int total = static_cast<int>(fields->total);
            past = total > fields->heldLimit;
        }
        const unsigned char limitReached = fields->limitReached;
        unsigned reason;
        unsigned char mark;
        if (limitReached != 0) {
            reason = 0x78f0e298u;
            mark = 2;
        } else if (past) {
            reason = 0x1ecffa6eu;
            mark = 3;
        } else {
            packet[1] = 0;
            if (!counting) packet[1] = 0x100;
            // Continue below with the original four-word packet.
            route->receiver = Global<void*>(NFS_AT(publishedFrontendController));
            packet[3] = 0;
            packet[2] = 0;
            packet[0] = NFS_AT(rdata_0089D998);
            route->open = 1;
            return;
        }
        void* const record = fields->record;
        At<unsigned char>(record, 4) = mark;
        const unsigned char end = At<unsigned char>(record, 2);
        At<unsigned char>(record, 3) = end;
        At<unsigned char>(record, 5) = 5;
        Log(fields->base.packageName, 0x34dc1becu, reason);
        return;
    }

    route->receiver = Global<void*>(NFS_AT(publishedFrontendController));
    packet[3] = 0;
    packet[2] = 0;
    packet[0] = NFS_AT(rdata_0089D998);
    route->open = 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a15b0, nfs::frontend::PostPursuitInfractionsScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x005a15b0, nfs::frontend::PostPursuitInfractionsScreen::Notify);
