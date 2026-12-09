#if !defined(__x86_64__)
#include "game/audio/legacy/cpathline.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
using Word = cPathLine::Word;

class StageStorage {
public:
    explicit StageStorage(void* object) : bytes_(static_cast<unsigned char*>(object)) {}
    Word Read(unsigned offset) const {
        return *reinterpret_cast<volatile Word*>(bytes_ + offset);
    }
    void Write(unsigned offset, Word value) const {
        *reinterpret_cast<volatile Word*>(bytes_ + offset) = value;
    }
    void WriteByte(unsigned offset, unsigned char value) const {
        *reinterpret_cast<volatile unsigned char*>(bytes_ + offset) = value;
    }
    void ClearStageArrays() const {
        Write(0x74, 0);
        Write(0, 0);
        Write(0x70, 0);
        Write(0x6c, 0);
        for (unsigned stage = 0; stage != 6; ++stage) {
            Write(0x1cu + stage * 4u, 0);
            Write(0x34u + stage * 4u, 0);
            Write(0x04u + stage * 4u, 0);
            WriteByte(0x4cu + stage, 0);
            Write(0x54u + stage * 4u, 0);
        }
    }
private:
    unsigned char* bytes_;
};

// The accepted AddStage entry borrows four raw words. Marshalling these as
// DWORDs avoids an incidental FLD/FST of an end-word signalling NaN.
__attribute__((always_inline)) inline void AppendRawStage(
    void* object, unsigned endBits, unsigned millis, unsigned shape) {
    unsigned ignored;
    asm volatile(
        "pushl %[shape]\n\tpushl %[millis]\n\tpushl %[end]\n\tpushl $0\n\t"
        "movl %[object],%%ecx\n\tcall %P[add]\n\t"
        : "=a"(ignored)
        : [object] "S"(object), [end] "r"(endBits), [millis] "r"(millis),
          [shape] "r"(shape), [add] "i"(&cPathLine::AddStage)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL cPathLine::ClearStages(void* object) {
    const StageStorage stages(object);
    stages.ClearStageArrays();
    stages.WriteByte(0x78, 0);
}

__attribute__((noipa, force_align_arg_pointer))
void* NFS_THISCALL cPathLine::Construct(void* object) {
    const StageStorage stages(object);
    stages.ClearStageArrays();
    stages.WriteByte(0x78, 1);
    return object;
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL cPathLine::Rewind(void* object) {
    const StageStorage stages(object);
    stages.Write(0x70, 0);
    stages.Write(0, 0);
    stages.WriteByte(0x78, 0);
    const unsigned first = stages.Read(0x1c);
    stages.Write(0x74, first);
}

__attribute__((noipa, force_align_arg_pointer))
int NFS_THISCALL cPathLine::AppendContinuous(
    void* object, unsigned endBits, unsigned millis, unsigned shape) {
    const StageStorage stages(object);
    if (stages.Read(0x6c) == 0) return -1;
    AppendRawStage(object, endBits, millis, shape);
    // Native has no upper-bound or post-call failure gate. AddStage owns its
    // own admission rule; the refreshed count selects this byte even on failure.
    const unsigned updatedCount = stages.Read(0x6c);
    stages.WriteByte(0x4bu + updatedCount, 1);
    return __builtin_bit_cast(int, static_cast<unsigned>(stages.Read(0x6c)));
}

__attribute__((naked, noipa))
void NFS_THISCALL cPathLine::Destroy(cPathLine*) {
    asm volatile("ret");
}

} // namespace nfs::audio
NFS_BIND_CODE(0x004b0000, nfs::audio::cPathLine::Destroy);
NFS_DIAGNOSTIC_CODE(0x004b0000, nfs::audio::cPathLine::Destroy);
NFS_BIND_CODE(0x004b0010, nfs::audio::cPathLine::ClearStages);
NFS_DIAGNOSTIC_CODE(0x004b0010, nfs::audio::cPathLine::ClearStages);
NFS_BIND_CODE(0x004b00c0, nfs::audio::cPathLine::AppendContinuous);
NFS_DIAGNOSTIC_CODE(0x004b00c0, nfs::audio::cPathLine::AppendContinuous);
NFS_BIND_CODE(0x004b0100, nfs::audio::cPathLine::Rewind);
NFS_DIAGNOSTIC_CODE(0x004b0100, nfs::audio::cPathLine::Rewind);
NFS_BIND_CODE(0x004ba280, nfs::audio::cPathLine::Construct);
NFS_DIAGNOSTIC_CODE(0x004ba280, nfs::audio::cPathLine::Construct);

#endif
