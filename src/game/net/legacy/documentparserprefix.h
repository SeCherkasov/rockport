#pragma once
#include <cstddef>
#include <cstdint>

namespace nfs::net {
// Fixed parser fields read by 0x00835A90/0x00835B40/0x00835CA0.
// The stack shape and signed depth operations also occur in 0x00835D00.
// This is a prefix, not the size of the allocation made by 0x008361F0.
struct DocumentParserRuntimePrefix {
    // Owns the counted 0x8EC allocation and its two response registrations.
    __attribute__((naked, noipa))
    static DocumentParserRuntimePrefix* Create(void* owner, void* context);

    __attribute__((noipa, force_align_arg_pointer))
    static void Destroy(DocumentParserRuntimePrefix* parser);
    __attribute__((noipa, force_align_arg_pointer))
    static int CloseElement(DocumentParserRuntimePrefix* parser, int token);
    __attribute__((noipa, force_align_arg_pointer))
    static void AdjustStack(DocumentParserRuntimePrefix* parser, int code, int raise);
    // The callback consumes three words; the first is intentionally ignored.
    __attribute__((noipa, force_align_arg_pointer))
    static void LoadDescription(void* ignored, const void* description,
                                DocumentParserRuntimePrefix* parser);
    // Existing clients pass either two or four words; only this prefix is read.
    __attribute__((noipa, force_align_arg_pointer))
    static void Accept(DocumentParserRuntimePrefix* parser, int code, ...);

    void* field_00;
    void* context_04;
    unsigned char unk_08[0x10];
    std::int32_t field_18[16];
    std::int32_t field_58;
    std::int32_t field_5c;
    std::int32_t field_60;
    std::int32_t field_64;
    std::int32_t field_68;
    std::int32_t field_6c;

private:
    struct CreationArguments;
    __attribute__((regparm(3), noipa, force_align_arg_pointer))
    static DocumentParserRuntimePrefix* CreateBorrowed(const CreationArguments* arguments);
};
static_assert(sizeof(DocumentParserRuntimePrefix) == 0x70);
static_assert(offsetof(DocumentParserRuntimePrefix, field_00) == 0);
static_assert(offsetof(DocumentParserRuntimePrefix, context_04) == 4);
static_assert(offsetof(DocumentParserRuntimePrefix, field_18) == 0x18);
static_assert(offsetof(DocumentParserRuntimePrefix, field_58) == 0x58);
static_assert(offsetof(DocumentParserRuntimePrefix, field_5c) == 0x5c);
static_assert(offsetof(DocumentParserRuntimePrefix, field_60) == 0x60);
static_assert(offsetof(DocumentParserRuntimePrefix, field_64) == 0x64);
static_assert(offsetof(DocumentParserRuntimePrefix, field_68) == 0x68);
static_assert(offsetof(DocumentParserRuntimePrefix, field_6c) == 0x6c);
}  // namespace nfs::net
