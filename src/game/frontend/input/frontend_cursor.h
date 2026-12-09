#pragma once

namespace nfs::frontend {

// The existing input engine supplies six distinct button samples. Their
// interpretation remains with input; this owner samples frontend coordinates.
class FrontendCursor {
public:
    // Publishes the horizontal word before sampling and writing the vertical one.
    static void __attribute__((noipa)) ReadPosition(float*, float*);
    static float* __attribute__((naked, noipa)) ReadWheel(float* destination);

    template <unsigned ButtonSample>
    static bool __attribute__((naked, noipa)) IsInside(
        const float* corner, const float* span);

    // Writes the original sparse four-short packet: indices 0, 1 and 3 only.
    static void __attribute__((naked, noipa, stdcall)) WriteSnapshot(short*);

private:
    template <unsigned ButtonSample>
    static bool __attribute__((noipa, force_align_arg_pointer))
        TestFromCells(volatile unsigned* incoming);
    static void __attribute__((noipa, force_align_arg_pointer))
        WriteSnapshotFromCells(volatile unsigned* incoming);
    static unsigned AcrossWord();
    static unsigned DownWord();
    static long double AcrossWide();
    static long double DownWide();
};

extern template bool FrontendCursor::IsInside<0>(const float*, const float*);
extern template bool FrontendCursor::IsInside<1>(const float*, const float*);
extern template bool FrontendCursor::IsInside<2>(const float*, const float*);
extern template bool FrontendCursor::IsInside<3>(const float*, const float*);
extern template bool FrontendCursor::IsInside<4>(const float*, const float*);
extern template bool FrontendCursor::IsInside<5>(const float*, const float*);

}  // namespace nfs::frontend
