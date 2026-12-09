#include "game/world/roads/current_track.h"
#include "game/race/status/race_publication.h"
#include "game/math/transforms/identity_transform.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/database/race_database.h"
#include "game/string/locale/text.h"
#include "game/race/parameters/race_parameters.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);
void TurnRowsAboutSecondAxis(const void* source, float turns, void* result);
}  // namespace nfs::math
namespace nfs::world {
}  // namespace nfs::world



// World_DEBUGStartLocation, zWorld.obj.

// 0x00733710 -- the front-end start placement: where the showroom camera puts
// the car, and which way it faces, for the track whose name stands in the
// session record.
//
// The name is read from the record `ds:0x009A3A20` points at, sixty-four bytes
// in, and compared against nine literals with 0x007E6630 (bare `ret`, two
// stack words, answers zero on a match -- every test here is `test eax,eax;
// jne <next candidate>`). Eight of the nine set the three position words
// outright; two of them, `L2RA` and `L2RX`, share the pair `-2510, 151` and
// differ only in the third word and are written as a jump into one tail at
// 0x00733893.
//
// Two of the nine also ask for the placement to be turned: they leave a
// non-zero angle in the frame slot the rest leave at zero, and the block at
// 0x007338E4 runs only when that slot differs from `ds:0x00890968` (0.0f).
// The turn is the one 0x005C6BB0 writes into a fresh identity matrix -- the
// original copies the sixteen words of 0x008A3028 with `rep movsd` -- and
// 0x00401670 then carries the heading through it.
//
// Either of two owners then takes the pair: the object 0x005DCA00 reads out of
// `ds:0x0091E004` gets it through two thiscall setters, and failing that the
// manager at `ds:0x0091E00C` gets it through one stdcall call.
//
// Last comes the override. When `ds:0x00926064` stands, the attribute record
// named `SkipFEStartPosition` -- if there is one -- replaces both the position
// and the heading, and a non-zero vector in the three globals at 0x00926150
// replaces the position again. Both of those blocks store the components
// rotated: the x word gets the negated middle component, the y word gets the
// last and the z word gets the first, which is what the `fchs` and the `fxch
// st(1)` in each of them spell out.
//
// The two float comparisons here are `fucompp` with `test ah,0x44; jnp`, which
// puts the equal case -- and only the equal case -- on the branch: the mask
// takes C3 and C2, and of the four outcomes only "equal" leaves an odd number
// of bits behind. So the guarded blocks run on "differs", unordered included,
// which is what `!=` says in C++ as well.

namespace nfs::world {
namespace {

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// 0x007E6630 -- cdecl, two stack words, bare `ret`; zero means the two names
// are the same.

// 0x005C6BB0 -- cdecl, three words, bare `ret`. The angle arrives in turns.
// Ours since math/geom12.cpp (TurnRowsAboutSecondAxis), hence CodeAt.
using TurnRowsFn = void(const void* source, float turns, void* result);

// 0x00401670 UMath::Rotate -- cdecl, three words, bare `ret`. Ours since
// math/rigidbody.cpp, hence CodeAt.
using RotateFn = void(const void* vector, const void* matrix, void* out);

// 0x005DCA00 -- `mov eax,[ecx+0x2c]; ret`: a thiscall getter with no stack
// argument at all.

// 0x005E4DF0 -- thiscall, `ret 0x8`. Its own head writes ecx before reading
// it, but the read is one call deeper: 0x005E4CF0 opens with `mov esi,ecx` on
// 0x005E4D09 and works off `[esi+0x11c]`, so the object does travel in ecx.
// The original hands it over and guards it with the same value -- `mov ecx,
// ds:0x91e00c` on 0x0073393E, then `test ecx,ecx` -- so the global that the
// guard reads and the object that the call takes are one and the same word.
using PlaceFn = void NFS_THISCALL(void* self, const float* position,
                                  const float* heading);

// 0x00727340 -- cdecl, two stack words, bare `ret`; hashes the name and looks
// the record up in the table `ds:0x009A3A20` names.
using FindRecordFn = const void*(const char* name, int index);

// 0x0045DB30 -- the sine of a packed angle. Ours since math/fields2.cpp.
// The original narrows its answer itself (`fstp DWORD PTR [esp+0x14]` at
// 0x00733992), so a `float` return is what the call site asks for.
using SineFn = float(int angle);

// 0x0045DBF0 -- the cosine, which is the same body entered a quarter turn on.
// What it leaves in st(0) is stored straight out as a float word, so the
// narrowing happens at the store.
using CosineFn = long double(int angle);

// The nine track names, in the order the original tests them.
const char* const kL2RA = reinterpret_cast<const char*>(NFS_AT(rdata_008B459C));
const char* const kL2RB = reinterpret_cast<const char*>(NFS_AT(rdata_008B4594));
const char* const kL2RC = reinterpret_cast<const char*>(NFS_AT(rdata_008B458C));
const char* const kL2RD = reinterpret_cast<const char*>(NFS_AT(rdata_008B4584));
const char* const kL2RE = reinterpret_cast<const char*>(NFS_AT(rdata_008B457C));
const char* const kL2RG = reinterpret_cast<const char*>(NFS_AT(rdata_008B4574));
const char* const kL4RA = reinterpret_cast<const char*>(NFS_AT(rdata_008B456C));
const char* const kL5RD = reinterpret_cast<const char*>(NFS_AT(rdata_008B4564));
const char* const kL2RX = reinterpret_cast<const char*>(NFS_AT(rdata_008B455C));

const char* const kSkipStart = reinterpret_cast<const char*>(NFS_AT(rdata_008B4548));

// 0.0f, the word every float comparison in this body is made against.
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);

bool Named(const char* track, const char* name) {
    return ::nfs::str::LocaleText::CompareIgnoringCase(track, name) == 0;
}

}  // namespace

// 0x00733710, 773 bytes. cdecl, bare `ret`; the two arguments are read out of
// the `ebp` frame as `[ebp+0x8]` (the position) and `[ebp+0xc]` (the heading).
void World_DEBUGStartLocation(float* position, float* heading) {
    const char* const track =
        ::nfs::world::CurrentTrackRecord()->Name();

    float turns = 0.0f;

    if (Named(track, kL2RA)) {
        position[2] = 1767.0f;
        turns = 0.15f;
        position[0] = -2510.0f;
        position[1] = 151.0f;
    } else if (Named(track, kL2RB)) {
        position[0] = 0.0f;
        position[1] = 21.0f;
        position[2] = 0.0f;
    } else if (Named(track, kL2RC)) {
        position[0] = 0.0f;
        position[1] = 21.0f;
        position[2] = 0.0f;
    } else if (Named(track, kL2RD)) {
        position[0] = 16.0f;
        position[1] = 457.0f;
        position[2] = 43.0f;
        turns = 0.63f;
    } else if (Named(track, kL2RE)) {
        position[0] = 16.0f;
        position[1] = 457.0f;
        position[2] = 43.0f;
    } else if (Named(track, kL2RG)) {
        position[0] = 2036.0f;
        position[1] = 70.0f;
        position[2] = -2010.0f;
    } else if (Named(track, kL4RA)) {
        position[0] = 30.0f;
        position[1] = 20.0f;
        position[2] = 40.0f;
    } else if (Named(track, kL5RD)) {
        position[0] = -20.0f;
        position[1] = 2.0f;
        position[2] = 100.0f;
    } else if (Named(track, kL2RX)) {
        position[2] = 1773.0f;
        turns = 0.63f;
        position[0] = -2510.0f;
        position[1] = 151.0f;
    }

    heading[0] = 0.0f;
    heading[1] = 0.0f;
    heading[2] = 1.0f;

    if (turns != Constant(NFS_LOCATION_ADDRESS(kZero))) {
        // The identity the original copies word by word out of 0x008A3028
        // rather than building in place.
        float matrix[16];
        ::nfs::CopyWords(matrix, ::nfs::Opaque(::nfs::math::IdentityTransform()),
                         16u);
        ::nfs::Named<TurnRowsFn>(&::nfs::math::TurnRowsAboutSecondAxis)(matrix, turns, matrix);
        ::nfs::Named<RotateFn>(&::nfs::math::TransformVector_401670)(heading, matrix, heading);
    }

    void* const owner =
        ::nfs::race::RaceDatabase::ReadStartupRace(static_cast<const ::nfs::race::RaceDatabase*>(Global<void*>(::nfs::race::PublishedRaceDatabase::Address())));
    if (owner != nullptr) {
        auto* const parameters = static_cast<::nfs::race::RaceParameters*>(owner);
        parameters->ReadStartPosition(reinterpret_cast<unsigned*>(position));
        parameters->ReadStartHeading(reinterpret_cast<unsigned*>(heading));
    } else {
        void* const manager = ::nfs::attrib::GameplayManager::Current();
        if (manager != nullptr) {
            ::nfs::CodeAt<PlaceFn>(0x005e4df0u)(manager, position, heading);
        }
    }

    if (Global<void*>(NFS_AT(bss_00926064)) == nullptr) {
        return;
    }

    const void* const record =
        ::nfs::CodeAt<FindRecordFn>(0x00727340u)(kSkipStart, 0);
    if (record != nullptr) {
        position[0] = -At<float>(record, 0x14u);
        position[1] = At<float>(record, 0x18u);
        position[2] = At<float>(record, 0x10u);

        const int packed = At<unsigned short>(record, 0x20u);
        const float sine = ::nfs::CodeAt<SineFn>(0x0045db30u)(packed);
        const long double cosine = ::nfs::CodeAt<CosineFn>(0x0045dbf0u)(packed);
        heading[0] = -sine;
        heading[1] = 0.0f;
        heading[2] = static_cast<float>(cosine);
    }

    // The three globals are squared and summed in the order the original
    // writes them -- last, middle, first -- and every product rides the
    // register stack at its full width.
    const float first = Global<const float>(NFS_AT(bss_00926150));
    const float middle = Global<const float>(NFS_AT(bss_00926154));
    const float last = Global<const float>(NFS_AT(bss_00926158));
    const long double length =
        ::nfs::SquareRoot(Wide(last) * last + Wide(middle) * middle +
                          Wide(first) * first);
    if (length != Constant(NFS_LOCATION_ADDRESS(kZero))) {
        position[0] = -middle;
        position[1] = last;
        position[2] = first;
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00733710, nfs::world::World_DEBUGStartLocation);
NFS_DIAGNOSTIC_CODE(0x00733710, nfs::world::World_DEBUGStartLocation);
