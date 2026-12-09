#pragma once

#include <span>

namespace nfs::ai::formation {
struct CircleRecord {
    void* vehicle;
    float angle, distance;
};

struct CirclePlacementInput {
    CircleRecord* volatile records;
    int volatile cursor;
    unsigned volatile radius;
};
struct CirclePublication {
    void* context;
    void (*place)(void*, void* vehicle, const float*);
    void (*clear)(void*, void* vehicle, const float*);
    void (*commit)(void*, void* vehicle);
    const float* zeroVector;
};

float CircleSpacing(int count);
void ClampCircleRadii(volatile float& inner, volatile float& outer);
void CircleOffset(int cursor, float step, const volatile unsigned& radius, float* offset);
// Retail sort, anchor and orbital publication. Count is held before sorting;
// cursor/radius/records remain live across participant callbacks.
void PlaceCircle(CirclePlacementInput& input, const CirclePublication& publication);
unsigned char PlaceConcentricCircles(std::span<CircleRecord> records, int count, const volatile float& inner,
                                     const volatile float& outer, const CirclePublication& publication);
} // namespace nfs::ai::formation
