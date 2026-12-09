#pragma once
#include "game/math/calculation.h"
namespace nfs::anim {
// Resource owners publish native references; scalarRecord retains the packed
// rate at +0x48 and key count word at +0x50 of the original entry.
struct SpanEntry {
    void* track;
    const unsigned char* scalarRecord;
};
struct SpanCursor {
    const SpanEntry* entries;
    int count;
    const SpanEntry* nearer{};
    const SpanEntry* further{};
    float fraction{};
    int index{-2};
    float firstReciprocal{};
    float secondReciprocal{};
    unsigned firstCount{};
    unsigned secondCount{};
    float rate{};
    float time{};
    float localTimeOffset{};
};
float WrapBetween(float value,float low,float high);
math::Calculation WideWrapBetween(float value,float low,float high);
int WrapCountBetween(float value,float low,float high);
void SeekTableSpan(SpanCursor&,float where);
void BlendTrackQuaternionAndTail(int count,float amount,const void* first,
                                 const void* second,void* result,
                                 const unsigned* mask);
void UnpackPackedRotation(const void* source,float* result);
void SplitMatrixIntoRotation(const void* source,float* rotation,int* place);
math::Calculation InvertMatrixFour(const void* source,float* result);
}
