#include "game/world/roads/road_continuation.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::world {
math::Calculation RoadChoiceDot(const float* a, const float* b) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        using math::Calculation;
        using math::RoundCalculation;
        const Calculation xy = RoundCalculation<Real>(RoundCalculation<Real>(Calculation(a[0]) * b[0]) +
                                                      RoundCalculation<Real>(Calculation(a[1]) * b[1]));
        return RoundCalculation<Real>(xy + RoundCalculation<Real>(Calculation(a[2]) * b[2]));
    });
}
math::Calculation RoadChoiceDeviation(const float* a, const float* b, float target) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        using math::Calculation;
        using math::RoundCalculation;
        const Calculation yx = RoundCalculation<Real>(RoundCalculation<Real>(Calculation(a[1]) * b[1]) +
                                                      RoundCalculation<Real>(Calculation(a[0]) * b[0]));
        const Calculation dot = RoundCalculation<Real>(yx + RoundCalculation<Real>(Calculation(a[2]) * b[2]));
        return std::fabs(RoundCalculation<Real>(dot - Calculation(target)));
    });
}
math::Calculation RoadChoiceSquare(const float* v) { return RoadChoiceDot(v, v); }
float RoadChoiceBudget(float budget, unsigned short length, float scale) {
    return math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(budget) - math::IntegerFloatProduct<Real>(length, scale)));
    });
}
} // namespace nfs::world
#if defined(__x86_64__)
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_navigator_placement.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/random.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
namespace nfs::world {
namespace {
using math::Calculation;
using math::StoreCalculation32;
template <class T> T Read(const void* source, unsigned offset = 0) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(source) + offset, sizeof(value));
    return value;
}
struct Context {
    WRoadNav& nav;
    const RoadProfileSource& source;
    explicit Context(WRoadNav& nav) : nav(nav), source(nav.movementBindings->sampling.road) {}
    const unsigned char* Nodes() const { return source.records.nodes(source.records.context); }
    const unsigned char* Roads() const {
        return nav.movementBindings->continuation->roads(source.records.context);
    }
    const unsigned char* Node(unsigned i) const { return Nodes() + i * 32u; }
    const unsigned char* Segment(int i) const {
        return source.records.segments(source.records.context) + std::ptrdiff_t(i) * 22;
    }
    const unsigned char* Attached(const unsigned char* node, unsigned short exclude) const {
        const unsigned count = Read<unsigned char>(node, 16);
        const auto* table = source.records.segments(source.records.context);
        for (unsigned i = 0; i < count; ++i) {
            const auto* segment = table + Read<unsigned short>(node, 18 + i * 2) * 22u;
            if (Read<unsigned short>(segment, 8) != exclude && !(Read<unsigned char>(segment, 10) & 1))
                return segment;
        }
        return nullptr;
    }
    const RoadLaneProfile* Profile(const unsigned char* node) const {
        if (node) {
            const short i = Read<short>(node, 14);
            if (i >= 0)
                return reinterpret_cast<const RoadLaneProfile*>(source.profiles(source.records.context) +
                                                                unsigned(i) * 64u);
        }
        return source.fallback;
    }
    const RoadLaneProfile* EndProfile(const void* segment, unsigned end) const {
        return Profile(Node(Read<unsigned short>(segment, end * 2)));
    }
    unsigned Reversed(const void* segment, unsigned end) const {
        return (Read<unsigned short>(segment, 10) >> (end ? 9 : 10)) & 1u;
    }
    const unsigned char* Other(const void* segment, const unsigned char* node) const {
        const auto* first = Node(Read<unsigned short>(segment));
        return node == first ? Node(Read<unsigned short>(segment, 2)) : first;
    }
    unsigned char Shortcut() const {
        if (!nav.field_50)
            return 0xff;
        const auto* candidate = Segment(nav.segmentIndex);
        if (Read<unsigned char>(candidate, 10) & 1) {
            unsigned side = static_cast<unsigned char>(nav.segmentEnd);
            const auto* first = Node(Read<unsigned short>(candidate));
            const auto* second = Node(Read<unsigned short>(candidate, 2));
            const unsigned char* sides[2] = {first, second};
            candidate = Attached(sides[side], static_cast<unsigned short>(nav.segmentIndex));
            if (!candidate || !(Read<unsigned char>(candidate, 10) & 0x80))
                candidate = Attached(sides[side ^ 1u], static_cast<unsigned short>(nav.segmentIndex));
        }
        if (!candidate || !(Read<unsigned char>(candidate, 10) & 0x80))
            return 0xff;
        const int road = Read<short>(candidate, 6);
        if (road == -1)
            return 0xff;
        return Read<unsigned char>(Roads() + road * 8, 4);
    }
};
template <class Real> Calculation R(Calculation value) { return math::RoundCalculation<Real>(value); }
unsigned LaneWord(const RoadLaneProfile* p, int lane) { return Read<unsigned>(p, 4 + unsigned(lane) * 4); }
int Centre(unsigned word) { return std::bit_cast<int>(word) >> 18; }
int Width(unsigned word) { return std::bit_cast<int>(word << 14) >> 18; }
bool Allowed(unsigned word, unsigned mask) { return (mask & (1u << (word & 15))) != 0; }
void Negate(float* v) {
    for (unsigned i = 0; i < 3; ++i)
        v[i] = StoreCalculation32(-Calculation(v[i]));
}
bool ShortcutDecision(Context& c, int number, unsigned& drawn, unsigned& won) {
    if (number == 255)
        return true;
    const int mode = c.nav.field_7c;
    if (mode == 4)
        return number == c.Shortcut();
    if (mode != 2)
        return true;
    const unsigned bit = 1u << (unsigned(number) & 31u);
    if (drawn & bit)
        return (won & bit) != 0;
    const auto* q = c.nav.movementBindings->continuation->shortcuts;
    if (!q || !q->hasRace(q->context))
        return true;
    const float weight = c.nav.vehicle ? q->vehicleWeight(q->context, c.nav) : 0.0f;
    auto portion = [](float value) {
        return math::WithPrecision([&]<class Real>() {
            return value > 1 ? StoreCalculation32(R<Real>(Calculation(value) * Calculation(.01f))) : value;
        });
    };
    const float low = portion(q->low(q->context, number)), high = portion(q->high(q->context, number));
    const Calculation against = math::RandomScaled(1);
    const Calculation mixed = math::WithPrecision([&]<class Real>() -> Calculation {
        return R<Real>(R<Real>(R<Real>(Calculation(high) - Calculation(low)) * Calculation(weight)) +
                       Calculation(low));
    });
    const bool answer = mixed > against;
    if (answer)
        won |= bit;
    drawn |= bit;
    return answer;
}
} // namespace
math::Calculation SnapRoadOffset(WRoadNav& nav, float offset, int segment, int end) {
    Context c(nav);
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const int type = static_cast<int>(nav.laneType);
        const bool side = type == 3 || type == 4;
        const int direction = static_cast<signed char>(end);
        const auto* record = c.Segment(segment);
        const auto* profile = c.EndProfile(record, unsigned(direction));
        const bool bit = c.Reversed(record, unsigned(direction)) != 0;
        float best = 1000, bestAt = 0;
        int chosen = -1;
        bool ahead = false, behind = false;
        const bool flipFirst = (direction > 0) != bit, flipSecond = (!(direction > 0)) != bit;
        const unsigned mask = nav.movementBindings->laneMask(c.source.records.context, nav.laneType);
        auto scan = [&](bool flip, bool opposite) {
            int count = flip ? int(profile->count) - profile->middle : profile->middle;
            int up = profile->middle, down = int(profile->middle) - 1;
            while (count-- > 0) {
                const int lane = flip ? std::min(up, int(profile->count) - 1) : std::max(down, 0);
                const unsigned word = LaneWord(profile, lane);
                if (Allowed(word, mask)) {
                    Calculation centre = math::IntegerFloatProduct<Real>(
                        Centre(word), c.source.laneScale(c.source.records.context));
                    if (opposite)
                        centre = -centre;
                    const float at = StoreCalculation32(centre),
                                distance = StoreCalculation32(R<Real>(centre - Calculation(offset)));
                    const Calculation low = -Calculation(best);
                    const Calculation kept = Calculation(distance) > low ? Calculation(distance) : low;
                    const Calculation clamped = Calculation(best) < kept ? Calculation(best) : kept;
                    if (Calculation(distance) == clamped) {
                        chosen = lane;
                        if (opposite)
                            behind = true;
                        else
                            ahead = true;
                        bestAt = at;
                        best = std::fabs(distance);
                    }
                }
                ++up;
                --down;
            }
        };
        scan(flipFirst, false);
        if (!side && type != 6 && type != 0 && type != 2 && ahead)
            return bestAt;
        scan(flipSecond, true);
        if ((!side && type != 0) || chosen < 0)
            return bestAt;
        const unsigned word = LaneWord(profile, chosen);
        Calculation centre =
            math::IntegerFloatProduct<Real>(Centre(word), c.source.laneScale(c.source.records.context));
        if (behind)
            centre = -centre;
        const Calculation width =
            math::IntegerFloatProduct<Real>(Width(word), c.source.laneScale(c.source.records.context));
        const float shifted = StoreCalculation32(R<Real>(Calculation(offset) - centre));
        const float half = StoreCalculation32(R<Real>(Calculation(.5f) * width));
        const Calculation low = R<Real>(width * Calculation(-.5f));
        const Calculation kept = Calculation(shifted) > low ? Calculation(shifted) : low;
        const Calculation inside = Calculation(half) < kept ? Calculation(half) : kept;
        const int total = profile->count;
        const int start = flipSecond ? total - chosen - 1 : chosen;
        int lo = start, hi = start;
        if (lo > 0) {
            const unsigned runs =
                nav.movementBindings->continuation->laneRunMask(c.source.records.context, nav.laneType);
            int j = lo - 1;
            do {
                const int lane = flipSecond ? total - j - 1 : j;
                if (!Allowed(LaneWord(profile, lane), runs))
                    break;
                --lo;
                --j;
            } while (lo > 0);
        }
        if (hi < total - 1) {
            const unsigned runs =
                nav.movementBindings->continuation->laneRunMask(c.source.records.context, nav.laneType);
            do {
                const int lane = flipSecond ? total - hi - 2 : hi + 1;
                if (!Allowed(LaneWord(profile, lane), runs))
                    break;
                ++hi;
            } while (hi < total - 1);
        }
        const int split = flipSecond ? total - profile->middle : profile->middle;
        const int hiLane = flipSecond ? total - hi - 1 : hi;
        Calculation outer = math::IntegerFloatProduct<Real>(Centre(LaneWord(profile, hiLane)),
                                                            c.source.laneScale(c.source.records.context));
        if (hi < split)
            outer = -outer;
        const Calculation hiWidth = math::IntegerFloatProduct<Real>(
            Width(LaneWord(profile, hiLane)), c.source.laneScale(c.source.records.context));
        outer = R<Real>(outer + R<Real>(hiWidth * Calculation(.5f)));
        const int loLane = flipSecond ? total - lo - 1 : lo;
        Calculation inner = math::IntegerFloatProduct<Real>(Centre(LaneWord(profile, loLane)),
                                                            c.source.laneScale(c.source.records.context));
        if (lo < split)
            inner = -inner;
        const Calculation margin = R<Real>(Calculation(nav.field_88) + Calculation(1.5f));
        const float upper = StoreCalculation32(R<Real>(outer - margin));
        const Calculation loWidth = math::IntegerFloatProduct<Real>(
            Width(LaneWord(profile, loLane)), c.source.laneScale(c.source.records.context));
        const float lower =
            StoreCalculation32(R<Real>(R<Real>(inner - R<Real>(loWidth * Calculation(.5f))) + margin));
        Calculation answer = R<Real>(centre + inside);
        if (!(answer > Calculation(lower)))
            answer = lower;
        if (Calculation(upper) < answer)
            return upper;
        return answer;
    });
}
int RightMostRoadTrafficEntrance(WRoadNav& nav, unsigned nodeIndex, unsigned arrivalIndex) {
    Context c(nav);
    const auto* node = c.Node(nodeIndex);
    const unsigned count = Read<unsigned char>(node, 16);
    if (count <= 2)
        return -1;
    const auto* arrival = c.Segment(static_cast<int>(arrivalIndex));
    const bool flips = nodeIndex != Read<unsigned short>(arrival);
    const unsigned flags = Read<unsigned short>(arrival, 10);
    auto lanes = [&](const unsigned char* at, bool flip) {
        const unsigned direction = unsigned(!flip) ^ ((flags >> (flip ? 9 : 10)) & 1u);
        // This original helper directly indexes the profile (no fallback).
        const short index = Read<short>(at, 14);
        const auto* p = reinterpret_cast<const RoadLaneProfile*>(c.source.profiles(c.source.records.context) +
                                                                 std::ptrdiff_t(index) * 64);
        return RoadLaneProfile::TrafficLaneCount(p, static_cast<unsigned char>(direction));
    };
    if (lanes(node, flips) <= 0)
        return -1;
    float direction[2];
    math::WithPrecision([&]<class Real>() {
        const int x = Read<signed char>(arrival, flips ? 16 : 19),
                  z = Read<signed char>(arrival, flips ? 18 : 21);
        const float scale = flips ? -1.f / 127.f : 1.f / 127.f;
        direction[0] = StoreCalculation32(math::IntegerFloatProduct<Real>(x, scale));
        direction[1] = StoreCalculation32(math::IntegerFloatProduct<Real>(z, scale));
    });
    if (flips) {
        direction[0] = StoreCalculation32(-Calculation(direction[0]));
        direction[1] = StoreCalculation32(-Calculation(direction[1]));
    }
    int best = -1;
    float bestX = 0, bestZ = 0, bestCross = 0;
    bool first = true;
    for (unsigned i = 0; i < count; ++i) {
        const unsigned neighbour = Read<unsigned short>(node, 18 + i * 2);
        if (neighbour == arrivalIndex)
            continue;
        const auto* segment = c.Segment(static_cast<int>(neighbour));
        const auto* other = c.Other(segment, node);
        if (!lanes(other, nodeIndex != Read<unsigned short>(segment, 2)))
            continue;
        math::WithPrecision([&]<class Real>() {
            const float dx =
                StoreCalculation32(R<Real>(Calculation(Read<float>(other)) - Calculation(Read<float>(node))));
            const float dz = StoreCalculation32(
                R<Real>(Calculation(Read<float>(other, 8)) - Calculation(Read<float>(node, 8))));
            volatile float dy = StoreCalculation32(
                R<Real>(Calculation(Read<float>(other, 4)) - Calculation(Read<float>(node, 4))));
            (void)dy;
            const float cross = StoreCalculation32(
                R<Real>(R<Real>(Calculation(dx) * direction[1]) - R<Real>(Calculation(dz) * direction[0])));
            bool take = first;
            if (!take) {
                const Calculation turn =
                    R<Real>(R<Real>(Calculation(dz) * bestX) - R<Real>(Calculation(bestZ) * dx));
                const bool near = cross >= 0, turns = turn >= 0, previousFar = bestCross < 0;
                take = previousFar ? (near || turns) : (near && turns);
            }
            if (take) {
                first = false;
                bestCross = cross;
                bestX = dx;
                bestZ = dz;
                best = static_cast<int>(neighbour);
            }
        });
    }
    return best;
}
unsigned ChooseRoadNeighbour(WRoadNav& nav, const float* heading, float* offset, signed char* end,
                             signed char* fresh) {
    Context c(nav);
    *fresh = 1;
    const int side = static_cast<signed char>(nav.segmentEnd);
    const unsigned short here = static_cast<unsigned short>(nav.segmentIndex);
    const auto* own = c.Segment(nav.segmentIndex);
    const auto* start = c.Node(Read<unsigned short>(own, unsigned(side) * 2));
    unsigned short chosen = here;
    bool exhausted = false;
    if (nav.navigationMode == 3) {
        bool carried = false;
        if (nav.pathSegments) {
            unsigned i = 0;
            if (nav.field_2e0 > 0)
                while (int(std::bit_cast<short>(here)) != int(nav.pathSegments[i])) {
                    ++i;
                    if (static_cast<int>(i) >= nav.field_2e0)
                        break;
                }
            ++i;
            if (static_cast<int>(i) >= nav.field_2e0)
                exhausted = true;
            else {
                const unsigned next = nav.pathSegments[i];
                const auto* record = c.Segment(static_cast<int>(next));
                const auto* first = c.Node(Read<unsigned short>(record));
                const auto* second = c.Node(Read<unsigned short>(record, 2));
                const bool firstEnd = start == first;
                if (firstEnd || start == second) {
                    *end = static_cast<signed char>(firstEnd);
                    chosen = static_cast<unsigned short>(next);
                } else {
                    *end ^= 1;
                    *fresh = 0;
                }
                carried = true;
            }
        }
        if (!carried) {
            if (nav.field_7c == 3)
                return chosen;
            nav.navigationMode = 2;
        }
    }
    if (nav.navigationMode == 2) {
        float wanted[3];
        std::memcpy(wanted, heading, 12);
        math::NormaliseIntoGated(wanted, wanted);
        const auto* found = c.Attached(start, static_cast<unsigned short>(nav.segmentIndex));
        if (Read<unsigned char>(start, 16) <= 1 || (!found && (Read<unsigned char>(own, 10) & 1))) {
            *end ^= 1;
            *fresh = 0;
        } else if (found) {
            chosen = Read<unsigned short>(found, 8);
            *end = static_cast<signed char>(start == c.Node(Read<unsigned short>(found)));
        } else {
            unsigned drawn = 0, won = 0;
            const unsigned char shortcut = c.Shortcut();
            if (shortcut != 0xff)
                drawn = won = 1u << (shortcut & 31u);
            float limit = 2;
            const bool random = nav.movementBindings->continuation->randomHeading(c.source.records.context);
            const float target = random ? StoreCalculation32(math::RandomScaled(1)) : 1;
            for (unsigned i = 0; i < Read<unsigned char>(start, 16); ++i) {
                const unsigned code = Read<unsigned short>(start, 18 + i * 2);
                if (int(code) == nav.segmentIndex)
                    continue;
                const auto* link = c.Segment(static_cast<int>(code));
                const int kind = nav.field_7c;
                const bool narrow = kind != 0 && kind != 5;
                const bool turning = kind == 2 || kind == 4 || kind == 3 || kind == 6;
                float deviation = 0, budget = 100;
                const unsigned char* node = start;
                unsigned steps = 0;
                bool ready = false;
                for (;;) {
                    const unsigned flags = Read<unsigned short>(link, 10);
                    if ((narrow || turning) && (((flags >> 12) & 1u) | (turning ? ((flags >> 13) & 1u) : 0)))
                        break;
                    const bool atFirst = node == c.Node(Read<unsigned short>(link));
                    if (nav.field_51 && (!(flags & 0x8000u) || ((flags >> 2) & 1u) != unsigned(atFirst)))
                        break;
                    if (nav.field_52 && (Read<unsigned char>(link, 10) & 2u))
                        break;
                    if (nav.field_53 && ((((~(flags >> 5)) ^ (flags >> 1)) & 1u) == 0))
                        break;
                    if (Read<unsigned char>(link, 10) & 0x80u) {
                        const int marker = Read<short>(link, 6);
                        const unsigned number = Read<unsigned char>(c.Roads() + marker * 8, 4);
                        if (!ShortcutDecision(c, static_cast<int>(number), drawn, won))
                            break;
                    }
                    float along[3];
                    RoadSegmentDirection(c.source.records, link, along);
                    if (!atFirst)
                        Negate(along);
                    math::NormaliseIntoGated(along, along);
                    const Calculation turn = RoadChoiceDeviation(wanted, along, target);
                    if (turn > deviation)
                        deviation = StoreCalculation32(turn);
                    if (deviation >= limit)
                        break;
                    budget = RoadChoiceBudget(budget, Read<unsigned short>(link, 4),
                                              c.source.lengthScale(c.source.records.context));
                    if (steps > 0 && budget <= 0) {
                        ready = true;
                        break;
                    }
                    const auto* other = c.Other(link, node);
                    const auto* onward = c.Attached(other, Read<unsigned short>(link, 8));
                    if (!onward) {
                        ready = steps != 0;
                        break;
                    }
                    if (other != c.Node(Read<unsigned short>(onward)) &&
                        (Read<unsigned char>(onward, 10) & 0x40u))
                        break;
                    if (exhausted) {
                        ready = true;
                        break;
                    }
                    link = onward;
                    node = other;
                    ++steps;
                    if (steps >= 20) {
                        ready = true;
                        break;
                    }
                }
                if (ready && link && limit > deviation) {
                    const short taken = Read<short>(start, 18 + i * 2);
                    limit = deviation;
                    chosen = static_cast<unsigned short>(taken);
                    *end = static_cast<signed char>(start == c.Node(Read<unsigned short>(c.Segment(taken))));
                }
            }
            if (chosen == static_cast<unsigned short>(nav.segmentIndex)) {
                *end ^= 1;
                *fresh = 0;
            }
        }
    }
    const short selected = std::bit_cast<short>(chosen);
    const int direction = *end;
    const float carried = StoreCalculation32(SnapRoadOffset(nav, nav.laneOffset, selected, direction));
    *offset = carried;
    return chosen;
}
unsigned ChooseRoadTraffic(WRoadNav& nav, const float* heading, float* offset, signed char* end,
                           signed char* fresh) {
    Context c(nav);
    const unsigned short here = static_cast<unsigned short>(nav.segmentIndex);
    const auto* own = c.Segment(nav.segmentIndex);
    const int facing = static_cast<signed char>(nav.segmentEnd);
    const auto* start = c.Node(Read<unsigned short>(own, unsigned(facing) * 2));
    const auto* profile = c.Profile(start);
    const unsigned ownFlags = Read<unsigned short>(own, 10);
    const unsigned reverse = ((ownFlags >> (facing == 0 ? 10 : 9)) & 1u) ^ unsigned(facing == 1);
    unsigned ordinal = 0, seen = 0;
    int lane = static_cast<unsigned char>(nav.field_2c1);
    const int span = reverse ? int(profile->count) - profile->middle : profile->middle;
    int up = profile->middle, down = int(profile->middle) - 1;
    for (int left = span; left > 0; --left, ++up, --down) {
        const int index = reverse ? std::min(up, int(profile->count) - 1) : std::max(down, 0);
        if ((LaneWord(profile, index) & 15u) == 1) {
            if (static_cast<signed char>(lane) == index)
                ordinal = seen;
            ++seen;
        }
    }
    const unsigned fanout = Read<unsigned char>(start, 16);
    unsigned short chosen = here;
    const auto* other = c.Attached(start, here);
    if (fanout <= 1)
        chosen = Read<unsigned short>(own, 8);
    else if (other) {
        const bool atStart = start == c.Node(Read<unsigned short>(other));
        chosen = Read<unsigned short>(other, 8);
        *end = static_cast<signed char>(atStart);
        const unsigned flags = Read<unsigned short>(other, 10);
        const auto* farProfile = c.EndProfile(other, unsigned(atStart));
        const unsigned direction = ((flags >> (atStart ? 9 : 10)) & 1u) ^ unsigned(atStart);
        lane = farProfile->NthTrafficLane(static_cast<int>(ordinal), static_cast<unsigned char>(direction));
    } else if (RoadChoiceSquare(heading) > .01f) {
        float best = -1, arrivalWord = -1;
        for (unsigned i = 0; i < Read<unsigned char>(start, 16); ++i) {
            const unsigned index = Read<unsigned short>(start, 18 + i * 2);
            const auto* record = c.Segment(static_cast<int>(index));
            if (Read<unsigned short>(record, 8) == static_cast<unsigned short>(nav.segmentIndex) ||
                (Read<unsigned char>(record, 10) & 2))
                continue;
            const auto* far = c.Other(record, start);
            const auto* beyond = c.Attached(far, 0xffff);
            if (!beyond || (Read<unsigned char>(beyond, 10) & 2))
                continue;
            const bool turn = far != c.Node(Read<unsigned short>(beyond));
            float direction[3];
            RoadSegmentDirection(c.source.records, beyond, direction);
            if (turn)
                Negate(direction);
            math::NormaliseIntoGated(direction, direction);
            const Calculation dot = RoadChoiceDot(direction, heading);
            if (dot >= Calculation(best)) {
                best = StoreCalculation32(dot);
                chosen = static_cast<unsigned short>(index);
                const short beyondCode = Read<short>(beyond, 8);
                arrivalWord = StoreCalculation32(Calculation(beyondCode));
                *end = static_cast<signed char>(
                    start == c.Node(Read<unsigned short>(c.Segment(std::bit_cast<short>(chosen)))));
            }
        }
        if (arrivalWord != -1.f) {
            const int at = *end;
            const auto* record = c.Segment(std::bit_cast<short>(chosen));
            const unsigned nodeIndex = Read<unsigned short>(record, unsigned(at) * 2);
            const auto* selected = c.Profile(c.Node(nodeIndex));
            const unsigned mark = (Read<unsigned short>(record, 10) >> (at ? 9 : 10)) & 1u;
            const int arrival = math::IntegerConversion::ToInt32FromFloat(arrivalWord);
            const int reached = RightMostRoadTrafficEntrance(nav, nodeIndex, static_cast<unsigned>(arrival));
            if (std::bit_cast<short>(chosen) == reached)
                lane = RoadLaneProfile::ReverseTrafficLane(selected, std::bit_cast<int>(seen - ordinal - 1u),
                                                           mark ^ unsigned(at == 1));
            else
                lane = selected->NthTrafficLane(static_cast<int>(ordinal),
                                                static_cast<unsigned char>(mark ^ unsigned(at == 1)));
        }
    } else {
        struct Candidate {
            int lane;
            unsigned end;
            unsigned index;
            bool skip;
        };
        std::array<Candidate, 7> candidates;
        unsigned count = 0;
        for (unsigned i = 0; i < fanout; ++i) {
            const unsigned index = Read<unsigned short>(start, 18 + i * 2);
            if (index == unsigned(static_cast<int>(nav.segmentIndex)))
                continue;
            const auto* record = c.Segment(static_cast<int>(index));
            if (Read<unsigned char>(record, 10) & 2)
                continue;
            const unsigned secondIndex = Read<unsigned short>(record, 2);
            const auto* far = c.Other(record, start);
            const auto* beyond = c.Attached(far, 0xffff);
            if (!beyond)
                continue;
            const unsigned flags = Read<unsigned short>(beyond, 10);
            if (flags & 2u)
                continue;
            if (far != c.Node(Read<unsigned short>(beyond)) && (flags & 0x40u))
                continue;
            const int nodeCode = Read<short>(start, 12);
            const unsigned turned = unsigned(nodeCode != static_cast<int>(secondIndex));
            const unsigned reversed = c.Reversed(record, turned);
            const auto* selected = c.EndProfile(record, turned);
            const int lanes =
                RoadLaneProfile::TrafficLaneCount(selected, static_cast<unsigned char>(reversed ^ turned));
            if (lanes == 0)
                continue;
            const int reached =
                RightMostRoadTrafficEntrance(nav, static_cast<unsigned>(int(Read<short>(far, 12))),
                                             static_cast<unsigned>(int(Read<short>(beyond, 8))));
            Candidate candidate;
            candidate.end = turned;
            candidate.index = index;
            if (static_cast<int>(index) == reached) {
                const int spare = std::bit_cast<int>(static_cast<unsigned>(lanes) - ordinal - 1u);
                candidate.skip = spare > 0;
                candidate.lane = RoadLaneProfile::DirectionalTrafficLane(
                    selected, spare, static_cast<unsigned char>(turned),
                    static_cast<unsigned char>(reversed));
            } else {
                candidate.skip = false;
                candidate.lane =
                    selected->NthTrafficLane(static_cast<int>(ordinal), static_cast<unsigned char>(turned),
                                             static_cast<unsigned char>(reversed));
            }
            candidates[count++] = candidate;
        }
        if (count > 0) {
            unsigned picked = 0;
            if (count > 1) {
                picked = math::RandomBelow(count);
                if (candidates[picked].skip)
                    picked = (picked + 1) % count;
            }
            const auto& candidate = candidates[picked];
            lane = candidate.lane;
            *end = static_cast<signed char>(candidate.end);
            chosen = static_cast<unsigned short>(candidate.index);
        }
    }
    if (chosen == static_cast<unsigned short>(nav.segmentIndex)) {
        *fresh = 1;
        return chosen;
    }
    if (static_cast<signed char>(lane) < 0)
        lane = 0;
    nav.field_2c3 = static_cast<signed char>(lane);
    nav.field_2c1 = static_cast<signed char>(lane);
    const auto* record = c.Segment(std::bit_cast<short>(chosen));
    const auto* far = c.Other(record, start);
    const int profileIndex = Read<short>(far, 14);
    const auto* selected = reinterpret_cast<const RoadLaneProfile*>(
        c.source.profiles(c.source.records.context) + std::ptrdiff_t(profileIndex) * 64);
    const int width = Centre(LaneWord(selected, static_cast<signed char>(lane)));
    *offset = math::WithPrecision([&]<class Real>() {
        return StoreCalculation32(
            math::IntegerFloatProduct<Real>(width, c.source.laneScale(c.source.records.context)));
    });
    *fresh = 1;
    return chosen;
}
math::Calculation WRoadNav::SnapForSegment(unsigned word, int segment, int end) {
    return SnapRoadOffset(*this, std::bit_cast<float>(word), segment, end);
}
math::Calculation WRoadNav::Snap(unsigned word) {
    return SnapForSegment(word, segmentIndex, static_cast<signed char>(segmentEnd));
}
unsigned char WRoadNav::GetShortcutNumber() { return Context(*this).Shortcut(); }
} // namespace nfs::world
#endif
