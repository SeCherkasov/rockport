#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape21 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A range filled and its end answered. The fourth argument is the slot MSVC
// opened with `push ecx` and never wrote; the fifth is the value again.
template <unsigned Elem, unsigned Target>
void* NFS_STDCALL FillRecordsTagged(void* dest, unsigned count, void* value) {
    CodeAt<void(void*, unsigned, void*, void*, void*)>(Target)(
        dest, count, value, nullptr, value);
    return static_cast<unsigned char*>(dest) + count * Elem;
}

}  // namespace nfs::shape21

NFS_BIND_CODE(0x0042d2d0, nfs::shape21::FillRecordsTagged<0x1cu, 0x41dd40u>);
NFS_DIAGNOSTIC_CODE(0x0042d2d0, nfs::shape21::FillRecordsTagged<0x1cu, 0x41dd40u>);
namespace nfs::shape22 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape22

namespace nfs::shape23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape23

namespace nfs::shape24 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape24

namespace nfs::shape25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Words moved from the end downwards, so the two ranges may overlap with the
// destination lying above the source. The answer is where the last word went.
unsigned* CopyWordsBackward(const unsigned* first, const unsigned* last,
                            unsigned* destination) {
    while (last != first) {
        --last;
        --destination;
        *destination = *last;
    }
    return destination;
}

// How many records lie between the two ends. The stride is twenty-eight bytes,
// which the original says as a multiplication by 0x92492493 and a shift of
// four. An empty holder answers zero without looking at the far end.
template <unsigned Begin, unsigned End>
int NFS_THISCALL CountRecords(void* self) {
    unsigned char* const begin = At<unsigned char*>(self, Begin);
    if (begin == nullptr) { return 0; }
    return static_cast<int>((At<unsigned char*>(self, End) - begin) / 28);
}

}  // namespace nfs::shape25

NFS_BIND_CODE(0x005d1530, nfs::shape25::CopyWordsBackward);
NFS_DIAGNOSTIC_CODE(0x005d1530, nfs::shape25::CopyWordsBackward);
NFS_BIND_CODE(0x005e79d0, nfs::shape25::CopyWordsBackward);
NFS_DIAGNOSTIC_CODE(0x005e79d0, nfs::shape25::CopyWordsBackward);
NFS_BIND_CODE(0x005cdc00, nfs::shape25::CopyWordsBackward);
NFS_DIAGNOSTIC_CODE(0x005cdc00, nfs::shape25::CopyWordsBackward);
NFS_BIND_CODE(0x005e1f80, nfs::shape25::CopyWordsBackward);
NFS_DIAGNOSTIC_CODE(0x005e1f80, nfs::shape25::CopyWordsBackward);
NFS_BIND_CODE(0x0040bb30, nfs::shape25::CountRecords<0x4u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x0040bb30, nfs::shape25::CountRecords<0x4u, 0x8u>);
namespace nfs::shape26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::shape26

namespace nfs::shape27 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A three-way comparator over the first word of each record, read as a plain
// number: below, above, or the same.
int CompareFirstWord(const void* first, const void* second) {
    const unsigned left = *static_cast<const unsigned*>(first);
    const unsigned right = *static_cast<const unsigned*>(second);
    if (left < right) { return -1; }
    return (left != right) ? 1 : 0;
}

}  // namespace nfs::shape27

NFS_BIND_CODE(0x005c7840, nfs::shape27::CompareFirstWord);
NFS_DIAGNOSTIC_CODE(0x005c7840, nfs::shape27::CompareFirstWord);
NFS_BIND_CODE(0x005c7860, nfs::shape27::CompareFirstWord);
NFS_DIAGNOSTIC_CODE(0x005c7860, nfs::shape27::CompareFirstWord);
