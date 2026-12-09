#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace nfs::ai {

struct FormationCandidate {
    unsigned position[3];
    unsigned direction[3];
    volatile int priority;
    unsigned goal;
};
static_assert(sizeof(FormationCandidate) == 32);
static_assert(offsetof(FormationCandidate, priority) == 0x18);
static_assert(offsetof(FormationCandidate, goal) == 0x1c);

namespace formation {
struct Point {
    float x, y, z;
};
struct Spot {
    float x, y, z, a, b, c;
    unsigned goal;
};
static_assert(sizeof(Point) == 12);
static_assert(sizeof(Spot) == 28);

// Shared numeric consumers of SelectFormationSpots/FormationAssignment.
void AccumulateSpotDistance(const float* spot, const float* source, volatile float& total);
float WeightedAssignmentDepth(float depth);
float MeasureAssignmentDistance(const float* spot, const float* weightedCop);

struct AssignmentPublication {
    void* context;
    void (*direction)(void*, void* cop, const float*);
    void (*position)(void*, void* cop, const float*);
    void (*mode)(void*, void* cop, int);
    void (*goal)(void*, void* cop, const unsigned*);
};
void PublishAssignment(void* cop, const Spot& spot, const volatile int& mode,
                       const AssignmentPublication& publication);

// Borrowed, live input views. Publication callbacks may replace views or mode;
// already captured cop/spot pointers stay borrowed through that publication.
struct AssignmentInput {
    std::span<const Point> places;
    std::span<void* const> cops;
    std::span<const Spot> spots;
    int volatile mode;
};

// Native owner of the chosen spots and the greedy assignment scratch. Runtime
// object/registry ownership stays with the callers of this computational chain.
class FormationPlan {
  public:
    void Select(std::span<const FormationCandidate* const> candidates, std::span<const Point> sources,
                unsigned limit);
    void Assign(AssignmentInput& input, const AssignmentPublication& publication);
    void SelectAndAssign(std::span<const FormationCandidate* const> candidates, std::span<const Point> places,
                         std::span<void* const> cops, unsigned limit, int mode,
                         const AssignmentPublication& publication);
    std::vector<Spot>& Spots() { return spots_; }
    std::span<const float> Distances() const { return distances_; }
    std::span<const float> Maxima() const { return maxima_; }

  private:
    std::vector<Spot> spots_;
    std::vector<float> distances_, maxima_;
};
} // namespace formation
} // namespace nfs::ai
