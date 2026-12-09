#pragma once

namespace nfs::frontend {

class MovieRequestState {
public:
    using Name = char[64];

    static Name& LoadingName();
    static Name& TutorialName();
    static Name& CompletionName();
    static void CopyBounded(Name& buffer, const char* text);
    static void SetActive(bool active);
    static void SetHasCompletionName(bool hasName);
};

}  // namespace nfs::frontend
