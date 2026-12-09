#include "game/net/parameters/parameter_text_editor.h"
#include "core/hook.h"

namespace nfs::net {
namespace {

// Both cursors borrow the same mutable text. Header and body folding share
// their exact positions: a store may overlap the bytes read by the next step.
class ControlRunFolding {
public:
    ControlRunFolding(char* input, char ending)
        : text(input), out(input), in(input), lineEnd(ending) {}

    void FoldHeader() {
        if (*text != '\0') {
            for (;;) {
                const unsigned char c = static_cast<unsigned char>(*in);
                if (c >= 0x20u) {
                    *out = static_cast<char>(c);
                    ++out;
                    ++in;
                } else {
                    *out = lineEnd;
                    ++out;
                    unsigned char run;
                    do {
                        run = static_cast<unsigned char>(in[1]);
                        ++in;
                    } while (run != 0u && run < 0x20u);
                    if (*in == '=' && static_cast<unsigned char>(in[1]) < 0x20u) {
                        break;
                    }
                }
                if (*in == '\0') {
                    break;
                }
            }

            if (out != text && out[-1] == lineEnd) {
                char folded;
                if (lineEnd == '\n') {
                    folded = '\n';
                } else if (*in != '\0') {
                    folded = '\n';
                } else {
                    folded = '\0';
                }
                out[-1] = folded;
            }
        }
    }

    char* FoldBody() {
        while (*in != '\0') {
            const unsigned char c = static_cast<unsigned char>(*in);
            if (c >= 0x20u) {
                *out = static_cast<char>(c);
                ++out;
                ++in;
            } else {
                *out = '\n';
                const unsigned char first = static_cast<unsigned char>(*in);
                unsigned char run = static_cast<unsigned char>(in[1]);
                ++out;
                ++in;
                while (run != 0u && run < 0x20u && run != first) {
                    run = static_cast<unsigned char>(in[1]);
                    ++in;
                }
            }
        }
        *out = '\0';
        return in;
    }

private:
    char* const text;
    char* out;
    char* in;
    char lineEnd;
};

}  // namespace

// 0x0083A580: cdecl2, lineEnd uses its char byte, full read-cursor reply.
// The returned cursor is where scanning stopped, not the compacted terminator.
char* ParameterTextEditor::FoldControlRuns(char* text, char lineEnd) {
    ControlRunFolding folding{text, lineEnd};
    folding.FoldHeader();
    return folding.FoldBody();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083a580, nfs::net::ParameterTextEditor::FoldControlRuns);
NFS_DIAGNOSTIC_CODE(0x0083a580, nfs::net::ParameterTextEditor::FoldControlRuns);
