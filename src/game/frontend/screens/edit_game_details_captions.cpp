#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/edit_game_details.h"

#include "core/fill.h"
#include "game/race/parameters/race_parameters.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}
namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
char* Copy(char*, const char*);
}
namespace nfs::frontend {
namespace {
using HasText = unsigned char(unsigned);
void* Profile() { return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90)); }
template<class T> volatile T& Borrow(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(Opaque(base)) + offset);
}
}
void EditGameDetails::FormatTrackName(char* text, int size) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    const race::RaceParameters* track = static_cast<volatile RaceTrackChoice*>(Opaque(fields->selectedTrack))->track;
    const unsigned key = ::nfs::frontend::language::EventTextKey(reinterpret_cast<const char*>(NFS_AT(rdata_0089D7C4)),
                                                const_cast<race::RaceParameters*>(track));
    if (CodeAt<HasText>(0x0056bc00u)(key) != 0) {
        const char* value = ::nfs::frontend::language::LookupText(key);
        str::FormatIgnoringSize(text, size, value);
    } else {
        // Both native paths reload after the hash and HasString callbacks.
        track = static_cast<volatile RaceTrackChoice*>(Opaque(fields->selectedTrack))->track;
        str::FormatIgnoringSize(text, size, track->EventID());
    }
}
void EditGameDetails::FormatTrackLength(char* text, int size) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    const bool metric = Borrow<unsigned char>(Borrow<void*>(Profile(), 0x10), 0x3b) == 1;
    const char* unit = ::nfs::frontend::language::LookupText(metric ? 0x8569a26au : 0x867dcfd9u);
    const race::RaceParameters* track = static_cast<volatile RaceTrackChoice*>(Opaque(fields->selectedTrack))->track;
    // Native 53B8C6/53C980 consume the wide x87 return directly. A float
    // function declaration would narrow before the scale multiplication.
    using WideLength = long double NFS_THISCALL(const race::RaceParameters*);
    const long double length = CodeAt<WideLength>(0x005fb850u)(track);
    const float scale = *reinterpret_cast<volatile const float*>(metric ? NFS_AT(earlySharedFloat0p001) : NFS_AT(raceLengthMetresToMiles));
    const double distance = static_cast<double>(length * static_cast<long double>(scale));
    str::FormatIgnoringSize(text, size, reinterpret_cast<const char*>(NFS_AT(rdata_0089DCBC)), distance, unit);
}
void EditGameDetails::PublishLapDetail(char* text) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    void* detail = DatumAt(5);
    const unsigned kind = static_cast<volatile RaceModeChoice*>(Opaque(fields->mode))->kind;
    if (kind == 1 && Borrow<unsigned char>(Profile(), 0x141) == 0) {
        str::FormatIgnoringSize(text, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), fields->laps);
        str::Copy(ColumnText(detail), text);
        options.EnableDatum(detail);
        ClearWidgetEntry(0x4709e255, 0x6ebbfb68);
        ClearWidgetEntry(0x4b4e388d, 0x6ebbfb68);
    } else {
        char* destination = ColumnText(detail);
        const char* value = ::nfs::frontend::language::LookupText(0x7f2f7ad6u);
        str::Copy(destination, value);
        options.DisableDatum(detail);
        ClearWidgetEntry(0x4709e255, 0x00163c76);
        ClearWidgetEntry(0x4b4e388d, 0x00163c76);
    }
}
void EditGameDetails::PublishTrackDetails() {
    char text[0x40];
    ZeroWordsBlock(text, 16);
    FormatTrackName(text, 0x40);
    void* name = DatumAt(1);
    str::Copy(ColumnText(name), text);
    FormatTrackLength(text, 0x40);
    void* length = DatumAt(4);
    str::Copy(ColumnText(length), text);
    PublishLapDetail(text);
}
}  // namespace nfs::frontend
