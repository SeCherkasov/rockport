#pragma once

namespace nfs::net {

class ProtocolAscii final {
public:
    // Signed-byte hash with a wrapping left shift and arithmetic right shift.
    __attribute__((noipa, force_align_arg_pointer))
    static int HashSignedBytes(const char* text);
    // Uses the transport's byte-class table: class one is skipped and zero
    // terminates a sequence. The needle is observed before the text pointer.
    __attribute__((naked))
    static int MatchesClassSequence(const char* text, const char* needle);
    // Fold only ASCII A..Z; return the complete signed-byte difference.
    __attribute__((regparm(3), noipa, force_align_arg_pointer))
    static int CompareNoCase(const char* left, const char* right);
    // Stack-based cdecl entry for the same ASCII comparison (0x00846110).
    __attribute__((noipa, force_align_arg_pointer))
    static int CompareNoCaseStack(const char* left, const char* right);
    // Compare network names using the transport byte classes; skip class one.
    __attribute__((noipa, force_align_arg_pointer))
    static int CompareNameClasses(const char* left, const char* right);
    // The native search resumes after the mismatching byte, rather than one
    // byte after the start of the previous attempt.
    __attribute__((noipa, force_align_arg_pointer))
    static const char* FindNoCase(const char* text, const char* sought);
    __attribute__((noipa, force_align_arg_pointer))
    static const char* FindAfterNewlines(const char* text, const char* sought);

    __attribute__((naked)) static const char* FindNoCaseEntry();
    __attribute__((naked)) static const char* FindAfterNewlinesEntry();
private:
    __attribute__((noipa, force_align_arg_pointer))
    static int MatchesIncoming(const volatile unsigned* cells);
};

} // namespace nfs::net
