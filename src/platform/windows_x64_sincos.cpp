// GCC can combine paired calls into the GNU sincos ABI. The Windows CRT
// exports separate binary32 and binary64 functions.
extern "C" {
__declspec(dllimport) double sin(double);
__declspec(dllimport) double cos(double);
__declspec(dllimport) float sinf(float);
__declspec(dllimport) float cosf(float);

void sincos(double angle, double* sine, double* cosine) {
    *sine = sin(angle);
    *cosine = cos(angle);
}
void sincosf(float angle, float* sine, float* cosine) {
    *sine = sinf(angle);
    *cosine = cosf(angle);
}
}
