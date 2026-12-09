#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include <cstdint>
#include "game/math/calculation.h"
#include "game/math/curves/parameter_graph.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif

namespace nfs::math {
void NFS_STDCALL BlendOne(float* result, const float* to,
                         const float* from, float amount);
}

namespace nfs::math {
const float* ParameterGraph::Word(const ParameterGraphPoint* records,
                                       unsigned index, unsigned offset) {
    // Native LEA uses wrapping DWORD arithmetic, including malformed counts.
    return reinterpret_cast<const float*>(reinterpret_cast<std::uintptr_t>(records)
                                         + index * 8u + offset);
}
unsigned ParameterGraph::Compare(const volatile unsigned& placeBits,
                                      const float* bound) {
#if defined(__x86_64__)
    const float place = __builtin_bit_cast(float, static_cast<unsigned>(placeBits));
    if (__builtin_isunordered(place, *bound)) return 0x4500u;
    return place < *bound ? 0x0100u : place == *bound ? 0x4000u : 0u;
#else
    unsigned status;
    // Read the original F32 cell anew. No eager conversion on count <= 1.
    asm volatile("flds %[place]\n\tfcomps (%[bound])\n\tfnstsw %%ax"
        : "=a"(status)
        : [place] "m"(placeBits), [bound] "r"(bound)
        : "memory", "st");
    return status;
#endif
}
float ParameterGraph::BlendFraction(const volatile unsigned& placeBits,
                                         const float* first, const float* next) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#endif

#if defined(__x86_64__)
    return static_cast<float>((static_cast<NFS_CURVE_REAL>(__builtin_bit_cast(float, static_cast<unsigned>(placeBits))) - *first) /
                              (static_cast<NFS_CURVE_REAL>(*next) - *first));
#else
    float fraction;
    // The numerator and denominator remain wide until the one FSTP32.
    asm volatile("flds %[place]\n\tfsubs (%[first])\n\t"
                 "flds (%[next])\n\tfsubs (%[first])\n\t"
                 "fdivrp %%st,%%st(1)\n\tfstps %[fraction]"
        : [fraction] "=m"(fraction)
        : [place] "m"(placeBits), [first] "r"(first), [next] "r"(next)
        : "memory", "st", "st(1)");
    return fraction;
#endif

#if defined(__x86_64__)
    });
#endif
}
void ParameterGraph::CopyValue(GraphArguments& incoming,
                                    const float* value) {
    unsigned bits;
    __builtin_memcpy(&bits, value, sizeof bits);
    // Native reads the value before the actual output pointer, then MOVs it.
    asm volatile("" : "+r"(bits) : : "memory");
    float* const result = incoming.result;
    __builtin_memcpy(result, &bits, sizeof bits);
}
void ParameterGraph::Evaluate(GraphArguments& incoming) const {
    const int size = count;
    if (size <= 1) {
        if (size > 0) CopyValue(incoming, Word(points, 0, 4));
        return;
    }

    const ParameterGraphPoint* const records = points;
    // Both endpoint tests are ordered: unordered continues into the walk.
    const unsigned firstStatus = Compare(incoming.placeBits, Word(records, 0, 0));
    if ((firstStatus & 0x4100u) == 0x0100u ||
        (firstStatus & 0x4100u) == 0x4000u) {
        CopyValue(incoming, Word(records, 0, 4));
        return;
    }
    const unsigned last = static_cast<unsigned>(size) - 1u;
    if ((Compare(incoming.placeBits, Word(records, last, 0)) & 0x0100u) == 0) {
        CopyValue(incoming, Word(records, last, 4));
        return;
    }

    for (unsigned span = 0; span < last; ++span) {
        if ((Compare(incoming.placeBits, Word(records, span, 0)) & 0x0100u) != 0)
            continue;
        const unsigned endStatus = Compare(incoming.placeBits, Word(records, span, 8));
        if ((endStatus & 0x0500u) != 0x0100u) continue;
        const float fraction = BlendFraction(incoming.placeBits,
            Word(records, span, 0), Word(records, span, 8));
        BlendOne(incoming.result, Word(records, span, 12),
                       Word(records, span, 4), fraction);
        return;
    }
    // Unordered or nonascending records may match no span: leave output alone.
}

#if defined(__x86_64__)
void NFS_THISCALL EvaluateParameterGraph(const ParameterGraph* graph, float* result, float place) {
    GraphArguments actual{result, __builtin_bit_cast(unsigned, place)};
    graph->Evaluate(actual);
}
Calculation NFS_THISCALL SampleParameterGraph(const ParameterGraph* graph, unsigned placeBits) {
    float result = __builtin_bit_cast(float, placeBits);
    GraphArguments actual{&result, placeBits};
    graph->Evaluate(actual);
    return result;
}
#else
namespace {
__attribute__((noipa)) void EvaluateIncoming(const ParameterGraph* graph,
                                           GraphArguments* incoming) {
    graph->Evaluate(*incoming);
}
} // namespace

// Borrow the actual two native words instead of treating adjacent C++ formals
// as an array. The framed helper owns normal C++ evaluation and callbacks.
__attribute__((naked, noipa)) void NFS_THISCALL EvaluateParameterGraph(
    const ParameterGraph*, float*, float) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t"
                 ".cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
                 "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P[run]\n\t"
                 "movl %%ebp,%%esp\n\tpopl %%ebp\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $8"
        : : [run] "i"(&EvaluateIncoming) : "memory");
}
__attribute__((naked, noipa)) ::nfs::math::Calculation NFS_THISCALL SampleParameterGraph(
    const ParameterGraph*, unsigned) {
    // The result is the original place cell; Evaluate receives a raw copy.
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tleal 8(%%esp),%%edx\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[evaluate]\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "flds 4(%%esp)\n\tret $4"
        : : [evaluate] "i"(&EvaluateParameterGraph) : "memory");
}
#endif
} // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x0046F7C0, nfs::math::EvaluateParameterGraph);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0046F7C0, nfs::math::EvaluateParameterGraph);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00478D00, nfs::math::SampleParameterGraph);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00478D00, nfs::math::SampleParameterGraph);
#endif
