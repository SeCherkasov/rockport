#include "game/world/roads/road_path_search.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
#include <cstdint>

namespace nfs::world {
namespace {
template <class T> T Read(const unsigned char* record, unsigned offset) {
    T value;
    __builtin_memcpy(&value, record + offset, sizeof(value));
    return value;
}
struct SearchNode {
    short parent;
    short incoming;
    short road;
    unsigned short cost;
    unsigned short estimate;
};
class Search {
    const RoadSearchSource& source;
    const RoadSearchRequest& request;
    RoadSearchResult& result;
    std::vector<SearchNode> nodes;
    std::vector<int> free;
    std::vector<int> open;
    std::vector<int> closed;
    unsigned entered = 0, left = 0;
    int terminal = -1;

    const unsigned char* Node(int index) const {
        return source.records.nodes(source.records.context) + index * 32;
    }
    const unsigned char* Segment(int index) const {
        return source.records.segments(source.records.context) + index * 22;
    }
    unsigned char Shortcut(const unsigned char* segment) const {
        if ((Read<unsigned char>(segment, 0xa) & 0x80u) == 0)
            return 0xff;
        const short road = Read<short>(segment, 6);
        if (road == -1)
            return 0xff;
        return Read<unsigned char>(source.roads(source.records.context) + road * 8, 4);
    }
    float Reach(const unsigned char* from) const {
        return math::WithPrecision([&]<class Real> {
            const Real x = Real(Read<float>(from, 0)) - request.target[0];
            const Real y = Real(Read<float>(from, 4)) - request.target[1];
            const Real z = Real(Read<float>(from, 8)) - request.target[2];
            const float square = static_cast<float>((x * x + y * y) + z * z);
            return static_cast<float>(math::SquareRootRaw(square));
        });
    }
    unsigned short Quantize(float value) const {
        return math::WithPrecision([&]<class Real> {
            const Real scaled = Real(value) / source.costQuantum + 0.5f;
            return static_cast<unsigned short>(math::IntegerConversion::ToInt32(scaled));
        });
    }
    int Allocate(int parent, const unsigned char* road, int incoming, float cost, float estimate) {
        const int slot = free.back();
        free.pop_back();
        nodes[slot] = {static_cast<short>(parent), static_cast<short>(incoming), Read<short>(road, 0xc),
                       Quantize(cost), Quantize(estimate)};
        return slot;
    }
    void Insert(int slot) {
        // 764F80/772350: descending score order, inserting after equal scores.
        // Expansion takes the tail, so the newest equal-score node wins.
        const auto before = math::WithPrecision([&]<class Real> {
            const SearchNode& value = nodes[slot];
            const Real score =
                Real(value.estimate) * source.costQuantum + Real(value.cost) * source.costQuantum;
            return std::find_if(open.begin(), open.end(), [&](int item) {
                const SearchNode& other = nodes[item];
                const Real otherScore =
                    Real(other.estimate) * source.costQuantum + Real(other.cost) * source.costQuantum;
                return otherScore < score;
            });
        });
        open.insert(before, slot);
    }
    int Find(const std::vector<int>& ring, const unsigned char* road, int link) const {
        for (int index : ring) {
            const SearchNode& value = nodes[index];
            if (Node(value.road) == road && value.incoming == link)
                return index;
        }
        return -1;
    }
    bool NoDearer(int slot, float cost) const {
        return math::WithPrecision(
            [&]<class Real> { return Real(nodes[slot].cost) * source.costQuantum <= Real(cost); });
    }
    void Release(std::vector<int>& ring, int slot) {
        ring.erase(std::find(ring.begin(), ring.end(), slot));
        free.push_back(slot);
    }
    bool Visible(const unsigned char* road, const unsigned char* segment) {
        const unsigned mode = request.mode;
        if (mode > 6u || mode == 1u || mode == 5u)
            return true;
        const unsigned flags = Read<unsigned short>(segment, 0xa);
        const bool forward = Read<short>(road, 0xc) == Read<unsigned short>(segment, 0);
        if (mode == 0u)
            return (flags & 0x40u) == 0u || forward;
        if (mode == 2u && (flags & 0x80u) != 0u &&
            !request.allowShortcut(request.shortcutContext, Shortcut(segment), entered, left))
            return false;
        if (mode == 4u && (flags & 0x80u) != 0u &&
            Shortcut(segment) != Shortcut(Segment(request.sourceSegment)))
            return false;
        if (mode == 6u && (flags & 0x80u) != 0u && request.allowedShortcuts[Shortcut(segment)] == 0u)
            return false;
        return (flags & 0x3000u) == 0u && ((flags & 0x40u) == 0u || forward);
    }
    void Relax(int current, const unsigned char* road, int link) {
        const SearchNode snapshot = nodes[current];
        if (link == snapshot.incoming)
            return;
        const unsigned char* record = Segment(link);
        if ((Read<unsigned char>(Segment(snapshot.incoming), 0xa) & 1u) != 0u &&
            (Read<unsigned char>(record, 0xa) & 1u) != 0u && request.mode != 0u)
            return;
        if (!Visible(road, record))
            return;
        const int length = Read<unsigned short>(record, 4);
        const unsigned char* ends = Segment(link);
        const unsigned char* first = Node(Read<unsigned short>(ends, 0));
        const unsigned char* last = Node(Read<unsigned short>(ends, 2));
        const float cost = math::WithPrecision([&]<class Real> {
            return static_cast<float>(Real(length) * source.lengthScale(source.records.context) +
                                      Real(snapshot.cost) * source.costQuantum);
        });
        const unsigned char* far = road == first ? last : first;
        const int opened = Find(open, far, link);
        if (opened != -1 && NoDearer(opened, cost))
            return;
        const int shut = Find(closed, far, link);
        if (shut != -1 && NoDearer(shut, cost))
            return;
        if (opened != -1)
            Release(open, opened);
        if (shut != -1)
            Release(closed, shut);
        const float estimate = Reach(far);
        Insert(Allocate(current, far, link, cost, estimate));
    }
    void Publish() {
        int depth = 0;
        for (int at = terminal; at >= 0; at = nodes[at].parent)
            ++depth;
        int tail = terminal;
        while (tail >= 0 && depth > 510) {
            tail = nodes[tail].parent;
            --depth;
        }
        bool abandon = request.mode == 6;
        unsigned char standingEnd = request.sourceEnd;
        const auto reverse = [&] {
            const unsigned char nextEnd = request.reverseSource != nullptr
                                              ? request.reverseSource(request.reverseContext)
                                              : standingEnd ^ 1u;
            if (nextEnd != standingEnd)
                result.reversed = !result.reversed;
            standingEnd = nextEnd;
        };
        if (depth > 0) {
            result.navigationMode = 3;
            if (request.publishRoute != nullptr)
                request.publishRoute(request.reverseContext, 3, -1, nullptr);
            abandon = false;
            const bool facingAway =
                request.sourceSegment == request.targetSegment && math::WithPrecision([&]<class Real> {
                    const Real x = Real(request.target[0]) - request.position[0];
                    const Real y = Real(request.target[1]) - request.position[1];
                    const Real z = Real(request.target[2]) - request.position[2];
                    return (z * request.direction[2] + y * request.direction[1]) + x * request.direction[0] <
                           Real(0.0f);
                });
            if (request.sourceSegment == request.targetSegment && facingAway) {
                abandon = request.mode == 6;
                reverse();
            }
        }
        result.path.resize(depth);
        if (request.publishRoute != nullptr)
            request.publishRoute(request.reverseContext, -1, depth, result.path.data());
        while (tail >= 0 && depth > 0) {
            const SearchNode& value = nodes[tail];
            result.path[--depth] = static_cast<unsigned short>(value.incoming);
            if (value.incoming == request.sourceSegment) {
                const unsigned short standing =
                    Read<unsigned short>(Segment(value.incoming), standingEnd * 2u);
                if (Node(value.road) != Node(standing)) {
                    abandon = request.mode == 6;
                    reverse();
                }
            }
            tail = value.parent;
        }
        if (request.mode == 3 && result.status != 1u) {
            result.path.clear();
            if (request.publishRoute != nullptr)
                request.publishRoute(request.reverseContext, -1, 0, result.path.data());
        }
        if (request.mode == 6) {
            for (std::size_t i = 0; i < result.path.size(); ++i)
                if (std::find(result.path.begin(), result.path.begin() + i, result.path[i]) !=
                    result.path.begin() + i)
                    abandon = true;
        }
        if (abandon) {
            result.path.clear();
            result.status = 3;
            result.navigationMode = 2;
            result.travelledCost = result.estimatedCost = 0;
            if (request.publishRoute != nullptr)
                request.publishRoute(request.reverseContext, 2, 0, result.path.data());
        }
    }

  public:
    Search(const RoadSearchSource& data, const RoadSearchRequest& input, RoadSearchResult& output)
        : source(data), request(input), result(output), nodes(input.nodeCapacity) {
        for (unsigned i = input.nodeCapacity; i > 0; --i)
            free.push_back(static_cast<int>(i - 1));
    }
    bool Run() {
        result = {};
        if (request.nodeCapacity <= 1u) {
            result.status = 3;
            return false;
        }
        const unsigned char shortcut = Shortcut(Segment(request.sourceSegment));
        if (shortcut != 0xffu) {
            entered = left = 1u << (shortcut & 31u);
            if (request.mode == 6 && request.allowedShortcuts != nullptr &&
                request.allowedShortcuts[shortcut] == 0u) {
                result.status = 3;
                Publish();
                return false;
            }
        }
        if (request.targetSegment < 0) {
            result.status = 3;
            Publish();
            return false;
        }
        if (request.alreadyWalked) {
            result.status = 1;
            Publish();
            return false;
        }
        const unsigned char* segment = Segment(request.sourceSegment);
        const unsigned char* start = Node(Read<unsigned short>(segment, request.sourceEnd * 2u));
        open.push_back(Allocate(-1, start, request.sourceSegment, 0.0f, Reach(start)));
        if (request.mode != 6) {
            const unsigned char* other = Node(Read<unsigned short>(segment, (request.sourceEnd ^ 1u) * 2u));
            Insert(Allocate(-1, other, request.sourceSegment, 0.0f, Reach(other)));
        }
        while (!open.empty()) {
            ++result.expanded;
            const int current = open.back();
            open.pop_back();
            const SearchNode snapshot = nodes[current];
            if (snapshot.incoming == request.targetSegment &&
                (request.targetEnd < 0 ||
                 Node(snapshot.road) == Node(Read<unsigned short>(Segment(request.targetSegment),
                                                                  unsigned(request.targetEnd) * 2u)))) {
                result.status = 1;
                terminal = current;
                break;
            }
            const unsigned char* road = Node(snapshot.road);
            const int count = Read<unsigned char>(road, 0x10);
            if (int(free.size()) < count - 1) {
                result.status = request.mode == 6 ? 3u : 2u;
                terminal = request.mode == 6 ? -1 : current;
                break;
            }
            for (int i = 0; i < count; ++i)
                Relax(current, road, Read<unsigned short>(road, 0x12u + i * 2u));
            closed.insert(closed.begin(), current);
        }
        if (result.status == 0)
            result.status = 3;
        if (terminal >= 0) {
            result.travelledCost = nodes[terminal].cost;
            result.estimatedCost = nodes[terminal].estimate;
        }
        Publish();
        return !result.path.empty();
    }
};
} // namespace
bool RoadSearchSourceAllowed(const RoadSearchSource& source, const RoadSearchRequest& request) {
    if (request.mode != 6u || request.allowedShortcuts == nullptr)
        return true;
    const auto* const segment = source.records.segments(source.records.context) + request.sourceSegment * 22;
    if ((Read<unsigned char>(segment, 0xa) & 0x80u) == 0u)
        return true;
    const short road = Read<short>(segment, 6);
    if (road == -1)
        return true;
    const unsigned shortcut = Read<unsigned char>(source.roads(source.records.context) + road * 8, 4);
    return shortcut == 0xffu || request.allowedShortcuts[shortcut] != 0u;
}
bool FindRoadPathNow(const RoadSearchSource& source, const RoadSearchRequest& request,
                     RoadSearchResult& result) {
    return Search(source, request, result).Run();
}
} // namespace nfs::world
