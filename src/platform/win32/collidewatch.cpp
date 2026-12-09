#include "platform/win32/collidewatch.h"
#include "game/car/original_data/objects.h"

#include <windows.h>

#include <cstdio>

#include "core/config.h"
#include "core/hook.h"
#include "core/log.h"
#include "core/original.h"
#include "core/target.h"

namespace nfs {
namespace {

bool g_on = false;
float g_floor = 0.0f;
unsigned g_armed = 0;

// A contact with the ground repeats on every frame of every car, and a line
// apiece would push the interesting one off the end of the log long before the
// game is closed -- which is the one thing this watch is for. So a second holds
// at most this many lines, and what it refused is counted and said out loud, so
// that a quiet log is never mistaken for a quiet drive.
const unsigned kLinesPerSecond = 40;

unsigned g_second = 0;   // which second the counter below belongs to
unsigned g_in_second = 0;
unsigned g_dropped = 0;  // contacts refused since the last line

// Seen counts every contact the collider took, written or not; the pair is
// said out loud every half minute. Without it a log with no contact lines is
// ambiguous -- it reads the same whether nothing was struck or everything was
// under the floor -- and that ambiguity cost a run on 20 сентября 2026.
unsigned g_seen = 0;
unsigned g_written = 0;
unsigned g_told = 0;  // which half-minute the tally above was last said in

// One count per body, taken at its door. Zero here means control never got
// there, which is a different thing from a contact that was taken and refused
// by the floor -- and the two were indistinguishable until this was added.
unsigned g_entered[kPathCount] = {0, 0, 0, 0};

const char* const kPathNames[kPathCount] = {"инстанс", "ящик", "obb",
                                            "подвеска"};

// Where our own module lies, taken once. The chain below has to tell an
// address in our code from an address in the game's, and asking
// GetModuleHandleEx per contact would take the loader's lock forty times a
// second for something that never changes -- the same reason the watchdog
// holds its spans as plain numbers.
unsigned g_self_low = 0;
unsigned g_self_high = 0;

// The chain is what the defect costs least to find with. Halving the
// replacements is out: it takes the player up to half an hour to meet the
// ghost once, so nine steps is a day of driving. What a single hit can say
// instead is who built the record -- the body is entered through a vtable
// slot, so the caller has no name in our tree and no direct call to find it
// by, and the stack is the only place it is written down.
//
// Said for the first few hits of a run, so the ordinary path is known without
// waiting for the ghost at all, and for every heavy one after that, at most
// once every two seconds.
const unsigned kChainsAtStart = 10;
const float kHeavy = 20.0f;
unsigned g_chains = 0;
unsigned g_chain_second = 0;

// One count per maker, so a silent maker is told from a maker that never ran.
// Held by name rather than by index because the makers are few and named at
// their call sites.
// One count per distinct caller of 0x006211D0. Held by return address because
// that is what identifies the builder; four call it in the image, and the
// spare slots catch a fifth if one turns up.
const unsigned kMakers = 8;
unsigned g_maker_from[kMakers] = {0, 0, 0, 0, 0, 0, 0, 0};
unsigned g_maker_made[kMakers] = {0, 0, 0, 0, 0, 0, 0, 0};

// Every message built, kept in memory rather than written out. Writing them
// was the first attempt and it failed on its own throttle: the makers build
// some three hundred a second, almost all of them wheels meeting the road, so
// forty lines a second dropped 12 515 records in one run -- and a dropped line
// is indistinguishable from a message that was never built. The ring drops
// nothing that matters: a hit reaches the suspension within a frame or two of
// being built, and a thousand entries hold about three seconds.
struct Made {
    unsigned word[8];  // the head of the payload, compared as words
    unsigned from;     // return address of whoever built it, 0 when unused
    unsigned when;
    // The two bodies 0x00698650 was resolving, taken off its frame. The event
    // does not carry what was struck, and that is the whole question: the car
    // meets something no one drew. Read as addresses only, never dereferenced
    // here -- naming happens at the hit, which is rare.
    unsigned pair[2];
};

const unsigned kRing = 1024;
Made g_ring[kRing];
unsigned g_ring_at = 0;

// Matching by the point was the first attempt and it answered for one maker
// only: it assumes the point sits at the head of the payload, which holds for
// SweepProbesForHit and evidently not for OnWCollide -- 2 216 messages built
// and not one matched, which says the reading is wrong and not that the maker
// is innocent. Words are compared instead, so the match needs no opinion about
// the layout at all.
const Made* MadeFrom(const unsigned* record) {
    for (unsigned step = 0; step < kRing; ++step) {
        const Made& made = g_ring[(g_ring_at + kRing - 1u - step) % kRing];
        if (made.from == 0u) {
            continue;
        }
        unsigned same = 0;
        for (; same < 8u; ++same) {
            if (made.word[same] != record[same]) {
                break;
            }
        }
        if (same == 8u) {
            return &made;
        }
    }
    return nullptr;
}

// Says who a return address belongs to. The image and our own module are told
// apart by plain number comparison -- asking the loader per line would take
// its lock at the rate the throttle allows.
void NameCaller(unsigned caller, char* out, unsigned size) {
    Address original = 0;
    const char* name = nullptr;
    if (IsCodeAddress(caller)) {
        if (OwnerOfGameCode(caller, &original, &name)) {
            std::snprintf(out, size, "%08x игра %s+0x%x", caller, name,
                          static_cast<unsigned>(caller - original));
        } else {
            std::snprintf(out, size, "%08x игра, подмены ниже нет", caller);
        }
        return;
    }
    if (g_self_high != 0 && caller >= g_self_low && caller < g_self_high) {
        if (OwnerOfOurCode(reinterpret_cast<const void*>(caller), &original,
                           &name)) {
            std::snprintf(out, size, "%08x наш %s (за 0x%08x)", caller, name,
                          static_cast<unsigned>(original));
        } else {
            std::snprintf(out, size, "%08x наш, имени нет", caller);
        }
        return;
    }
    std::snprintf(out, size, "%08x ничей", caller);
}

// What the ring holds from each builder, said when nothing matched. A miss has
// two readings -- nobody built this record through 0x006211D0, or it aged out
// of the ring -- and the heads side by side tell them apart.
void TellRingHeads() {
    for (unsigned who = 0; who < kMakers; ++who) {
        if (g_maker_from[who] == 0u) {
            continue;
        }
        for (unsigned step = 0; step < kRing; ++step) {
            const Made& made = g_ring[(g_ring_at + kRing - 1u - step) % kRing];
            if (made.from != g_maker_from[who]) {
                continue;
            }
            char name[160];
            NameCaller(made.from, name, sizeof name);
            LogInfo("    последнее от %s в %u.%03u c: %08x %08x %08x %08x",
                    name, made.when / 1000u, made.when % 1000u, made.word[0],
                    made.word[1], made.word[2], made.word[3]);
            break;
        }
    }
}

unsigned Elapsed() { return GetTickCount() - g_armed; }

// The counters are plain words on purpose. The collider runs on the game's own
// threads, and a lost increment costs one line either way; a lock here would
// cost the frame it is trying to describe.
bool Allowed() {
    const unsigned second = Elapsed() / 1000u;
    if (second != g_second) {
        g_second = second;
        g_in_second = 0;
    }
    if (g_in_second >= kLinesPerSecond) {
        ++g_dropped;
        return false;
    }
    ++g_in_second;
    return true;
}

// Whether the four bytes at `at` can be read at all. A watch that reads a word
// it was only told to describe has to ask, because the word it is handed is
// not always a pointer: 20 сентября 2026 the slot at +0x4C of a suspension
// contact record held 4, and reading through it killed the run the watch was
// there to record. The call costs one syscall and sits behind the throttle, so
// it happens at most forty times a second.
bool Readable(const void* at) {
    const unsigned value = reinterpret_cast<unsigned>(at);
    if (value < 0x10000u || (value & 3u) != 0u) {
        return false;
    }
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(at, &info, sizeof info) != sizeof info) {
        return false;
    }
    if (info.State != MEM_COMMIT) {
        return false;
    }
    const DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                           PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE |
                           PAGE_EXECUTE_WRITECOPY;
    if ((info.Protect & readable) == 0 ||
        (info.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0) {
        return false;
    }
    // The whole word has to sit inside the region the query answered about.
    const unsigned end = reinterpret_cast<unsigned>(info.BaseAddress) +
                         static_cast<unsigned>(info.RegionSize);
    return value + 4u <= end;
}

// The responder is known by the code in the first slot of its own vtable: two
// objects of one class share it, two classes almost never do.
void DescribeResponder(const void* responder, char* out, unsigned size) {
    if (responder == nullptr) {
        std::snprintf(out, size, "нет");
        return;
    }
    if (!Readable(responder)) {
        std::snprintf(out, size, "%p — не адрес", responder);
        return;
    }
    const void* const* const table =
        *reinterpret_cast<const void* const* const*>(responder);
    if (!Readable(table)) {
        std::snprintf(out, size, "%p таблица %p — не адрес", responder,
                      static_cast<const void*>(table));
        return;
    }
    const void* const slot = table[0];

    Address original = 0;
    const char* name = nullptr;
    if (OwnerOfGameCode(reinterpret_cast<Address>(slot), &original, &name)) {
        std::snprintf(out, size, "%p таблица %p слот0 %p -> %s+0x%x",
                      responder, static_cast<const void*>(table), slot, name,
                      static_cast<unsigned>(reinterpret_cast<Address>(slot) -
                                            original));
        return;
    }
    std::snprintf(out, size, "%p таблица %p слот0 %p -> имени нет", responder,
                  static_cast<const void*>(table), slot);
}

// No debug information anywhere, so the stack is scanned and not walked: every
// word on it that addresses code is reported as a possible return address.
// Stale slots look exactly like live ones, so false entries are expected --
// the real chain is among them, in order.
void TellChain() {
    unsigned probe = 0;
    const unsigned* slot = &probe;

    unsigned told = 0;
    for (unsigned step = 0; step < 512u && told < 14u; ++step, ++slot) {
        if (!Readable(slot)) {
            break;
        }
        const unsigned value = *slot;

        Address original = 0;
        const char* name = nullptr;
        if (IsCodeAddress(value)) {
            if (OwnerOfGameCode(value, &original, &name)) {
                LogInfo("    %08x игра -> %s+0x%x", value, name,
                        static_cast<unsigned>(value - original));
            } else {
                LogInfo("    %08x игра -> подмены ниже нет", value);
            }
            ++told;
            continue;
        }
        if (g_self_high != 0 && value >= g_self_low && value < g_self_high) {
            if (OwnerOfOurCode(reinterpret_cast<const void*>(value), &original,
                               &name)) {
                LogInfo("    %08x наш -> %s (за 0x%08x)", value, name,
                        static_cast<unsigned>(original));
            } else {
                LogInfo("    %08x наш -> имени нет", value);
            }
            ++told;
        }
    }
}

}  // namespace

void StartCollideWatch() {
    const int milli = CollideWatchDepthMilli();
    if (milli < 0) {
        return;
    }
    g_floor = static_cast<float>(milli) / 1000.0f;
    g_armed = GetTickCount();
    g_second = 0;
    g_in_second = 0;
    g_dropped = 0;
    g_on = true;
    g_chains = 0;
    g_chain_second = 0;

    HMODULE self = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&StartCollideWatch),
                           &self) != 0 &&
        self != nullptr) {
        const auto* base = reinterpret_cast<const unsigned char*>(self);
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic == IMAGE_DOS_SIGNATURE) {
            const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(
                base + dos->e_lfanew);
            if (nt->Signature == IMAGE_NT_SIGNATURE) {
                g_self_low = reinterpret_cast<unsigned>(base);
                g_self_high = g_self_low + nt->OptionalHeader.SizeOfImage;
            }
        }
    }

    LogInfo("наблюдатель столкновений вооружён: порог %d тысячных, "
            "не больше %u строк в секунду", milli, kLinesPerSecond);
}

bool CollideWatchOn() { return g_on; }

namespace {

// Said from whichever path ran, so the tally covers both of them.
void TellTally() {
    const unsigned half = Elapsed() / 30000u;
    if (half == g_told) {
        return;
    }
    g_told = half;
    LogInfo("наблюдатель: контактов всего %u, записано %u; входов: %s %u, "
            "%s %u, %s %u, %s %u",
            g_seen, g_written, kPathNames[kPathInstance],
            g_entered[kPathInstance], kPathNames[kPathWorldBox],
            g_entered[kPathWorldBox], kPathNames[kPathObb],
            g_entered[kPathObb], kPathNames[kPathSuspension],
            g_entered[kPathSuspension]);
    for (unsigned i = 0; i < kMakers; ++i) {
        if (g_maker_from[i] != 0u) {
            char name[160];
            NameCaller(g_maker_from[i], name, sizeof name);
            LogInfo("наблюдатель: событий построил %s: %u", name,
                    g_maker_made[i]);
        }
    }
}

}  // namespace

void ReportContact(const float* point, const float* normal, float depth,
                   const void* record, const void* responder,
                   unsigned char accepted) {
    if (!g_on) {
        return;
    }
    ++g_seen;
    TellTally();
    if (depth < g_floor) {
        return;
    }
    if (!Allowed()) {
        return;
    }

    ++g_written;
    const unsigned elapsed = Elapsed();
    const unsigned missed = g_dropped;
    g_dropped = 0;

    char who[160];
    DescribeResponder(responder, who, sizeof who);

    LogInfo("контакт %u.%03u c: точка (%.3f %.3f %.3f) нормаль (%.3f %.3f "
            "%.3f) глубина %.4f ответ %u отклик %s%s",
            elapsed / 1000u, elapsed % 1000u, point[0], point[1], point[2],
            normal[0], normal[1], normal[2], static_cast<double>(depth),
            static_cast<unsigned>(accepted), who,
            missed != 0 ? " (перед этим пропущено дросселем)" : "");
    if (missed != 0) {
        LogWarn("  дроссель пропустил %u контактов", missed);
    }

    // The whole record and not the fields we know: the layout is only partly
    // read, and the word naming what was struck is likelier to be among the
    // rest than among the four that have names.
    const unsigned* const words = static_cast<const unsigned*>(record);
    char dump[0x58 / 4 * 9 + 1];
    unsigned at = 0;
    for (unsigned word = 0; word < 0x58u / 4u; ++word) {
        at += static_cast<unsigned>(std::snprintf(dump + at, sizeof dump - at,
                                                  word == 0 ? "%08x" : " %08x",
                                                  words[word]));
    }
    LogInfo("  запись: %s", dump);
}

void ReportBoxHit(const void* body, const void* box, const float* point,
                  const float* halfExtents, float distance) {
    if (!g_on) {
        return;
    }
    ++g_seen;
    TellTally();
    if (!Allowed()) {
        return;
    }
    ++g_written;

    const unsigned elapsed = Elapsed();
    const unsigned missed = g_dropped;
    g_dropped = 0;

    // The box is named the way the responder is on the other path: by the code
    // in the first slot of its own table, which separates two classes where two
    // addresses would only separate two objects.
    char who[160];
    DescribeResponder(box, who, sizeof who);

    LogInfo("ящик %u.%03u c: тело %p точка (%.3f %.3f %.3f) полуразмеры "
            "(%.3f %.3f %.3f) ход %.4f объект %s%s",
            elapsed / 1000u, elapsed % 1000u, body, point[0], point[1],
            point[2], halfExtents[0], halfExtents[1], halfExtents[2],
            static_cast<double>(distance), who,
            missed != 0 ? " (перед этим пропущено дросселем)" : "");
}

void NoteCollidePath(CollidePath path) {
    if (!g_on) {
        return;
    }
    ++g_entered[path];
    TellTally();
}

void ReportImpact(const void* self, const void* record) {
    if (!g_on) {
        return;
    }
    if (!Allowed()) {
        return;
    }
    ++g_written;

    const unsigned elapsed = Elapsed();
    const unsigned missed = g_dropped;
    g_dropped = 0;

    const unsigned char* const bytes =
        static_cast<const unsigned char*>(record);
    const float* const point = reinterpret_cast<const float*>(bytes);
    const float* const normal = reinterpret_cast<const float*>(bytes + 0x10);
    const float* const span = reinterpret_cast<const float*>(bytes + 0x20);
    const unsigned flags = *reinterpret_cast<const unsigned*>(bytes + 0x1c);
    const void* const struck = *reinterpret_cast<const void* const*>(bytes + 0x4c);
    const float severity = *reinterpret_cast<const float*>(bytes + 0x5c);
    const float other = *reinterpret_cast<const float*>(bytes + 0x6c);

    // The original never reads through this word -- it only compares it with
    // +0x08 of the object behind the suspension -- so it is a word first and a
    // pointer second. It is printed as a number either way, and named only if
    // it turns out to address something readable.
    char who[160];
    DescribeResponder(struck, who, sizeof who);

    LogInfo("удар %u.%03u c: подвеска %p вид %u флаги %08x точка "
            "(%.3f %.3f %.3f) нормаль (%.3f %.3f %.3f) размах "
            "(%.3f %.3f %.3f) тяжесть %.4f второе %.4f по кому %08x %s%s",
            elapsed / 1000u, elapsed % 1000u, self, flags & 0x7u, flags,
            point[0], point[1], point[2], normal[0], normal[1], normal[2],
            span[0], span[1], span[2], static_cast<double>(severity),
            static_cast<double>(other),
            static_cast<unsigned>(reinterpret_cast<unsigned>(struck)), who,
            missed != 0 ? " (перед этим пропущено дросселем)" : "");
    if (missed != 0) {
        LogWarn("  дроссель пропустил %u записей", missed);
    }

    // The whole record and not the fields we know, for the same reason the
    // other path dumps its own: the layout is only partly read, and the word
    // naming what was struck is likelier to be among the rest.
    const unsigned* const words = static_cast<const unsigned*>(record);
    char dump[0x70 / 4 * 9 + 1];
    unsigned at = 0;
    for (unsigned word = 0; word < 0x70u / 4u; ++word) {
        at += static_cast<unsigned>(std::snprintf(dump + at, sizeof dump - at,
                                                  word == 0 ? "%08x" : " %08x",
                                                  words[word]));
    }
    LogInfo("  запись: %s", dump);

    // Who built this exact contact. Nothing found is an answer too: the three
    // makers left after the obb counter ruled out the fourth are our two and
    // the game's own 0x00698650, so a hit with no entry here was built by the
    // one we never replaced.
    const Made* const made = MadeFrom(words);
    if (made != nullptr) {
        char name[160];
        NameCaller(made->from, name, sizeof name);
        LogInfo("  построил: %s, %u.%03u c", name, made->when / 1000u,
                made->when % 1000u);

        // What the builder had in hand. Each candidate is named the way a
        // responder is -- by the code in the first slot of its own table --
        // because a class is the answer here and an address is not: the car
        // meets something no one drew, and what matters is what kind of thing
        // that is.
        if (made->pair[0] == 0xFFFFFFFFu) {
            LogInfo("    кадр строителя не опознан");
        }
        for (unsigned i = 0; i < 2u; ++i) {
            if (made->pair[i] == 0u || made->pair[i] == 0xFFFFFFFFu) {
                continue;
            }
            char who2[160];
            DescribeResponder(reinterpret_cast<const void*>(made->pair[i]),
                              who2, sizeof who2);
            LogInfo("    тело %u: %s", i, who2);
        }
    } else {
        LogInfo("  построил: в кольце нет — через 0x006211D0 это событие не "
                "строилось, либо ушло из кольца по возрасту:");
        TellRingHeads();
    }

    // Who built the record. The first few of a run give the ordinary path
    // without waiting for the ghost; after that only heavy hits, and not more
    // than one every two seconds, because the chain is fourteen lines.
    const unsigned second = elapsed / 1000u;
    bool wanted = g_chains < kChainsAtStart;
    if (!wanted && severity >= kHeavy && second >= g_chain_second + 2u) {
        wanted = true;
    }
    if (wanted) {
        ++g_chains;
        g_chain_second = second;
        LogInfo("  кто позвал:");
        TellChain();
    }
}

// The census of cars, taken in the physics step rather than at a collision.
//
// Every RBVehicle the step walks is kept for a few seconds and then printed
// with the three things the constructor gives it: where it stands (+0xA0), the
// IVehicle it found (+0x138) and the ISuspension (+0x13C). A car nobody drew
// is still a car standing here, and if it differs from its neighbours in one
// of these words, that word is the defect. No collision is needed, so nobody
// has to drive into anything to ask the question.
const unsigned kCarsWatched = 24;
const unsigned kCensusEvery = 3000;  // ms
const unsigned kRBVehicleTable = NFS_AT(rdata_008AC938);
// The key PVehicle::OnBehaviorChange binds into +0x108 when the car
// becomes something the renderer walks.
constexpr unsigned kIRenderable = 0x00404FF0u;
unsigned g_cars[kCarsWatched];
unsigned g_cars_at = 0;
unsigned g_cars_missed = 0;
unsigned g_census_due = 0;

// Which renderable objects the renderer asked about since the last census,
// how often, and what it was told last. Reset with the census so the numbers
// describe one three-second window rather than the whole drive.
const unsigned kAsked = 32;
const unsigned kAskers = 4;
unsigned g_asker[kAskers];
unsigned g_ask_who[kAsked];
unsigned g_ask_times[kAsked];
unsigned g_ask_last[kAsked];
unsigned g_ask_at = 0;

unsigned g_born = 0;
unsigned g_gone = 0;

void TellCensus() {
    LogInfo("перепись машин: %u за %u мс, не поместилось %u; "
            "построено всего %u, удалено %u, живёт %d",
            g_cars_at, kCensusEvery, g_cars_missed, g_born, g_gone,
            static_cast<int>(g_born) - static_cast<int>(g_gone));
    for (unsigned i = 0; i < g_cars_at; ++i) {
        const void* const car = reinterpret_cast<const void*>(g_cars[i]);
        if (!Readable(car)) {
            LogInfo("  %08x — исчезла", g_cars[i]);
            continue;
        }
        const unsigned char* const bytes =
            static_cast<const unsigned char*>(car);
        // No position is printed. RigidBody::GetPosition (0x00671180) is
        // [[self+0x30]]+0x10 and RigidBody::GetCenterOfGravity (0x00670db0)
        // is self+0xA0, and neither read gave a car's whereabouts here: the
        // first printed one identical huge number for every car, the second
        // near-zero for every car, because it is the offset of the centre of
        // mass inside the body rather than a place in the world. The point of
        // a contact already carries the place, and a number that is wrong is
        // worse in the log than no number at all.
        const unsigned vehicle = *reinterpret_cast<const unsigned*>(bytes + 0x138);
        char who[160];
        if (vehicle != 0u) {
            DescribeResponder(reinterpret_cast<const void*>(vehicle), who,
                              sizeof who);
        } else {
            who[0] = '-';
            who[1] = '\0';
        }

        // Every interface the car's owner carries, walked the same two steps
        // the game walks: [self+0x34] is the owner, [owner+0x4] is the sorted
        // map, and the pairs run from +0x4 to +0x8 eight bytes apart. Among
        // those keys IRenderable is the one that says the car is drawn --
        // PVehicle::OnBehaviorChange binds it into +0x108 -- so a body that
        // stands here without it is a car living in the physics and nowhere
        // else, which is the whole defect.
        char keys[240];
        unsigned renderable = 0;
        unsigned asked = 0;
        unsigned told = 0xFFu;
        unsigned filled = 0;
        unsigned held = 0;
        bool drawn = false;
        keys[0] = '\0';
        const void* const owner = *reinterpret_cast<void* const*>(bytes + 0x34);
        if (Readable(owner)) {
            const unsigned char* const list =
                *reinterpret_cast<const unsigned char* const*>(
                    static_cast<const unsigned char*>(owner) + 0x4);
            if (Readable(list)) {
                const unsigned* pair =
                    *reinterpret_cast<const unsigned* const*>(list + 0x4);
                const unsigned* const end =
                    *reinterpret_cast<const unsigned* const*>(list + 0x8);
                for (; pair < end && held < 64u; pair += 2, ++held) {
                    if (!Readable(pair)) {
                        break;
                    }
                    if (pair[0] == CodeAddress(kIRenderable)) {
                        drawn = true;
                        renderable = pair[1];
                    }
                    if (filled + 10u < sizeof keys) {
                        filled += static_cast<unsigned>(
                            wsprintfA(keys + filled, "%06x ", pair[0]));
                    }
                }
            }
        }

        // What stands under IRenderable is asked rather than assumed. Reading
        // DrawCar's own fields off it -- the model at +0x30, the hidden byte
        // at +0x64 -- gave the same numbers for every car in the run,
        // including the player's, which says the base is not DrawCar. The
        // table names the class, and the class names the offsets.
        char draws[160];
        draws[0] = '-';
        draws[1] = '\0';
        if (renderable != 0u) {
            DescribeResponder(reinterpret_cast<const void*>(renderable), draws,
                              sizeof draws);
        }

        // The owner too: every interface hangs off it, and a car that is not
        // drawn may be one whose owner is not the owner its neighbours have.
        char owns[160];
        owns[0] = '-';
        owns[1] = '\0';
        if (Readable(owner)) {
            DescribeResponder(owner, owns, sizeof owns);
        }

        for (unsigned k = 0; k < g_ask_at; ++k) {
            if (g_ask_who[k] == renderable) {
                asked = g_ask_times[k];
                told = g_ask_last[k];
                break;
            }
        }

        LogInfo("  %08x владелец %08x интерфейсов %u%s рендерер спросил %u "
                "раз, ответ %u%s"
                "\n            рисование %08x — %s"
                "\n            владелец — %s"
                "\n            IVehicle %08x — %s",
                g_cars[i], reinterpret_cast<unsigned>(owner), held,
                drawn ? "" : " БЕЗ IRenderable", asked, told, "", renderable,
                draws, owns, vehicle, who);
        // Printed for every car rather than for the first alone: the car
        // that is not drawn carries IRenderable like the rest and differs by
        // the nine keys it does not carry, so the sets have to be held side
        // by side.
        LogInfo("      %s", keys);
    }
    for (unsigned i = 0; i < kAskers; ++i) {
        if (g_asker[i] == 0u) {
            break;
        }
        char site[160];
        NameCaller(g_asker[i], site, sizeof site);
        LogInfo("  спрашивает: %s", site);
    }

    g_cars_at = 0;
    g_cars_missed = 0;
    g_ask_at = 0;
}

void NoteCarBorn() {
    ++g_born;
}

void NoteCarGone() {
    ++g_gone;
}

void NoteRenderable(const void* self, unsigned answer, const void* caller) {
    if (!g_on || self == nullptr) {
        return;
    }
    const unsigned from = reinterpret_cast<unsigned>(caller);
    unsigned seat = 0;
    for (; seat < kAskers; ++seat) {
        if (g_asker[seat] == from || g_asker[seat] == 0u) {
            g_asker[seat] = from;
            break;
        }
    }

    const unsigned at = reinterpret_cast<unsigned>(self);
    for (unsigned i = 0; i < g_ask_at; ++i) {
        if (g_ask_who[i] == at) {
            ++g_ask_times[i];
            g_ask_last[i] = answer;
            return;
        }
    }
    if (g_ask_at < kAsked) {
        g_ask_who[g_ask_at] = at;
        g_ask_times[g_ask_at] = 1u;
        g_ask_last[g_ask_at] = answer;
        ++g_ask_at;
    }
}

void ReportBuild(const void* caller, const void* payload) {
    if (!g_on) {
        return;
    }
    const unsigned from = reinterpret_cast<unsigned>(caller);

    unsigned slot = 0;
    for (; slot < kMakers; ++slot) {
        if (g_maker_from[slot] == from || g_maker_from[slot] == 0u) {
            g_maker_from[slot] = from;
            break;
        }
    }
    if (slot < kMakers) {
        ++g_maker_made[slot];
    }
    TellTally();

    if (!Readable(payload)) {
        return;
    }
    const unsigned* const head = static_cast<const unsigned*>(payload);
    Made& made = g_ring[g_ring_at];
    for (unsigned i = 0; i < 8u; ++i) {
        made.word[i] = head[i];
    }
    made.from = from;
    made.when = Elapsed();

    // RigidBody::ResolveObjectCollision (0x00698650..0x00698E94) is the one
    // builder we never replaced, and it builds nearly every event the car
    // feels. Its two bodies sit at [esp+0x380] and [esp+0x384] of its own
    // frame -- it reads them itself right after this call, at 0x00698E56 and
    // 0x00698E67 -- while the call stands 0x80 lower, because of the
    // `sub esp,0x80` at 0x00698E25 that makes room for the payload. So from
    // the block we were handed they lie at +0x400 and +0x404.
    //
    // The block is located by the return address rather than by `&payload`:
    // whether GCC hands us the caller's own slot or a copy of it is a matter
    // of codegen, and the answer must not be. The slot holding `from` is the
    // one the call pushed, and the argument block starts right after it.
    // Silence would be ambiguous -- not found and not looked for read alike in
    // a log -- so a failed search says so rather than printing nothing.
    made.pair[0] = 0u;
    made.pair[1] = 0u;
    if (from == 0x00698E42u) {
        made.pair[0] = 0xFFFFFFFFu;
        // The block itself, not the address of the pointer to it: `&payload`
        // is a slot in this function's own frame, and the frame wanted is the
        // one the game built. `head` is already that block.
        const unsigned* const here = head;
        // Downwards from the block, never upwards: the same return address is
        // left lying in our own frame by the previous call from the same site,
        // and a search that starts deep finds that stale copy first. It did --
        // the answer was 0x0087C215, the SEH handler this very prologue pushes.
        for (int back = 1; back <= 64; ++back) {
            if (here[-back] != from) {
                continue;
            }
            const unsigned* const args = here - back + 1;
            made.pair[0] = args[0x400 / 4];
            made.pair[1] = args[0x404 / 4];
            break;
        }
    }

    g_ring_at = (g_ring_at + 1u) % kRing;
}

void NoteBody(const void* body) {
    if (!g_on || body == nullptr) {
        return;
    }
    // The table is the whole test: RBVehicle::RBVehicle (0x006B7AD0) is the
    // only writer of 0x008AC938, so a body carrying it is a car and anything
    // else is not one.
    if (*static_cast<const unsigned*>(body) != kRBVehicleTable) {
        return;
    }
    // The due date is asked BEFORE the duplicate is dropped. Asked after, it
    // is never reached at all once every car standing here is already in the
    // list: each further call leaves through the loop below, and the census
    // then prints only when a body it has not seen turns up. The first run
    // printed six times in two minutes instead of forty.
    const unsigned now = Elapsed();
    if (now >= g_census_due) {
        g_census_due = now + kCensusEvery;
        TellCensus();
    }

    const unsigned at = reinterpret_cast<unsigned>(body);
    for (unsigned i = 0; i < g_cars_at; ++i) {
        if (g_cars[i] == at) {
            return;
        }
    }
    if (g_cars_at < kCarsWatched) {
        g_cars[g_cars_at] = at;
        ++g_cars_at;
    } else {
        ++g_cars_missed;
    }
}

}  // namespace nfs

