#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/engage_event_dialog.h"

#include "core/hook.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/memory/runtime_memory.h"
#include "game/race/parameters/packed_race_number.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused, unsigned key);
unsigned NFS_STDCALL HashFor_56e010(unsigned kind);
unsigned NFS_STDCALL TokenFor_56e090(unsigned kind);
void SetField24_515b90(void* object, unsigned value);
void* NFS_THISCALL FormatElapsedTime_6547a0(void* ticks, void* sink, unsigned flags);
void* SelectByName(const char* name, const void* key);
void* SelectNodeOfKind1_5251a0(const char* name, const void* key);
void PostAccept_56b400();
void PostDecline_56b430();
}  // namespace nfs::frontend
namespace nfs::str { unsigned HashFormatted(const char* format, ...); }

namespace nfs::frontend {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using PrintFn = int(void*, unsigned, const char*, ...);
using SelectFn = void*(const char*, const void*);
using TokenFn = unsigned NFS_STDCALL(unsigned);
using SearchFn = unsigned NFS_REGPARM3(unsigned, unsigned);
using ElapsedFn = void* NFS_THISCALL(void*, void*, unsigned);
using DeleteMapFn = void NFS_THISCALL(void*, int);
using PopFn = void NFS_THISCALL(void*, int);

unsigned Search(unsigned key) {
    return ::nfs::Named<SearchFn>(&FindByHash)(0u, key);
}
unsigned UnitText(unsigned key) {
    const unsigned text = Search(key);
    return text != 0 ? text : Search(0x9bb9ccc3u);
}
bool Metric() {
    void* const world = *reinterpret_cast<void**>(NFS_AT(bss_0091CF90));
    return At<unsigned char>(At<void*>(world, 0x10), 0x3b) == 1;
}
float Bits(unsigned word) { return __builtin_bit_cast(float, word); }
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
// Original public S4 is both written and read by x87, including across calls.
long double LoadSignedScratch(volatile unsigned& scratch, unsigned word) {
    long double value;
    asm volatile("movl %2,%1\n\tfildl %1"
                 : "=t"(value), "=m"(scratch) : "r"(word) : "memory");
    return value;
}
void StoreFloatScratch(volatile unsigned& scratch, long double value) {
    asm volatile("fstps %0" : "=m"(scratch) : "t"(value) : "st", "memory");
}
long double DivideByScratch(long double value, volatile unsigned& scratch) {
    long double divided;
    asm volatile("fdivs %2" : "=t"(divided) : "0"(value), "m"(scratch) : "memory");
    return divided;
}
}  // namespace

void* EngageEventDialog::Package() const {
    return const_cast<char*>(base.packageName);
}

void EngageEventDialog::PublishTrackImage(void* race) {
    void* const package = Package();
    const unsigned kind = static_cast<unsigned>(
        static_cast<const ::nfs::race::RaceParameters*>(race)->RaceType());
    const unsigned token = ::nfs::Named<TokenFn>(&TokenFor_56e090)(kind);
    void* const node = ::nfs::Named<SelectFn>(&SelectNodeOfKind1_5251a0)(
        static_cast<const char*>(package), reinterpret_cast<void*>(0xad9e232au));
    SetField24_515b90(node, token);
}

void EngageEventDialog::PublishRaceLabels(void* race) {
    void* const racePackage = Package();
    const unsigned kind = static_cast<unsigned>(
        static_cast<const ::nfs::race::RaceParameters*>(race)->RaceType());
    const unsigned key = ::nfs::Named<TokenFn>(&HashFor_56e010)(kind);
    language::SetObjectTextKey(racePackage, 0xa01b9361u, key);
    void* const trackPackage = Package();
    const unsigned track = language::EventTextKey(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D7C4)), race);
    language::SetObjectTextKey(trackPackage, 0xf601f2d4u, track);
    void* const lapsPackage = Package();
    const int laps = static_cast<int>(static_cast<const ::nfs::race::RaceParameters*>(race)->LapCount());
    ::nfs::frontend::FormatPackageText(lapsPackage, 0x644ab208u, "%d", laps);
}

void EngageEventDialog::PublishRaceLength(void* race, volatile unsigned& scratch) {
    const bool metric = Metric();
    const unsigned units = UnitText(metric ? 0x8569a26au : 0x867dcfd9u);
    scratch = metric ? 0x447a0000u : 0x44c92ae1u;
    void* const package = Package();
    const long double metres = static_cast<long double>(
        static_cast<const ::nfs::race::RaceParameters*>(race)->RaceLengthMeters());
    const double length = static_cast<double>(DivideByScratch(metres, scratch));
    ::nfs::frontend::FormatPackageText(package, 0xbce13923u, "%$0.1f %s",
                                       length, reinterpret_cast<const char*>(units));
}

void EngageEventDialog::PublishCops(void* race) {
    const bool cops = static_cast<unsigned char>(
        static_cast<const ::nfs::race::RaceParameters*>(race)->ReadFlag(0x3918e889u, 11u)) != 0;
    void* const package = Package();
    language::SetObjectTextKey(package, 0x762f1d7au, cops ? 0x61d1c5a5u : 0x73c615a3u);
}

void* EngageEventDialog::PublishRecord(void* race, volatile unsigned& scratch) {
    auto* const database = *reinterpret_cast<::nfs::race::RaceDatabase**>(::nfs::race::PublishedRaceDatabase::Address());
    const unsigned event = static_cast<unsigned>(
        static_cast<const ::nfs::race::RaceParameters*>(race)->EventHash());
    void* const score = database->FindOrClaimScore(event);
    const auto* const parameters = static_cast<const ::nfs::race::RaceParameters*>(race);
    // These are separate fresh calls; a preceding call can change the type.
    const bool timed = static_cast<int>(parameters->RaceType()) == 0 ||
                       static_cast<int>(parameters->RaceType()) == 1 ||
                       static_cast<int>(parameters->RaceType()) == 2 ||
                       static_cast<int>(parameters->RaceType()) == 3 ||
                       static_cast<int>(parameters->RaceType()) == 4;
    if (timed) {
        scratch = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(At<float>(score, 8)) * 4000.0f + 0.5f));
        char spelled[0x40];
        ::nfs::Named<ElapsedFn>(&FormatElapsedTime_6547a0)(
            const_cast<unsigned*>(&scratch), spelled, 0);
        void* const package = Package();
        ::nfs::frontend::FormatPackageText(package, 0x8fd41bb4u, "%s", spelled);
    } else {
        void* const package = Package();
        const auto* const line = reinterpret_cast<const char*>(
            ::nfs::frontend::FindOrFallback(0x472aa00au));
        ::nfs::frontend::FormatPackageText(package, 0x8fd41bb4u, "%s", line);
    }
    return score;
}

void EngageEventDialog::PublishRecordSpeeds(void* score, volatile unsigned& scratch) {
    const bool metric = Metric();
    const unsigned units = UnitText(metric ? 0x8569a25fu : 0x8569ab44u);
    const float factor = Bits(metric ? 0x40666666u : 0x400f2ad8u);
    const float top = Narrow(LoadSignedScratch(scratch, At<unsigned short>(score, 0xe)));
    const long double firstScale = LoadSignedScratch(scratch, ::nfs::race::PackedRaceNumber::RatioScale());
    // The average word is read after the first scale call, before publishing top.
    const unsigned averageWord = At<unsigned short>(score, 0xc);
    StoreFloatScratch(scratch, static_cast<long double>(top) / firstScale * factor);
    const float average = Narrow(static_cast<long double>(static_cast<int>(averageWord)));
    const unsigned secondScaleBits = ::nfs::race::PackedRaceNumber::RatioScale();
    const long double secondScale = static_cast<long double>(__builtin_bit_cast(int, secondScaleBits));
    const float second = Narrow(static_cast<long double>(average) / secondScale * factor);
    void* const firstPackage = Package();
    // A scale callback can write original S4; reload its float only now.
    const double first = static_cast<double>(Bits(scratch));
    ::nfs::frontend::FormatPackageText(firstPackage, 0x35d1ab83u, "%$0.0f %s",
                                       first, reinterpret_cast<const char*>(units));
    void* const secondPackage = Package();
    ::nfs::frontend::FormatPackageText(secondPackage, 0xde9145fbu, "%$0.0f %s",
                                       static_cast<double>(second), reinterpret_cast<const char*>(units));
}

void EngageEventDialog::PublishPrize(void* race) {
    void* const package = Package();
    const long double cash = static_cast<long double>(
        static_cast<const ::nfs::race::RaceParameters*>(race)->CashValue());
    ::nfs::frontend::FormatPackageText(package, 0x45276f1fu, "%$0.0f", static_cast<double>(cash));
}

void EngageEventDialog::LocateMapWidget() {
    void* const package = Package();
    const unsigned key = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B148)));
    mapWidget = ::nfs::Named<SelectFn>(&SelectByName)(
        static_cast<const char*>(package), reinterpret_cast<const void*>(key));
}

// Native597DB0 owns base credit0, then a temporary streamer allocation credit1.
struct EngageEventDialog::Construction {
    EngageEventDialog* self;
    volatile unsigned& incoming;
    void* heldActivity;
    void* race = nullptr;
    volatile bool baseArmed = false;
    volatile bool mapArmed = false;

    static void Build(void* payload) {
        auto& c = *static_cast<Construction*>(payload);
        c.self->base.Initialize(c.heldActivity);
        c.self->base.table = NFS_AT(rdata_008A0FBC);
        void* const activity = At<void*>(c.heldActivity, 8);
        c.self->activity = activity;
        c.self->trackMap = nullptr;
        auto* database = *reinterpret_cast<const ::nfs::race::RaceDatabase**>(::nfs::race::PublishedRaceDatabase::Address());
        asm volatile("" : "+r"(database) :: "memory");
        c.baseArmed = true;
        c.race = database->FindForActivity(static_cast<const ::nfs::race::GameplayActivity*>(activity));
        c.self->PublishTrackImage(c.race);
        c.self->PublishRaceLabels(c.race);
        c.self->PublishRaceLength(c.race, c.incoming);
        c.self->PublishCops(c.race);
        void* const score = c.self->PublishRecord(c.race, c.incoming);
        c.self->PublishRecordSpeeds(score, c.incoming);
        c.self->PublishPrize(c.race);
        c.self->LocateMapWidget();
        platform::RunWithRuntimeCleanup(BuildMap, ReleaseUnfinishedMap, &c);
        c.baseArmed = false;
    }
    static void BuildMap(void* payload) {
        auto& c = *static_cast<Construction*>(payload);
        void* const storage = ::nfs::memory::runtime::Allocate(0xd0);
        c.incoming = reinterpret_cast<unsigned>(storage);
        c.mapArmed = true; // Credit1 exists even for null storage.
        UITrackMapStreamer* const map = storage != nullptr
            ? UITrackMapStreamer::Construct(static_cast<UITrackMapStreamer*>(storage)) : nullptr;
        void* widget = c.self->mapWidget;
        asm volatile("" : "+r"(widget) :: "memory");
        c.mapArmed = false;
        c.self->trackMap = map; // Publish the constructor reply, not its input.
        UITrackMapStreamer::Attach(map, c.race, widget, nullptr, nullptr);
    }
    static void ReleaseUnfinishedMap(void* payload) {
        auto& c = *static_cast<Construction*>(payload);
        if (c.mapArmed) {
            c.mapArmed = false;
            ::nfs::memory::runtime::Release(reinterpret_cast<void*>(c.incoming));
        }
    }
    static void ReleaseBase(void* payload) {
        auto& c = *static_cast<Construction*>(payload);
        if (c.baseArmed) {
            c.baseArmed = false;
            c.self->base.Destroy();
        }
    }
};

EngageEventDialog* EngageEventDialog::ConstructFromCell(EngageEventDialog* self,
                                                        volatile unsigned& setup) {
    // Capture activity once before base construction; later S4 holds scratch.
    Construction c{self, setup, reinterpret_cast<void*>(setup)};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::ReleaseBase, &c);
    return self;
}

// 597DB0..59819C, thiscall1/RET4. No private EH or saved-home frame is copied.
EngageEventDialog* NFS_THISCALL EngageEventDialog::Construct(EngageEventDialog*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&ConstructFromCell) : "memory");
}

struct EngageEventDialog::Destruction {
    EngageEventDialog* self;
    volatile bool baseArmed = false;
    static void ReleaseMapAndBase(void* payload) {
        auto& d = *static_cast<Destruction*>(payload);
        d.self->base.table = NFS_AT(rdata_008A0FBC);
        asm volatile("" ::: "memory");
        UITrackMapStreamer* map = d.self->trackMap;
        asm volatile("" : "+r"(map) :: "memory");
        d.baseArmed = true;
        if (map != nullptr) {
            auto* const destroy = *reinterpret_cast<DeleteMapFn**>(map->field_0);
            destroy(map, 1);
        }
        d.self->trackMap = nullptr;
        d.baseArmed = false;
        d.self->base.Destroy();
    }
    static void ReleaseBase(void* payload) {
        auto& d = *static_cast<Destruction*>(payload);
        if (d.baseArmed) {
            d.baseArmed = false;
            d.self->base.Destroy();
        }
    }
};

void NFS_THISCALL EngageEventDialog::Destroy(EngageEventDialog* self) {
    Destruction d{self};
    platform::RunWithRuntimeCleanup(Destruction::ReleaseMapAndBase, Destruction::ReleaseBase, &d);
}

// 58F160..58F17D, scalar deleting destructor; thiscall1/full self pointer.
EngageEventDialog* EngageEventDialog::DeleteFromFlags(
    EngageEventDialog* self, const volatile unsigned char& flags) {
    Destroy(self);
    // Native58F168 reads only the low byte of original S4 after destruction.
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

EngageEventDialog* NFS_THISCALL EngageEventDialog::Delete(EngageEventDialog*, unsigned) {
    // Borrow the public flags cell; ordinary C++ preserves held self and saves.
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}

// 56B470..56B4D2, thiscall4/RET16. Only message and source are read.
void NFS_THISCALL EngageEventDialog::HandleMessage(EngageEventDialog* self,
                                                 unsigned message, void* source,
                                                 unsigned, unsigned) {
    if (message == 0x0c407210u) {
        const unsigned button = At<unsigned>(source, 0x10);
        if (button == 0xd72f002au) {
            PostAccept_56b400();
        } else if (button == 0x694b896eu) {
            PostDecline_56b430();
        } else {
            return;
        }
    } else if (message == 0x911ab364u) {
        PostDecline_56b430();
    } else {
        if (message == 0xc98356bau) UITrackMapStreamer::InitializeParts(self->trackMap);
        return;
    }
    void* const screens = *reinterpret_cast<void**>(NFS_AT(publishedFrontendController));
    ScreenPackageStack::PopAs<PopFn>(screens, 0);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00597db0, nfs::frontend::EngageEventDialog::Construct);
NFS_DIAGNOSTIC_CODE(0x00597db0, nfs::frontend::EngageEventDialog::Construct);
NFS_BIND_CODE(0x0057e330, nfs::frontend::EngageEventDialog::Destroy);
NFS_DIAGNOSTIC_CODE(0x0057e330, nfs::frontend::EngageEventDialog::Destroy);
NFS_BIND_CODE(0x0056b470, nfs::frontend::EngageEventDialog::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x0056b470, nfs::frontend::EngageEventDialog::HandleMessage);

NFS_BIND_CODE(0x0058f160, nfs::frontend::EngageEventDialog::Delete);
NFS_DIAGNOSTIC_CODE(0x0058f160, nfs::frontend::EngageEventDialog::Delete);
