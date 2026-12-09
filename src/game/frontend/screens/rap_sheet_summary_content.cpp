#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/screens/rap_sheet_summary_screen.h"

#include "core/hook.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char*);
namespace str { unsigned HashFormatted(const char*, ...); }
namespace attrib {
unsigned NFS_THISCALL CareerPursuitScores_GetValue(void*, unsigned);
void* DefaultValuePtr(unsigned);
}
}
namespace nfs::frontend {
unsigned FindOrFallback(unsigned);

namespace {
constexpr unsigned SummaryThresholdKey = 0xb54d4a41u;
using SplitTotal = unsigned NFS_THISCALL(void*, unsigned);
using BindSummary = attrib::CollectionHandle* NFS_THISCALL(
    attrib::CollectionHandle*, unsigned, unsigned, void*);
using InitialCount = unsigned NFS_THISCALL(attrib::CollectionHandle*);

template <class T>
const volatile T& Read(const void* storage, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(storage) + offset);
}

template <class Getter>
void PublishValue(RapSheetSummaryScreen* self, unsigned field, unsigned textKey,
                  Getter getValue) {
    // Capture the package before the getter, and hold both through localization.
    const char* const package = static_cast<volatile RapSheetSummaryScreen*>(self)->base.packageName;
    const unsigned value = getValue();
    const unsigned text = FindOrFallback(textKey);
    FormatPackageText(const_cast<char*>(package), field,
                  reinterpret_cast<const char*>(text), value);
}

struct SummaryLine {
    RapSheetSummaryScreen* screen;
    void* statistics;
    attrib::CollectionHandle handle;
    attrib::EntryCursor cursor;
    volatile int stage = -1;
    bool hasCollection;

    static void ReleaseOne(void* payload) {
        auto& c = *static_cast<SummaryLine*>(payload);
        const int stage = c.stage;
        c.stage = stage - 1; // Disarm before either release callback.
        if (stage == 1) c.cursor.Release();
        else if (stage == 0) c.handle.Release();
    }
    static void ReleaseRemaining(void* payload) {
        if (static_cast<SummaryLine*>(payload)->stage >= 0)
            platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
    }
    unsigned CountThresholds() {
        auto* const opened = handle.FindCursor(&cursor, SummaryThresholdKey);
        stage = 1; // Native52CE67/52CEBC, only after FindCursor returns.
        const unsigned count = opened->Count();
        stage = 0; // Native52CE77/52CECC, before releasing the actual cursor.
        cursor.Release();
        return count;
    }
    unsigned ChooseLine() {
        // Keep the initial provider and its count as the no-match fallback.
        unsigned chosen = CodeAt<InitialCount>(0x005113b0u)(&handle);
        const unsigned upper = CodeAt<SplitTotal>(0x00590430u)(statistics, 1);
        const unsigned lower = CodeAt<SplitTotal>(0x00590430u)(statistics, 0);
        const unsigned total = upper + lower; // Native unsigned wrap.
        unsigned index = 0;
        unsigned count = CountThresholds();
        while (index < count) {
            const void* threshold = attrib::GetValuePtr(&handle, SummaryThresholdKey,
                                                       static_cast<int>(index));
            if (threshold == nullptr) threshold = attrib::DefaultValuePtr(4);
            if (total <= Read<unsigned>(threshold, 0)) {
                chosen = index;
                break;
            }
            ++index;
            count = CountThresholds(); // Deliberately fresh after every miss.
        }
        return chosen == 0 ? 1u : chosen;
    }
    static void Publish(void* payload) {
        auto& c = *static_cast<SummaryLine*>(payload);
        if (c.hasCollection) {
            const unsigned line = c.ChooseLine();
            const char* const package =
                static_cast<volatile RapSheetSummaryScreen*>(c.screen)->base.packageName;
            const unsigned label = str::HashFormatted(
                reinterpret_cast<const char*>(NFS_AT(rdata_0089D414)), line);
            language::SetObjectTextKey(const_cast<char*>(package), 0x90211462u, label);
        }
        c.stage = -1; // Native52CF15, before normal HandleRelease.
        c.handle.Release();
    }
};
}  // namespace

void RapSheetSummaryScreen::PublishStatistics(unsigned char* profile) {
    void* const statistics = profile + 0x414;
    void* const scores = profile + 0x9c24;
    PublishValue(this, 0x1232703au, 0xe21d083cu,
        [&] { return reinterpret_cast<unsigned>(profile + 0x314); });
    PublishValue(this, 0xb259eea7u, 0x6031106eu,
        [&] { return reinterpret_cast<unsigned>(attrib::UserProfile::Name(
            reinterpret_cast<const attrib::UserProfile*>(profile))); });
    PublishValue(this, 0xb259eea8u, 0x364e4525u,
        [&] { return static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(statistics))); });
    PublishValue(this, 0xb259eea9u, 0xa355feddu,
        [&] { return attrib::CareerPursuitScores_GetValue(scores, 7); });
    PublishValue(this, 0xb259eeaau, 0xb1e58db1u,
        [&] { return static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerRecords(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(statistics))); });
    PublishValue(this, 0x6eb5ac50u, 0x091cb790u,
        [&] { return CodeAt<SplitTotal>(0x00590430u)(statistics, 1); });
    PublishValue(this, 0x6eb5ac51u, 0x1903c44du,
        [&] { return CodeAt<SplitTotal>(0x00590430u)(statistics, 0); });
    PublishValue(this, 0xd919049fu, 0x3598476fu,
        [&] { return static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerCounter8CA4(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(statistics))); });
    PublishValue(this, 0xd91904a0u, 0x2e90d7edu,
        [&] { return static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerCounter8CA6(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(statistics))); });
    PublishValue(this, 0xd01e18c5u, 0x82a67697u,
        [&] { return static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerRecordsByKind(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(statistics), static_cast<unsigned char>(1))); });
    PublishValue(this, 0xd01e18c6u, 0xd77b89b7u,
        [&] { return static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerRecordsByKind(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(statistics), static_cast<unsigned char>(0))); });
    PublishValue(this, 0xd7e5d0ccu, 0x50ec3763u,
        [&] { return attrib::CareerPursuitScores_GetValue(scores, 2); });
    PublishValue(this, 0xd7e5d0cdu, 0xe8db4bf3u,
        [&] { return attrib::CareerPursuitScores_GetValue(scores, 3); });
}

void RapSheetSummaryScreen::PublishSummaryLine(unsigned char* profile) {
    SummaryLine c;
    c.screen = this;
    c.statistics = profile + 0x414;
    CodeAt<BindSummary>(0x0051e1a0u)(&c.handle,
        HashString(reinterpret_cast<const char*>(NFS_AT(rdata_0089D428))), 0, nullptr);
    c.hasCollection = Read<attrib::Collection*>(&c.handle, 4) != nullptr;
    c.stage = 0; // Native52CE1F, after bind and collection read.
    platform::RunWithRuntimeCleanup(SummaryLine::Publish, SummaryLine::ReleaseRemaining, &c);
}

// Whole52CBC0..52CF34,885bytes; thiscall0/formalvoid/bareRET; no own x87.
void NFS_THISCALL RapSheetSummaryScreen::PublishFields(RapSheetSummaryScreen* self) {
    const void* const settings = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90));
    auto* const profile = Read<unsigned char*>(settings, 0x10);
    self->PublishStatistics(profile);
    self->PublishSummaryLine(profile);
}

void RapSheetSummaryScreen::HandleBorrowed(volatile unsigned* arguments) {
    if (arguments[0] != 0xe1fde1d1u) return;
    auto* const manager = *reinterpret_cast<ScreenPackageStack* const volatile*>(
        NFS_AT(publishedFrontendController));
    // Native52CB90..52CBA8 rewrites these public incoming cells, in this order.
    arguments[3] = 0;
    arguments[2] = 0;
    arguments[1] = 0;
    arguments[0] = NFS_AT(rdata_0089D370);
    manager->OpenBorrowed(ScreenPackageStack::OpenKind::Switch, {arguments});
}

// Whole52CB80..52CBB7: self unused, thiscall4/formalvoid/RET16.
// Only the original public argument packet is borrowed; no private-home mirror.
void NFS_THISCALL RapSheetSummaryScreen::HandleMessage(
    RapSheetSummaryScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
                 :: "i"(&HandleBorrowed) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052cbc0, nfs::frontend::RapSheetSummaryScreen::PublishFields);
NFS_DIAGNOSTIC_CODE(0x0052cbc0, nfs::frontend::RapSheetSummaryScreen::PublishFields);
NFS_BIND_CODE(0x0052cb80, nfs::frontend::RapSheetSummaryScreen::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x0052cb80, nfs::frontend::RapSheetSummaryScreen::HandleMessage);
