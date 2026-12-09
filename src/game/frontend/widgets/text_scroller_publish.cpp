#include "game/memory/runtime_memory.h"
#include "game/frontend/language/text_encoding.h"
#include "game/frontend/widgets/text_scroller.h"

#include "core/original.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

short* NFS_STDCALL FindBreak_575aa0(short* text);
short* NFS_STDCALL EndOf_575ae0(short* text);
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);

namespace {
using Half __attribute__((may_alias)) = unsigned short;
using Word __attribute__((may_alias)) = unsigned;

unsigned short Read(const unsigned short* text) {
    return *reinterpret_cast<const volatile Half*>(text);
}

const unsigned short* Next(const unsigned short* text) {
    return reinterpret_cast<const unsigned short*>(
        reinterpret_cast<unsigned>(text) + 2u);
}

const unsigned short* FindBreak(const unsigned short* text) {
    return reinterpret_cast<unsigned short*>(FindBreak_575aa0(
        reinterpret_cast<short*>(const_cast<unsigned short*>(text))));
}

const unsigned short* Terminator(const unsigned short* text) {
    while (Read(text) != 0u) {
        text = Next(text);
    }
    return text;
}
}  // namespace

void TextScroller::Publish(const unsigned short* text) {
    PublishBorrowed(&text);
}

void TextScroller::PublishBorrowed(
    const unsigned short* const volatile* textCell) {
    volatile TextScroller* const fields = this;
    // 59C1B5 reads S4 only on the font-present path, before clearing counts.
    const unsigned short* text = nullptr;
    if (fields->font != nullptr) {
        text = *textCell;
    }
    if (text == nullptr) {
        fields->lineCount = 0;
    } else {
        fields->lineCount = 0;
        fields->usedBytes = 0;

        unsigned lines = 0;
        unsigned characters = 0;
        const unsigned short* piece = text;
        const unsigned short* stop = FindBreak(piece);
        if (stop == nullptr) {
            stop = Terminator(piece);
        }

        while (Read(piece) != 0u) {
            if (stop == piece) {
                ++lines;
                ++characters;
            } else {
                int consumed = 0;
                lines += static_cast<unsigned>(WrapLines(piece, stop, 1, &consumed));
                characters += static_cast<unsigned>(consumed);
            }
            if (Read(stop) == 0u) {
                break;
            }
            piece = Next(stop);
            stop = FindBreak(piece);
            if (stop == nullptr) {
                stop = Terminator(piece);
            }
        }

        if (__builtin_bit_cast(int, lines) > 0) {
            if (fields->arena == nullptr) {
                const unsigned bytes = (characters + lines * 2u) * 2u;
                fields->capacityBytes = bytes;
                void* const block = memory::runtime::Allocate(bytes);
                fields->arena = block;
            }
            void* const block = fields->arena;
            // The sizing callbacks/allocation may replace the caller's text
            // cell. 59C276 reloads it before publishing lines/usedBytes.
            piece = *textCell;
            fields->lines = static_cast<unsigned short**>(block);
            fields->usedBytes = lines * 4u;

            stop = FindBreak(piece);
            if (stop == nullptr) {
                stop = reinterpret_cast<unsigned short*>(EndOf_575ae0(
                    reinterpret_cast<short*>(const_cast<unsigned short*>(piece))));
            }
            while (stop != nullptr && Read(piece) != 0u) {
                if (stop == piece) {
                    AppendLine(nullptr, 0u);
                } else {
                    WrapLines(piece, stop, 0, nullptr);
                }
                if (Read(stop) == 0u) {
                    break;
                }
                piece = Next(stop);
                stop = FindBreak(piece);
                if (stop == nullptr) {
                    stop = Terminator(piece);
                }
            }
        }
    }

    // The bar is captured before clearing the row; its callback may mutate us.
    FEScrollBar* const bar = fields->scrollBar;
    fields->firstRow = 0;
    if (bar != nullptr) {
        const int total = fields->lineCount;
        const int shown = fields->visibleRows;
        bar->Update(shown, total, 1, 1);
    }
    const int first = fields->firstRow;
    FillLines(first);
}

void TextScroller::ShowByHash(unsigned hash) {
    unsigned found = FindByHash(0, hash);
    if (found == 0u) {
        found = FindByHash(0, 0x9bb9ccc3u);
    }
    const char* const text = reinterpret_cast<const char*>(found);
    const unsigned length = static_cast<unsigned>(
        ::nfs::CodeAt<int(const char*)>(0x00460c50u)(text)) + 1u;
    if (__builtin_bit_cast(int, length) <= 0) {
        return;
    }

    const unsigned size = length * 2u;
    void* const buffer = memory::runtime::Allocate(size);
    void* const histogram = reinterpret_cast<void*>(
        *reinterpret_cast<const volatile Word*>(NFS_AT(bss_0091CF84)));
    if (histogram == nullptr) {
        ::nfs::CodeAt<void*(void*, const char*)>(0x004611c0u)(buffer, text);
    } else {
        language::TextEncoding::Widen(histogram, static_cast<unsigned short*>(buffer),
            __builtin_bit_cast(int, size), reinterpret_cast<const unsigned char*>(text));
    }
    Publish(static_cast<const unsigned short*>(buffer));
    // Native owns this temporary only on the normal path, without an EH credit.
    ::nfs::memory::runtime::Release(buffer);
}

}  // namespace nfs::frontend
