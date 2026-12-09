#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/legacy/subtitler.h"

namespace nfs::frontend {

// Observed screen prefixes; the factory allocation is not a complete-size claim.
struct __attribute__((may_alias)) InGameAnyMovieScreen {
    BaseScreen base;
    SubTitler subtitles;
    unsigned char savedControllerPrompts;

    static const char* SelectPackageName();
    static InGameAnyMovieScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Create(void* setup);
    InGameAnyMovieScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Initialize(void* setup);
    static InGameAnyMovieScreen* NFS_THISCALL InitializeStorage(
        InGameAnyMovieScreen* self, void* setup) __attribute__((noipa,
            force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Destroy();
    InGameAnyMovieScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Delete(const unsigned& flags);
    static void NFS_THISCALL DestroyStorage(InGameAnyMovieScreen* self)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static InGameAnyMovieScreen* NFS_THISCALL DeleteStorage(
        InGameAnyMovieScreen* self, unsigned flags) __attribute__((noipa,
            force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
private:
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) DestroyOperation(void*);
    InGameAnyMovieScreen* __attribute__((noipa, force_align_arg_pointer))
        InitializeBorrowed(void* volatile* setup);
    static void __attribute__((noipa, force_align_arg_pointer)) InitializeOperation(void*);
    static InGameAnyMovieScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile* setup);
};

struct __attribute__((may_alias)) MovieScreen {
    BaseScreen base;
    unsigned char movieFlag;
    unsigned char unk_2d[3];
    SubTitler subtitles;

    static MovieScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Create(void* setup);
    MovieScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Initialize(void* setup);
    static MovieScreen* NFS_THISCALL InitializeStorage(
        MovieScreen* self, void* setup) __attribute__((noipa,
            force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Destroy();
    MovieScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Delete(const unsigned& flags);
    static void NFS_THISCALL DestroyStorage(MovieScreen* self)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static MovieScreen* NFS_THISCALL DeleteStorage(MovieScreen* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
private:
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) DestroyOperation(void*);
    MovieScreen* __attribute__((noipa, force_align_arg_pointer))
        InitializeBorrowed(void* volatile* setup);
    static void __attribute__((noipa, force_align_arg_pointer)) InitializeOperation(void*);
    static MovieScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile* setup);
};

static_assert(offsetof(InGameAnyMovieScreen, subtitles) == 0x2c);
static_assert(offsetof(InGameAnyMovieScreen, savedControllerPrompts) == 0x4c);
static_assert(offsetof(MovieScreen, movieFlag) == 0x2c);
static_assert(offsetof(MovieScreen, subtitles) == 0x30);
}  // namespace nfs::frontend
