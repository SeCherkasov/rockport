#pragma once

#include "core/original.h"  // NFS_THISCALL

// Thunks that keep a caller-saved register across one of our replacements.
//
// The x86 convention says eax, ecx and edx belong to nobody: a callee may write
// them and a caller must not expect them back. MSVC 7.1 knew better than the
// convention. Where a function it compiled happened never to touch edx, it let
// the callers of that function carry a live value through the call in it -- a
// `this`, a base pointer, a loop counter. Our own code, compiled by GCC and
// free of any such knowledge, takes edx as a third scratch register and the
// caller's value is gone.
//
// What follows is not a crash and not a wrong number. It is a pointer that has
// quietly become something else, and the damage lands wherever that pointer is
// next written through. The first one found -- 0x005b0080, a point through a
// matrix -- appended to a draw list at a stack address, left the list empty,
// and gave a game with sound, with input and with a black screen. It cost a day
// of bisecting.
//
// Neither `make abi` nor `make consts` can see this: the operand of `ret`
// agrees and the addresses referred to agree. What finds it is the register
// check, which compares the caller-saved registers the original writes with the
// ones we write, and then asks whether any caller reads the difference.
//
// The shape of the answer is always the same. The address the game jumps to is
// a thunk, the thunk saves the register, forwards the arguments, calls the real
// body and puts the register back. `lea` rather than `add` to drop the copies,
// because an original that writes no flags should stay that way.
//
// Every push uses the same offset. After `push %edx` the caller's argument K
// sits at 4 + 4K, and each push of our own moves esp down by the same four that
// it moves argument K up by, so the offset does not change as we go.

// The copies, for a body that takes N arguments on the stack. Zero of them
// is a real case: a thiscall whose only argument is `this`, already in ecx.
#define NFS_THUNK_PUSH_0 ""
#define NFS_THUNK_PUSH_1 "push 0x8(%%esp)\n\t"
#define NFS_THUNK_PUSH_2 "push 0xc(%%esp)\n\t" "push 0xc(%%esp)\n\t"
#define NFS_THUNK_PUSH_3 \
    "push 0x10(%%esp)\n\t" "push 0x10(%%esp)\n\t" "push 0x10(%%esp)\n\t"
#define NFS_THUNK_PUSH_4                                          \
    "push 0x14(%%esp)\n\t" "push 0x14(%%esp)\n\t"                  \
    "push 0x14(%%esp)\n\t" "push 0x14(%%esp)\n\t"
// Seven: the MMX filter kernel 0x0081788D, whose caller carries edx over it.
#define NFS_THUNK_PUSH_7                                          \
    "push 0x20(%%esp)\n\t" "push 0x20(%%esp)\n\t"                  \
    "push 0x20(%%esp)\n\t" "push 0x20(%%esp)\n\t"                  \
    "push 0x20(%%esp)\n\t" "push 0x20(%%esp)\n\t"                  \
    "push 0x20(%%esp)\n\t"

// Dropping them again, where the body does not.
#define NFS_THUNK_DROP_0 ""
#define NFS_THUNK_DROP_1 "lea 0x4(%%esp), %%esp\n\t"
#define NFS_THUNK_DROP_2 "lea 0x8(%%esp), %%esp\n\t"
#define NFS_THUNK_DROP_3 "lea 0xc(%%esp), %%esp\n\t"
#define NFS_THUNK_DROP_4 "lea 0x10(%%esp), %%esp\n\t"
#define NFS_THUNK_DROP_7 "lea 0x1c(%%esp), %%esp\n\t"

// Taking the caller's own arguments off, where the convention says we must.
#define NFS_THUNK_POP_0 "ret"
#define NFS_THUNK_POP_1 "ret $0x4"
#define NFS_THUNK_POP_2 "ret $0x8"
#define NFS_THUNK_POP_3 "ret $0xc"
#define NFS_THUNK_POP_4 "ret $0x10"

// A thunk in front of a body the caller cleans up after.
#define NFS_KEEP_EDX_CDECL(count, name, params, body)  \
    __attribute__((naked)) void name params {          \
        __asm__ volatile("push %%edx\n\t"              \
                         NFS_THUNK_PUSH_##count        \
                         "call %P0\n\t"                \
                         NFS_THUNK_DROP_##count        \
                         "pop %%edx\n\t"               \
                         "ret"                         \
                         :: "i"(&body));               \
        __builtin_unreachable();                       \
    }

// A thunk that stands on eax and puts it back, in front of a body the caller
// cleans up after. The mirror of NFS_KEEP_EDX_CDECL: MSVC 7.1 knew which of the
// three scratch registers its function happened not to write, and let callers
// carry a live value through the call in it. Only for a body that answers
// nothing -- there is no room for both an answer and the caller's value.
#define NFS_KEEP_EAX_CDECL(count, name, params, body)  \
    __attribute__((naked)) void name params {          \
        __asm__ volatile("push %%eax\n\t"              \
                         NFS_THUNK_PUSH_##count        \
                         "call %P0\n\t"                \
                         NFS_THUNK_DROP_##count        \
                         "pop %%eax\n\t"               \
                         "ret"                         \
                         :: "i"(&body));               \
        __builtin_unreachable();                       \
    }

// The same, where the body gives a value back rather than nothing. Whatever it
// answers with -- al, eax or the top of the x87 stack -- comes back untouched;
// only edx is stood on, and only edx is put back.
#define NFS_KEEP_EDX_CDECL_R(count, returns, name, params, body)  \
    __attribute__((naked)) returns name params {                  \
        __asm__ volatile("push %%edx\n\t"                         \
                         NFS_THUNK_PUSH_##count                   \
                         "call %P0\n\t"                           \
                         NFS_THUNK_DROP_##count                   \
                         "pop %%edx\n\t"                          \
                         "ret"                                    \
                         :: "i"(&body));                          \
        __builtin_unreachable();                                  \
    }

// The same for ecx: 0x00832A3E never writes it, and its caller 0x00832A5C
// keeps the first answer in ecx across the second call. Our body divides,
// and GCC is free to put the divisor there.
#define NFS_KEEP_ECX_CDECL_R(count, returns, name, params, body)  \
    __attribute__((naked)) returns name params {                  \
        __asm__ volatile("push %%ecx\n\t"                         \
                         NFS_THUNK_PUSH_##count                   \
                         "call %P0\n\t"                           \
                         NFS_THUNK_DROP_##count                   \
                         "pop %%ecx\n\t"                          \
                         "ret"                                    \
                         :: "i"(&body));                          \
        __builtin_unreachable();                                  \
    }

// A thunk in front of a body that cleans up after itself and takes `this` in
// ecx. The body has already dropped our copies by the time it returns, so the
// thunk's own `ret` drops the caller's. ecx is never touched here and reaches
// the body as it stands.
#define NFS_KEEP_EDX_THISCALL_R(count, returns, name, params, body)  \
    __attribute__((naked)) returns NFS_THISCALL name params {        \
        __asm__ volatile("push %%edx\n\t"                            \
                         NFS_THUNK_PUSH_##count                      \
                         "call %P0\n\t"                              \
                         "pop %%edx\n\t"                             \
                         NFS_THUNK_POP_##count                       \
                         :: "i"(&body));                             \
        __builtin_unreachable();                                     \
    }

// The same for ecx, and here ecx carries two jobs at once: it is `this` on the
// way in and the caller's own live value on the way out. 0x006E7BB0 is the
// first of these -- its caller at 0x006EC5A0 does `call` and then `mov eax,ecx`
// against the object it just handed over, because the original never writes ecx
// at all. The copy goes on the stack before the call and comes back after it;
// the body is reached with ecx as it stands, so it still gets its `this`.
#define NFS_KEEP_ECX_THISCALL_R(count, returns, name, params, body)  \
    __attribute__((naked)) returns NFS_THISCALL name params {        \
        __asm__ volatile("push %%ecx\n\t"                            \
                         NFS_THUNK_PUSH_##count                      \
                         "call %P0\n\t"                             \
                         "pop %%ecx\n\t"                            \
                         NFS_THUNK_POP_##count                       \
                         :: "i"(&body));                             \
        __builtin_unreachable();                                     \
    }

// The same for a body the game reaches with stdcall: it takes its own copies
// off just as the thiscall one does, and nothing arrives in ecx.
#define NFS_KEEP_EDX_STDCALL_R(count, returns, name, params, body)  \
    __attribute__((naked)) returns NFS_STDCALL name params {        \
        __asm__ volatile("push %%edx\n\t"                           \
                         NFS_THUNK_PUSH_##count                     \
                         "call %P0\n\t"                             \
                         "pop %%edx\n\t"                            \
                         NFS_THUNK_POP_##count                      \
                         :: "i"(&body));                            \
        __builtin_unreachable();                                    \
    }

// The same for a body MSVC handed its arguments in registers rather than on
// the stack. `push` changes none of eax, edx and ecx, so the body is reached
// with all three as they stand and still gets its arguments. 0x00606490 is the
// first of these: it takes the body in eax and the instruction index in edx,
// writes edx nowhere at all, and its caller at 0x006064F0 loads edx two
// instructions before the call and stores it at 0x006067B2 -- thirty-seven
// bytes and two branches later.
#define NFS_KEEP_EDX_REGPARM3_R(count, returns, name, params, body)  \
    __attribute__((naked)) returns NFS_REGPARM3 name params {        \
        __asm__ volatile("push %%edx\n\t"                            \
                         NFS_THUNK_PUSH_##count                      \
                         "call %P0\n\t"                             \
                         NFS_THUNK_DROP_##count                      \
                         "pop %%edx\n\t"                             \
                         "ret"                                       \
                         :: "i"(&body));                             \
        __builtin_unreachable();                                     \
    }

// The mirror of everything above. Those thunks guard a register around a body
// of ours; this one loads a register before a call of the game's. MSVC 7.1
// handed arguments out in callee-saved registers too, not only in the three
// the convention leaves free: 0x005C79A0 takes its record count in ebx and
// never writes it, so a caller that reaches it through OriginalAt as a plain
// cdecl function passes whatever happened to be in ebx at the time.
//
// `count` is the number of stack arguments forwarded; the register argument is
// always the last one in `params` and never reaches the game's stack. Nothing
// here depends on where the compiler put a value -- every operand is read off
// our own frame -- so the defect that killed the first attempt at this (GCC
// answering an "r" constraint with esp, which the block had already moved)
// cannot come back.
// Ноль стековых аргументов: после `push %ebx` единственный -- регистровый --
// лежит там же, где у остальных лежит нулевой.
#define NFS_PASS_EBX_FETCH_0 "mov 0x8(%%esp), %%ebx\n\t"
#define NFS_PASS_EBX_FETCH_1 "mov 0xc(%%esp), %%ebx\n\t"
#define NFS_PASS_EBX_FETCH_2 "mov 0x10(%%esp), %%ebx\n\t"
#define NFS_PASS_EBX_FETCH_3 "mov 0x14(%%esp), %%ebx\n\t"
#define NFS_PASS_EBX_FETCH_4 "mov 0x18(%%esp), %%ebx\n\t"

#define NFS_PASS_EBX_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                   \
        __asm__ volatile("push %%ebx\n\t"                          \
                         NFS_PASS_EBX_FETCH_##count                \
                         NFS_THUNK_PUSH_##count                    \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"       \
                         "call *%%eax\n\t"                         \
                         NFS_THUNK_DROP_##count                    \
                         "pop %%ebx\n\t"                           \
                         "ret"                                     \
                         :: "i"(target));                          \
        __builtin_unreachable();                                   \
    }

// The same for edi. 0x00571D60 opens `sub esp,0xc; push esi; xor esi,esi` and
// then compares `cmp edi,eax` without ever having written edi; the value picks
// which handler of the 178-name table at 0x008F4320 runs, and whether one runs
// at all. Its caller 0x00585520 loads it at 0x00585582 (`mov edi,eax`) from one
// of three branches -- the hash of the text at payload+0x28, the word at
// header+8, or zero.
#define NFS_PASS_EDI_FETCH_0 "mov 0x8(%%esp), %%edi\n\t"
#define NFS_PASS_EDI_FETCH_1 "mov 0xc(%%esp), %%edi\n\t"
#define NFS_PASS_EDI_FETCH_2 "mov 0x10(%%esp), %%edi\n\t"
#define NFS_PASS_EDI_FETCH_3 "mov 0x14(%%esp), %%edi\n\t"
#define NFS_PASS_EDI_FETCH_4 "mov 0x18(%%esp), %%edi\n\t"

#define NFS_PASS_EDI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                   \
        __asm__ volatile("push %%edi\n\t"                          \
                         NFS_PASS_EDI_FETCH_##count                \
                         NFS_THUNK_PUSH_##count                    \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"       \
                         "call *%%eax\n\t"                         \
                         NFS_THUNK_DROP_##count                    \
                         "pop %%edi\n\t"                           \
                         "ret"                                     \
                         :: "i"(target));                          \
        __builtin_unreachable();                                   \
    }

// The same for esi. 0x00841160 takes the session object there and never
// writes it -- `mov ecx,[esi+0x8]` is its first instruction -- and all three of
// its callers in the game load it right before the call: `mov esi,[esp+0x8]` at
// 0x008412c5 and at 0x00841971, `mov esi,eax` at 0x00841511. Our own call site
// passed nothing, so what reached it was whatever GCC had left.
//
// The offsets are the ebx ones: the register argument is the last in `params`,
// so it sits at 4 + 4*count on entry and one word further after the push.
#define NFS_PASS_ESI_FETCH_0 "mov 0x8(%%esp), %%esi\n\t"
#define NFS_PASS_ESI_FETCH_1 "mov 0xc(%%esp), %%esi\n\t"
#define NFS_PASS_ESI_FETCH_2 "mov 0x10(%%esp), %%esi\n\t"
#define NFS_PASS_ESI_FETCH_3 "mov 0x14(%%esp), %%esi\n\t"
#define NFS_PASS_ESI_FETCH_4 "mov 0x18(%%esp), %%esi\n\t"

#define NFS_PASS_ESI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                   \
        __asm__ volatile("push %%esi\n\t"                          \
                         NFS_PASS_ESI_FETCH_##count                \
                         NFS_THUNK_PUSH_##count                    \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"       \
                         "call *%%eax\n\t"                         \
                         NFS_THUNK_DROP_##count                    \
                         "pop %%esi\n\t"                           \
                         "ret"                                     \
                         :: "i"(target));                          \
        __builtin_unreachable();                                   \
    }

// The same for edx, and it is the odd one of the family: edx is scratch, so
// nothing has to be preserved around the call. The push is still there, and it
// is a placeholder rather than a save -- it keeps the fetch and forward offsets
// identical to the four macros above, which is worth more than the four bytes.
// It is taken back with `lea` and not with `pop`, so a wide answer in edx:eax
// survives.
//
// 0x00607920 opens `mov eax,DWORD PTR [edx]` and never writes edx; its one
// caller 0x006079b0 loads it before the call, and reads its own first stack
// argument at [esp+0x14] behind three pushes -- so the shape is one register
// argument and one on the stack.
#define NFS_PASS_EDX_FETCH_0 "mov 0x8(%%esp), %%edx\n\t"
#define NFS_PASS_EDX_FETCH_1 "mov 0xc(%%esp), %%edx\n\t"
#define NFS_PASS_EDX_FETCH_2 "mov 0x10(%%esp), %%edx\n\t"
#define NFS_PASS_EDX_FETCH_3 "mov 0x14(%%esp), %%edx\n\t"
#define NFS_PASS_EDX_FETCH_4 "mov 0x18(%%esp), %%edx\n\t"

#define NFS_PASS_EDX_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                   \
        __asm__ volatile("push %%edx\n\t"                          \
                         NFS_PASS_EDX_FETCH_##count                \
                         NFS_THUNK_PUSH_##count                    \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"       \
                         "call *%%eax\n\t"                         \
                         NFS_THUNK_DROP_##count                    \
                         "lea 0x4(%%esp), %%esp\n\t"               \
                         "ret"                                     \
                         :: "i"(target));                          \
        __builtin_unreachable();                                   \
    }

// The same with eax as the one register argument. eax is an argument here, so
// the target address goes in ecx instead; use it only where the target writes
// ecx before it reads it. The filler word keeps the offsets of the four macros
// above, and it is taken back with `lea`, which leaves the answer in eax.
#define NFS_PASS_EAX_FETCH_0 "mov 0x8(%%esp), %%eax\n\t"
#define NFS_PASS_EAX_FETCH_1 "mov 0xc(%%esp), %%eax\n\t"
#define NFS_PASS_EAX_FETCH_2 "mov 0x10(%%esp), %%eax\n\t"
#define NFS_PASS_EAX_FETCH_3 "mov 0x14(%%esp), %%eax\n\t"
#define NFS_PASS_EAX_FETCH_4 "mov 0x18(%%esp), %%eax\n\t"

#define NFS_PASS_EAX_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                   \
        __asm__ volatile("push %%eax\n\t"                          \
                         NFS_PASS_EAX_FETCH_##count                \
                         NFS_THUNK_PUSH_##count                    \
                         "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"       \
                         "call *%%ecx\n\t"                         \
                         NFS_THUNK_DROP_##count                    \
                         "lea 0x4(%%esp), %%esp\n\t"               \
                         "ret"                                     \
                         :: "i"(target));                          \
        __builtin_unreachable();                                   \
    }

// Two registers laid down in front of a call that also takes stack arguments,
// which is what the pair above cannot do. Both register arguments are the last
// two in `params`, in the order the macro is named for, and the first `count`
// are the ordinary stack ones.
//
// The offsets differ from the one-register macros by exactly four bytes,
// because two registers are saved before anything is read: the stack argument
// K of the caller sits at 0xc + 4K, and the two register arguments follow the
// last of them.
#define NFS_PASS2_PUSH_0 ""
#define NFS_PASS2_PUSH_1 "push 0xc(%%esp)\n\t"
#define NFS_PASS2_PUSH_2 "push 0x10(%%esp)\n\t" "push 0x10(%%esp)\n\t"
#define NFS_PASS2_PUSH_3                                            \
    "push 0x14(%%esp)\n\t" "push 0x14(%%esp)\n\t" "push 0x14(%%esp)\n\t"
#define NFS_PASS2_PUSH_4                                            \
    "push 0x18(%%esp)\n\t" "push 0x18(%%esp)\n\t"                  \
    "push 0x18(%%esp)\n\t" "push 0x18(%%esp)\n\t"

#define NFS_PASS_ESI_EDI_FETCH_0                                    \
    "mov 0xc(%%esp), %%esi\n\t" "mov 0x10(%%esp), %%edi\n\t"
#define NFS_PASS_ESI_EDI_FETCH_1                                    \
    "mov 0x10(%%esp), %%esi\n\t" "mov 0x14(%%esp), %%edi\n\t"
#define NFS_PASS_ESI_EDI_FETCH_2                                    \
    "mov 0x14(%%esp), %%esi\n\t" "mov 0x18(%%esp), %%edi\n\t"
#define NFS_PASS_ESI_EDI_FETCH_3                                    \
    "mov 0x18(%%esp), %%esi\n\t" "mov 0x1c(%%esp), %%edi\n\t"
#define NFS_PASS_ESI_EDI_FETCH_4                                    \
    "mov 0x1c(%%esp), %%esi\n\t" "mov 0x20(%%esp), %%edi\n\t"

// 0x00608060 -- whether two tables agree on one metamethod. It takes the event
// number in esi (`mov ecx,esi; shl eax,cl`, and `[eax+esi*4+0x54]` names the
// method) and the first table in edi (`mov bl,BYTE PTR [edi+0x6]` is its first
// read of it), and its two stack arguments are the state and the second table.
// Its one caller loads both at 0x006083CD and 0x006083D1, right before the two
// pushes. Called without them the shift count and the table were whatever GCC
// had left.
#define NFS_PASS_ESI_EDI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                       \
        __asm__ volatile("push %%esi\n\t"                             \
                         "push %%edi\n\t"                             \
                         NFS_PASS_ESI_EDI_FETCH_##count                \
                         NFS_PASS2_PUSH_##count                        \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"           \
                         "call *%%eax\n\t"                            \
                         NFS_THUNK_DROP_##count                        \
                         "pop %%edi\n\t"                              \
                         "pop %%esi\n\t"                              \
                         "ret" :: "i"(target));                        \
        __builtin_unreachable();                                       \
    }

// Three registers at once: eax, esi and edi. Two of them are callee-saved and
// so are pushed, which puts stack argument K at 0xc + 4K and the three register
// arguments in the slots that follow the last of them -- the same offsets the
// esi+edi pair uses, one slot wider. eax is caller-saved and needs no saving,
// but it is an argument here, so the target address travels in ecx.
//
// 0x00846D50 -- a lap or checkpoint record -- is the address it was written
// for. It takes a count in eax (`mov ebx,eax` is its first instruction, before
// anything writes eax), the record block in esi (`mov eax,DWORD PTR [esi+0xc]`
// at 0x00846D59) and an index in edi (`mov edx,DWORD PTR [edi*4+0x90d360]` at
// 0x00846D6D), and reads two more words off the stack. Called without the
// three, the count, the block and the index are whatever GCC had left in them.
#define NFS_PASS_EAX_ESI_EDI_FETCH_0                                \
    "mov 0xc(%%esp), %%eax\n\t" "mov 0x10(%%esp), %%esi\n\t"        \
    "mov 0x14(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_ESI_EDI_FETCH_1                                \
    "mov 0x10(%%esp), %%eax\n\t" "mov 0x14(%%esp), %%esi\n\t"       \
    "mov 0x18(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_ESI_EDI_FETCH_2                                \
    "mov 0x14(%%esp), %%eax\n\t" "mov 0x18(%%esp), %%esi\n\t"       \
    "mov 0x1c(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_ESI_EDI_FETCH_3                                \
    "mov 0x18(%%esp), %%eax\n\t" "mov 0x1c(%%esp), %%esi\n\t"       \
    "mov 0x20(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_ESI_EDI_FETCH_4                                \
    "mov 0x1c(%%esp), %%eax\n\t" "mov 0x20(%%esp), %%esi\n\t"       \
    "mov 0x24(%%esp), %%edi\n\t"

#define NFS_PASS_EAX_ESI_EDI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                           \
        __asm__ volatile("push %%esi\n\t"                                 \
                         "push %%edi\n\t"                                 \
                         NFS_PASS_EAX_ESI_EDI_FETCH_##count                \
                         NFS_PASS2_PUSH_##count                            \
                         "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"               \
                         "call *%%ecx\n\t"                                \
                         NFS_THUNK_DROP_##count                            \
                         "pop %%edi\n\t"                                  \
                         "pop %%esi\n\t"                                  \
                         "ret" :: "i"(target));                            \
        __builtin_unreachable();                                           \
    }

// The same shape with eax in place of esi. Only edi has to be saved, so the
// offsets are the one-register ones and NFS_THUNK_PUSH serves for the stack
// arguments; the target address goes in ecx, because eax is an argument here.
//
// 0x00613FD0 -- the position of a key in a table -- is the address it was
// written for: the key comes in eax (`mov esi,eax` is its first instruction),
// the table in edi (`cmp ecx,DWORD PTR [edi+0x1c]`, and `push edi` when it
// falls through to the hash part), and the state alone on the stack. Its one
// caller loads all three at 0x0061406B, 0x0061406F and 0x00614070.
#define NFS_PASS_EAX_EDI_FETCH_0                                    \
    "mov 0x8(%%esp), %%eax\n\t" "mov 0xc(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_EDI_FETCH_1                                    \
    "mov 0xc(%%esp), %%eax\n\t" "mov 0x10(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_EDI_FETCH_2                                    \
    "mov 0x10(%%esp), %%eax\n\t" "mov 0x14(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_EDI_FETCH_3                                    \
    "mov 0x14(%%esp), %%eax\n\t" "mov 0x18(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_EDI_FETCH_4                                    \
    "mov 0x18(%%esp), %%eax\n\t" "mov 0x1c(%%esp), %%edi\n\t"

#define NFS_PASS_EAX_EDI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                       \
        __asm__ volatile("push %%edi\n\t"                             \
                         NFS_PASS_EAX_EDI_FETCH_##count                \
                         NFS_THUNK_PUSH_##count                        \
                         "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"           \
                         "call *%%ecx\n\t"                            \
                         NFS_THUNK_DROP_##count                        \
                         "pop %%edi\n\t"                              \
                         "ret" :: "i"(target));                        \
        __builtin_unreachable();                                       \
    }

// The same with edx between them. edx is scratch and needs no saving, so only
// edi is pushed and the offsets stay the one-register ones; the target address
// travels in ecx, because eax and edx are both arguments here.
//
// 0x0073C020 -- one entry of the colour network pulled towards four channel
// values -- is the address it was written for. It takes the entry number in
// eax (`lea ecx,[eax+eax*4]` is its first instruction), the first channel in
// edx (`sub eax,edx` at 0x0073C034) and the weight in edi (`imul eax,edi` at
// 0x0073C036), and reads the other three channels off the stack. Its one
// caller in the game, 0x0073C260, loads all three at 0x0073C3BC, 0x0073C3C7
// and 0x0073C3C2 -- the last of them two pushes before the call.
#define NFS_PASS_EAX_EDX_EDI_FETCH_0                                \
    "mov 0x8(%%esp), %%eax\n\t" "mov 0xc(%%esp), %%edx\n\t"       \
    "mov 0x10(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_EDX_EDI_FETCH_1                                \
    "mov 0xc(%%esp), %%eax\n\t" "mov 0x10(%%esp), %%edx\n\t"      \
    "mov 0x14(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_EDX_EDI_FETCH_2                                \
    "mov 0x10(%%esp), %%eax\n\t" "mov 0x14(%%esp), %%edx\n\t"     \
    "mov 0x18(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_EDX_EDI_FETCH_3                                \
    "mov 0x14(%%esp), %%eax\n\t" "mov 0x18(%%esp), %%edx\n\t"     \
    "mov 0x1c(%%esp), %%edi\n\t"
#define NFS_PASS_EAX_EDX_EDI_FETCH_4                                \
    "mov 0x18(%%esp), %%eax\n\t" "mov 0x1c(%%esp), %%edx\n\t"     \
    "mov 0x20(%%esp), %%edi\n\t"

#define NFS_PASS_EAX_EDX_EDI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                           \
        __asm__ volatile("push %%edi\n\t"                                 \
                         NFS_PASS_EAX_EDX_EDI_FETCH_##count                \
                         NFS_THUNK_PUSH_##count                            \
                         "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"               \
                         "call *%%ecx\n\t"                                \
                         NFS_THUNK_DROP_##count                            \
                         "pop %%edi\n\t"                                  \
                         "ret" :: "i"(target));                            \
        __builtin_unreachable();                                           \
    }

// The third kind, and the one the Lua bindings need. The two above are about a
// register whose value belongs to the caller; this one is about a register that
// carries an argument INTO us.
//
// MSVC 7.1 handed arguments out in registers no convention names, and the whole
// Lua binding layer is written that way: the thirty-six closure registrars at
// 0x0061A270 and after take the state in esi and the namespace in edi, and read
// the name and the upvalue off the stack. `make livein` is the check that finds
// this from the other side -- what the original reads without writing -- and no
// C++ declaration can answer it, because no calling convention GCC knows will
// deliver esi or edi.
//
// So the replacement is a naked thunk again, but pushing rather than keeping:
// the stack arguments go down first, in reverse as cdecl wants them, then the
// registers, and the body sees them all as ordinary parameters. The register
// arguments come first in the body's list, in the order the macro is named for.
//
// The offsets differ from the thunks above by exactly one word: those push a
// register before copying the arguments, and these copy first. Argument K of
// the caller sits at 4K on entry, and each copy moves it up by the four that
// esp moves down, so a run of N copies reads the same 4N every time.
#define NFS_TAKE_PUSH_0 ""
#define NFS_TAKE_PUSH_1 "push 0x4(%%esp)\n\t"
#define NFS_TAKE_PUSH_2 "push 0x8(%%esp)\n\t" "push 0x8(%%esp)\n\t"
#define NFS_TAKE_PUSH_3 \
    "push 0xc(%%esp)\n\t" "push 0xc(%%esp)\n\t" "push 0xc(%%esp)\n\t"
#define NFS_TAKE_PUSH_4                                           \
    "push 0x10(%%esp)\n\t" "push 0x10(%%esp)\n\t"                 \
    "push 0x10(%%esp)\n\t" "push 0x10(%%esp)\n\t"
// Five words: 0x007F8751 takes eax and reads five arguments off the stack.
#define NFS_TAKE_PUSH_5                                           \
    "push 0x14(%%esp)\n\t" "push 0x14(%%esp)\n\t"                 \
    "push 0x14(%%esp)\n\t" "push 0x14(%%esp)\n\t"                 \
    "push 0x14(%%esp)\n\t"

// Both registers and the copies come off together, so the drop counts two more
// words than the body's stack arguments.
#define NFS_TAKE_DROP_0 "lea 0x8(%%esp), %%esp\n\t"
#define NFS_TAKE_DROP_1 "lea 0xc(%%esp), %%esp\n\t"
#define NFS_TAKE_DROP_2 "lea 0x10(%%esp), %%esp\n\t"
#define NFS_TAKE_DROP_3 "lea 0x14(%%esp), %%esp\n\t"
#define NFS_TAKE_DROP_4 "lea 0x18(%%esp), %%esp\n\t"

// `count` is the number of arguments the game passes on the stack. The body is
// declared with the two register arguments in front of them.
#define NFS_TAKE_ESI_EDI_CDECL(count, name, params, body) \
    __attribute__((naked)) void name params {             \
        __asm__ volatile(NFS_TAKE_PUSH_##count            \
                         "push %%edi\n\t"                 \
                         "push %%esi\n\t"                 \
                         "mov %0, %%eax\n\t"              \
                         "call *%%eax\n\t"                \
                         NFS_TAKE_DROP_##count            \
                         "ret"                            \
                         :: "i"(&body));                  \
        __builtin_unreachable();                          \
    }

// The same, for the family that takes its second argument in eax. Note that
// eax must be copied before anything else touches it, and `mov %0, %%eax` is
// the one instruction here that would: the push comes first for that reason.
#define NFS_TAKE_ESI_EAX_CDECL(count, name, params, body) \
    __attribute__((naked)) void name params {             \
        __asm__ volatile(NFS_TAKE_PUSH_##count            \
                         "push %%eax\n\t"                 \
                         "push %%esi\n\t"                 \
                         "mov %0, %%eax\n\t"              \
                         "call *%%eax\n\t"                \
                         NFS_TAKE_DROP_##count            \
                         "ret"                            \
                         :: "i"(&body));                  \
        __builtin_unreachable();                          \
    }

// The same shape, and here eax carries two jobs at once: it is the argument on
// the way in and the caller's own live value on the way out. 0x00516300 is the
// first of these -- it reads the destination out of eax, never writes it, and
// its caller at 0x0051647C pushes that same eax straight into the next call.
// The copy the thunk already pushes for the body is read back before the drop,
// so the restore costs one `mov` and no extra slot.
#define NFS_TAKE_ESI_KEEP_EAX_CDECL(count, name, params, body)        \
    NFS_TAKES_ESI_EAX_CDECL __attribute__((naked)) void name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                        \
                         "push %%eax\n\t"                             \
                         "push %%esi\n\t"                             \
                         "mov %0, %%eax\n\t"                          \
                         "call *%%eax\n\t"                            \
                         "lea 0x4(%%esp), %%esp\n\t"                   \
                         "pop %%eax\n\t"                              \
                         NFS_THUNK_DROP_##count                       \
                         "ret" :: "i"(&body));                        \
        __builtin_unreachable();                                      \
    }

// The same shape with an answer. NFS_TAKE_ESI_EAX_CDECL above is declared
// void, but nothing in it throws eax away -- the drop is a `lea` and not a
// `pop` for exactly that reason -- so carrying the answer out costs only a
// type. Written first in batch 15 as a file-local macro, promoted here after
// two more batches wrote the same thing again: a thunk that lives in one
// wave file is a thunk the next agent does not find, and the third copy is
// where the copies start to disagree.
#define NFS_TAKE_ESI_EAX_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_ESI_EAX_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                           \
                         "push %%eax\n\t"                                \
                         "push %%esi\n\t"                                \
                         "mov %0, %%eax\n\t"                             \
                         "call *%%eax\n\t"                               \
                         NFS_TAKE_DROP_##count                           \
                         "ret" :: "i"(&body));                           \
        __builtin_unreachable();                                         \
    }

// One register and an answer: the object arrives in esi and nothing else does.
// Only the drop differs from the two register forms, and by exactly one word,
// because a single register goes down where they put two. The copies are
// NFS_TAKE_PUSH_ unchanged: each reads the same offset because every push moves
// both the copy and the argument by one word.
#define NFS_TAKE_ESI_DROP_0 "lea 0x4(%%esp), %%esp\n\t"
#define NFS_TAKE_ESI_DROP_1 "lea 0x8(%%esp), %%esp\n\t"
#define NFS_TAKE_ESI_DROP_2 "lea 0xc(%%esp), %%esp\n\t"
#define NFS_TAKE_ESI_DROP_3 "lea 0x10(%%esp), %%esp\n\t"
#define NFS_TAKE_ESI_DROP_4 "lea 0x14(%%esp), %%esp\n\t"
#define NFS_TAKE_ESI_DROP_5 "lea 0x18(%%esp), %%esp\n\t"

#define NFS_TAKE_ESI_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_ESI_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                       \
                         "push %%esi\n\t"                            \
                         "mov %0, %%eax\n\t"                         \
                         "call *%%eax\n\t"                           \
                         NFS_TAKE_ESI_DROP_##count                   \
                         "ret" :: "i"(&body));                       \
        __builtin_unreachable();                                     \
    }

// The same one-register shape for the other three registers MSVC hands an
// argument in. Only the register named differs; the drop is the single-register
// one above, because one register goes down whichever it is.
//
// eax is the awkward one: `mov %0, %%eax` loads the target into the very
// register that carries the argument, so the push has to come first -- the same
// order NFS_TAKE_ESI_EAX_CDECL keeps and for the same reason.
//
// ebx is callee-saved, so a caller that hands an argument in it expects it back
// unchanged. The thunk itself never writes it, and the body is an ordinary C
// function that saves it if it uses it, so nothing here has to put it back.
#define NFS_TAKE_EDX_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_EDX_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                       \
                         "push %%edx\n\t"                            \
                         "mov %0, %%eax\n\t"                         \
                         "call *%%eax\n\t"                           \
                         NFS_TAKE_ESI_DROP_##count                   \
                         "ret" :: "i"(&body));                       \
        __builtin_unreachable();                                     \
    }

// ecx outside thiscall: 0x007EC90A hands it straight to `cpuid` as the
// subleaf, never having written it. ecx is not the target register, so the
// push may come in either order; it goes first as in the edx variant.
#define NFS_TAKE_ECX_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_ECX_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                       \
                         "push %%ecx\n\t"                            \
                         "mov %0, %%eax\n\t"                         \
                         "call *%%eax\n\t"                           \
                         NFS_TAKE_ESI_DROP_##count                   \
                         "ret" :: "i"(&body));                       \
        __builtin_unreachable();                                     \
    }

#define NFS_TAKE_EAX_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_EAX_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                       \
                         "push %%eax\n\t"                            \
                         "mov %0, %%eax\n\t"                         \
                         "call *%%eax\n\t"                           \
                         NFS_TAKE_ESI_DROP_##count                   \
                         "ret" :: "i"(&body));                       \
        __builtin_unreachable();                                     \
    }

#define NFS_TAKE_EBX_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_EBX_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                       \
                         "push %%ebx\n\t"                            \
                         "mov %0, %%eax\n\t"                         \
                         "call *%%eax\n\t"                           \
                         NFS_TAKE_ESI_DROP_##count                   \
                         "ret" :: "i"(&body));                       \
        __builtin_unreachable();                                     \
    }

// The same for edi: 0x00516100, 0x00613800 and 0x0083247E read edi before
// they write it, and their callers load it right before the call.
#define NFS_TAKE_EDI_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_EDI_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                       \
                         "push %%edi\n\t"                            \
                         "mov %0, %%eax\n\t"                         \
                         "call *%%eax\n\t"                           \
                         NFS_TAKE_ESI_DROP_##count                   \
                         "ret" :: "i"(&body));                       \
        __builtin_unreachable();                                     \
    }

// NFS_TAKE_ESI_EDI_CDECL with an answer: 0x0060B780, 0x0064D9B0 and
// 0x0084D3E0 take esi and edi and answer in eax.
#define NFS_TAKE_ESI_EDI_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_ESI_EDI_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                           \
                         "push %%edi\n\t"                                \
                         "push %%esi\n\t"                                \
                         "mov %0, %%eax\n\t"                             \
                         "call *%%eax\n\t"                               \
                         NFS_TAKE_DROP_##count                           \
                         "ret" :: "i"(&body));                           \
        __builtin_unreachable();                                         \
    }

// Two registers and the stack, in every pairing the register-argument queue
// asked for: the body takes the first register named, then the second, then
// the stack words. Both registers go down before `mov %0, %%eax`, so eax may
// be one of them; the drop is the two-register one, as in
// NFS_TAKE_ESI_EDI_CDECL_R. ebx, esi and edi are callee-saved and the thunk
// never writes them.
#define NFS_TAKE_PAIR_CDECL_R_(marker, first, second, count, returns, name,  \
                               params, body)                                \
    marker __attribute__((naked)) returns name params {                     \
        __asm__ volatile(NFS_TAKE_PUSH_##count                              \
                         "push %%" #second "\n\t"                           \
                         "push %%" #first "\n\t"                            \
                         "mov %0, %%eax\n\t"                                \
                         "call *%%eax\n\t"                                  \
                         NFS_TAKE_DROP_##count                              \
                         "ret" :: "i"(&body));                              \
        __builtin_unreachable();                                            \
    }
#define NFS_TAKE_EAX_ECX_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EAX_ECX_CDECL, eax, ecx, count,        \
                           returns, name, params, body)
#define NFS_TAKE_EAX_EDX_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EAX_EDX_CDECL, eax, edx, count,        \
                           returns, name, params, body)
#define NFS_TAKE_EAX_EBX_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EAX_EBX_CDECL, eax, ebx, count,        \
                           returns, name, params, body)
#define NFS_TAKE_EAX_EDI_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EAX_EDI_CDECL, eax, edi, count,        \
                           returns, name, params, body)
#define NFS_TAKE_ECX_EBX_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_ECX_EBX_CDECL, ecx, ebx, count,        \
                           returns, name, params, body)
#define NFS_TAKE_ECX_ESI_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_ECX_ESI_CDECL, ecx, esi, count,        \
                           returns, name, params, body)
#define NFS_TAKE_ECX_EDI_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_ECX_EDI_CDECL, ecx, edi, count,        \
                           returns, name, params, body)
#define NFS_TAKE_EDX_EBX_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EDX_EBX_CDECL, edx, ebx, count,        \
                           returns, name, params, body)
#define NFS_TAKE_EDX_ESI_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EDX_ESI_CDECL, edx, esi, count,        \
                           returns, name, params, body)
#define NFS_TAKE_EDX_EDI_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EDX_EDI_CDECL, edx, edi, count,        \
                           returns, name, params, body)
#define NFS_TAKE_EBX_ESI_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EBX_ESI_CDECL, ebx, esi, count,        \
                           returns, name, params, body)
#define NFS_TAKE_EBX_EDI_CDECL_R(count, returns, name, params, body)        \
    NFS_TAKE_PAIR_CDECL_R_(NFS_TAKES_EBX_EDI_CDECL, ebx, edi, count,        \
                           returns, name, params, body)

// Four registers at once, which is what 0x004875B0 needs: MSVC handed it the
// first point in eax, the second in esi, the plane normal in edi and the
// output vector in edx, leaving only the plane origin on the stack. Nothing in
// the two-register forms above generalises to it, because the drop counts the
// registers: four of them go down where two did, so the offset is eight bytes
// further along.
//
// The body's parameters are named in the order of the macro -- eax, esi, edi,
// edx -- and the stack arguments follow them, so the pushes run backwards
// through that list: the copies first, then edx, edi, esi, and eax last.
// eax goes down before `mov %0, %%eax` writes it, for the same reason as in
// NFS_TAKE_ESI_EAX_CDECL above.
// Three registers down, so the thunk owns 0xc of stack of its own before the
// forwarded arguments begin. Off by one slot here is a silent frame shift,
// not a compile error -- the same class `make convs` was raised to catch.
#define NFS_TAKE_THREE_DROP_0 "lea 0xc(%%esp), %%esp\n\t"
#define NFS_TAKE_THREE_DROP_1 "lea 0x10(%%esp), %%esp\n\t"
#define NFS_TAKE_THREE_DROP_2 "lea 0x14(%%esp), %%esp\n\t"
#define NFS_TAKE_THREE_DROP_3 "lea 0x18(%%esp), %%esp\n\t"
#define NFS_TAKE_THREE_DROP_4 "lea 0x1c(%%esp), %%esp\n\t"

#define NFS_TAKE_FOUR_DROP_0 "lea 0x10(%%esp), %%esp\n\t"
#define NFS_TAKE_FOUR_DROP_1 "lea 0x14(%%esp), %%esp\n\t"
#define NFS_TAKE_FOUR_DROP_2 "lea 0x18(%%esp), %%esp\n\t"
#define NFS_TAKE_FOUR_DROP_3 "lea 0x1c(%%esp), %%esp\n\t"
#define NFS_TAKE_FOUR_DROP_4 "lea 0x20(%%esp), %%esp\n\t"

#define NFS_TAKE_EAX_ESI_EDI_EDX_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_EAX_ESI_EDI_EDX_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                                   \
                         "push %%edx\n\t"                                       \
                         "push %%edi\n\t"                                       \
                         "push %%esi\n\t"                                       \
                         "push %%eax\n\t"                                       \
                         "mov %0, %%eax\n\t"                                    \
                         "call *%%eax\n\t"                                      \
                         NFS_TAKE_FOUR_DROP_##count                              \
                         "ret" :: "i"(&body));                                   \
        __builtin_unreachable();                                                 \
    }

// The same four slots, filled with the registers 0x0076F010 is handed instead.
// MSVC gave TimeToClosestApproach two point pairs and no `this` at all: the
// first position rides in ecx, the second in esi, the first step in eax and
// the second in edx, and the only stack word is the float the body writes its
// closing speed into. The original's `ret` is bare, so the caller clears that
// word and the thunk must not; `lea` past its own pushes is what leaves both
// the stack and st(0) as the body left them.
//
// The push order is the parameter order read backwards, because the last push
// is the first argument. eax goes down before `mov %0, %%eax` overwrites it,
// as everywhere else in this family.
#define NFS_TAKE_ECX_ESI_EAX_EDX_CDECL_R(count, returns, name, params, body)     \
    NFS_TAKES_ECX_ESI_EAX_EDX_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                                   \
                         "push %%edx\n\t"                                        \
                         "push %%eax\n\t"                                        \
                         "push %%esi\n\t"                                        \
                         "push %%ecx\n\t"                                        \
                         "mov %0, %%eax\n\t"                                     \
                         "call *%%eax\n\t"                                       \
                         NFS_TAKE_FOUR_DROP_##count                              \
                         "ret" :: "i"(&body));                                   \
        __builtin_unreachable();                                                 \
    }

// Three registers in, none on the stack. The shape belongs to the game's own
// digit scanners: eax carries the cursor, ecx the limit and esi the word to
// fill, and the body reads no frame slot at all. The order below is the
// parameter order read backwards, because the last push is the first argument,
// and eax goes down before `mov %0, %%eax` overwrites it -- the same ordering
// rule the single-register forms above depend on. `lea` rather than three
// `pop`s is what leaves the answer in eax untouched.
// eax, esi and edi in, stack words after them. Same shape as the four-register
// form below, minus edx: reaching for that one and leaving its slot unfilled
// costs no bytes worth speaking of, but the marker then tells `make livein`
// that the replacement takes a register the original never hands it, and a
// marker that overstates is a hole in the check rather than a compile error.
#define NFS_TAKE_EAX_ESI_EDI_CDECL_R(count, returns, name, params, body)  \
    NFS_TAKES_EAX_ESI_EDI_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                            \
                         "push %%edi\n\t"                                 \
                         "push %%esi\n\t"                                 \
                         "push %%eax\n\t"                                 \
                         "mov %0, %%eax\n\t"                              \
                         "call *%%eax\n\t"                                \
                         NFS_TAKE_THREE_DROP_##count                      \
                         "ret" :: "i"(&body));                            \
        __builtin_unreachable();                                          \
    }

#define NFS_TAKE_EAX_ECX_ESI_CDECL_R(count, returns, name, params, body)  \
    NFS_TAKES_EAX_ECX_ESI_CDECL __attribute__((naked)) returns name params { \
        __asm__ volatile(NFS_TAKE_PUSH_##count                            \
                         "push %%esi\n\t"                                 \
                         "push %%ecx\n\t"                                 \
                         "push %%eax\n\t"                                 \
                         "mov %0, %%eax\n\t"                              \
                         "call *%%eax\n\t"                                \
                         NFS_TAKE_THREE_DROP_##count                      \
                         "ret" :: "i"(&body));                            \
        __builtin_unreachable();                                          \
    }

// Laying two registers down in front of a call into the game -- the mirror of
// the NFS_PASS_ family above, which carries one. Both register arguments are
// the last two in `params`, eax then esi, and neither reaches the game's stack;
// this form takes no stack arguments at all, which is every case seen so far.
// The target address goes in ecx rather than eax, because eax is an argument
// here: the one address reached this way writes ecx before it ever reads it.
#define NFS_PASS_EAX_ESI_CDECL_R(returns, name, params, target) \
    __attribute__((naked)) returns name params {                \
        __asm__ volatile("push %%esi\n\t"                       \
                         "mov 0x8(%%esp), %%eax\n\t"            \
                         "mov 0xc(%%esp), %%esi\n\t"            \
                         "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"    \
                         "call *%%ecx\n\t"                      \
                         "pop %%esi\n\t"                        \
                         "ret" :: "i"(target));                  \
        __builtin_unreachable();                                \
    }

// The same shape once more, with ebx in place of esi. 0x008572D0 is what it
// was written for: its caller opens `mov ebx,eax` on the object and hands the
// record along in eax, so the callee reads `[ebx+0x1910]` and `[ebx+0x1914]`
// without either register ever being written by it. ebx is callee-saved, so
// the thunk puts it back before it returns; esi in the macro above does not
// need that because the caller there owns it.
#define NFS_PASS_EAX_EBX_CDECL_R(returns, name, params, target) \
    __attribute__((naked)) returns name params {                \
        __asm__ volatile("push %%ebx\n\t"                       \
                         "mov 0x8(%%esp), %%eax\n\t"            \
                         "mov 0xc(%%esp), %%ebx\n\t"            \
                         "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"    \
                         "call *%%ecx\n\t"                      \
                         "pop %%ebx\n\t"                        \
                         "ret" :: "i"(target));                  \
        __builtin_unreachable();                                \
    }

// The same with edi between them: eax, edi and ebx, nothing on the stack.
// Both callee-saved registers are put back; the target travels in ecx.
//
// 0x0084FE10 -- answer a control packet -- is the address it was written
// for: the connection in eax (`mov esi,eax` at 0x0084FE11), the record in edi
// (`cmp DWORD PTR [edi],0x0` at 0x0084FE13) and the peer address in ebx
// (`push ebx` at 0x0084FE41 and 0x0084FE68, ebx never written), bare `ret`.
#define NFS_PASS_EAX_EDI_EBX_CDECL_R(returns, name, params, target) \
    __attribute__((naked)) returns name params {                    \
        __asm__ volatile("push %%ebx\n\t"                           \
                         "push %%edi\n\t"                           \
                         "mov 0xc(%%esp), %%eax\n\t"                \
                         "mov 0x10(%%esp), %%edi\n\t"               \
                         "mov 0x14(%%esp), %%ebx\n\t"               \
                         "mov " NFS_ASM_IMM(0) ", %%ecx\n\t"        \
                         "call *%%ecx\n\t"                          \
                         "pop %%edi\n\t"                            \
                         "pop %%ebx\n\t"                            \
                         "ret" :: "i"(target));                      \
        __builtin_unreachable();                                    \
    }

// Seven more register sets for calls into the game, each with `count` stack
// arguments. The layout is the one above: in `params` the stack arguments
// come first, in push order reversed, and the register arguments after them,
// in the order the macro's name gives. The offsets are written as assembler
// expressions over `count` instead of one FETCH table per family; every one
// of them is read off our own frame after the saves, before anything is
// pushed. The target rides in a register that carries no argument.
//
// esi, ebx: 0x007ED83C (its three callers 0x007ED960, 0x007ED9A6,
// 0x007EDABB) and 0x008255F3 (called from 0x008256EE). Also serves ebx+esi,
// and ebx+edi below serves edi+ebx: the order in `params` is ours to choose.
#define NFS_PASS_ESI_EBX_CDECL_R(count, returns, name, params, target)   \
    __attribute__((naked)) returns name params {                         \
        __asm__ volatile("push %%esi\n\t"                               \
                         "push %%ebx\n\t"                               \
                         "mov 0xc+4*" #count "(%%esp), %%esi\n\t"       \
                         "mov 0x10+4*" #count "(%%esp), %%ebx\n\t"      \
                         NFS_PASS2_PUSH_##count                          \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"             \
                         "call *%%eax\n\t"                              \
                         NFS_THUNK_DROP_##count                          \
                         "pop %%ebx\n\t"                                \
                         "pop %%esi\n\t"                                \
                         "ret" :: "i"(target));                          \
        __builtin_unreachable();                                         \
    }

// ebx, edi: 0x0060BEA0 (called from 0x0060E250, 0x006111F0 and 0x0060BF20).
#define NFS_PASS_EBX_EDI_CDECL_R(count, returns, name, params, target)   \
    __attribute__((naked)) returns name params {                         \
        __asm__ volatile("push %%ebx\n\t"                               \
                         "push %%edi\n\t"                               \
                         "mov 0xc+4*" #count "(%%esp), %%ebx\n\t"       \
                         "mov 0x10+4*" #count "(%%esp), %%edi\n\t"      \
                         NFS_PASS2_PUSH_##count                          \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"             \
                         "call *%%eax\n\t"                              \
                         NFS_THUNK_DROP_##count                          \
                         "pop %%edi\n\t"                                \
                         "pop %%ebx\n\t"                                \
                         "ret" :: "i"(target));                          \
        __builtin_unreachable();                                         \
    }

// ecx, edx, edi: 0x004A0B10, called from 0x004A0B90, 0x004A0BD0,
// 0x004A0C10, 0x004A0CD0 and 0x004A0D10 with one stack word; its answer is
// a byte in al.
#define NFS_PASS_ECX_EDX_EDI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                           \
        __asm__ volatile("push %%edi\n\t"                                 \
                         "mov 0x8+4*" #count "(%%esp), %%ecx\n\t"         \
                         "mov 0xc+4*" #count "(%%esp), %%edx\n\t"         \
                         "mov 0x10+4*" #count "(%%esp), %%edi\n\t"        \
                         NFS_THUNK_PUSH_##count                            \
                         "mov " NFS_ASM_IMM(0) ", %%eax\n\t"               \
                         "call *%%eax\n\t"                                \
                         NFS_THUNK_DROP_##count                            \
                         "pop %%edi\n\t"                                  \
                         "ret" :: "i"(target));                            \
        __builtin_unreachable();                                           \
    }

// eax, ecx, edi: the calls from 0x00615180 and 0x006150E0.
#define NFS_PASS_EAX_ECX_EDI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                           \
        __asm__ volatile("push %%edi\n\t"                                 \
                         "mov 0x8+4*" #count "(%%esp), %%eax\n\t"         \
                         "mov 0xc+4*" #count "(%%esp), %%ecx\n\t"         \
                         "mov 0x10+4*" #count "(%%esp), %%edi\n\t"        \
                         NFS_THUNK_PUSH_##count                            \
                         "mov " NFS_ASM_IMM(0) ", %%edx\n\t"               \
                         "call *%%edx\n\t"                                \
                         NFS_THUNK_DROP_##count                            \
                         "pop %%edi\n\t"                                  \
                         "ret" :: "i"(target));                            \
        __builtin_unreachable();                                           \
    }

// eax, ecx, esi: 0x00515D20, called from 0x005252D0 and 0x005253B0.
#define NFS_PASS_EAX_ECX_ESI_CDECL_R(count, returns, name, params, target) \
    __attribute__((naked)) returns name params {                           \
        __asm__ volatile("push %%esi\n\t"                                 \
                         "mov 0x8+4*" #count "(%%esp), %%eax\n\t"         \
                         "mov 0xc+4*" #count "(%%esp), %%ecx\n\t"         \
                         "mov 0x10+4*" #count "(%%esp), %%esi\n\t"        \
                         NFS_THUNK_PUSH_##count                            \
                         "mov " NFS_ASM_IMM(0) ", %%edx\n\t"               \
                         "call *%%edx\n\t"                                \
                         NFS_THUNK_DROP_##count                            \
                         "pop %%esi\n\t"                                  \
                         "ret" :: "i"(target));                            \
        __builtin_unreachable();                                           \
    }

// eax, ecx, esi, edi: the DER reader 0x00858D10, every call of which from
// 0x00858E00 loads all four.
#define NFS_PASS_EAX_ECX_ESI_EDI_CDECL_R(count, returns, name, params,    \
                                         target)                          \
    __attribute__((naked)) returns name params {                           \
        __asm__ volatile("push %%esi\n\t"                                 \
                         "push %%edi\n\t"                                 \
                         "mov 0xc+4*" #count "(%%esp), %%eax\n\t"         \
                         "mov 0x10+4*" #count "(%%esp), %%ecx\n\t"        \
                         "mov 0x14+4*" #count "(%%esp), %%esi\n\t"        \
                         "mov 0x18+4*" #count "(%%esp), %%edi\n\t"        \
                         NFS_PASS2_PUSH_##count                            \
                         "mov " NFS_ASM_IMM(0) ", %%edx\n\t"               \
                         "call *%%edx\n\t"                                \
                         NFS_THUNK_DROP_##count                            \
                         "pop %%edi\n\t"                                  \
                         "pop %%esi\n\t"                                  \
                         "ret" :: "i"(target));                            \
        __builtin_unreachable();                                           \
    }


// eax, ecx, edx, edi: 0x00614340, called from 0x006146E0. No scratch
// register is left, so the target rides in ebx, which is saved with edi.
#define NFS_PASS_EAX_ECX_EDX_EDI_CDECL_R(count, returns, name, params,    \
                                         target)                          \
    __attribute__((naked)) returns name params {                           \
        __asm__ volatile("push %%ebx\n\t"                                 \
                         "push %%edi\n\t"                                 \
                         "mov 0xc+4*" #count "(%%esp), %%eax\n\t"         \
                         "mov 0x10+4*" #count "(%%esp), %%ecx\n\t"        \
                         "mov 0x14+4*" #count "(%%esp), %%edx\n\t"        \
                         "mov 0x18+4*" #count "(%%esp), %%edi\n\t"        \
                         NFS_PASS2_PUSH_##count                            \
                         "mov " NFS_ASM_IMM(0) ", %%ebx\n\t"               \
                         "call *%%ebx\n\t"                                \
                         NFS_THUNK_DROP_##count                            \
                         "pop %%edi\n\t"                                  \
                         "pop %%ebx\n\t"                                  \
                         "ret" :: "i"(target));                            \
        __builtin_unreachable();                                           \
    }

// Four registers laid down in front of a call that also carries one argument
// on the stack, which is more than any macro above can do. 0x00607FE0 is the
// interpreter's tag-method call and its only caller is luaV_settable at
// 0x0060BF90: the method itself goes on the stack, the table rides in eax, the
// value in ecx, the key in edx and the state in esi, and 0x00607FE0 reads all
// four before it writes any of them.
//
// The target address goes in ebx, because eax, ecx and edx are arguments here.
// ebx and esi are callee-saved and both are put back. The stack argument is
// forwarded last, after the four registers have been read, so every offset
// below is the one the two saves leave behind: the return address at 0x8, the
// stack argument at 0xc, and the four register arguments after it.
#define NFS_PASS_EAX_ECX_EDX_ESI_CDECL(name, params, target)    \
    __attribute__((naked)) void name params {                   \
        __asm__ volatile("push %%ebx\n\t"                       \
                         "push %%esi\n\t"                       \
                         "mov " NFS_ASM_IMM(0) ", %%ebx\n\t"    \
                         "mov 0x10(%%esp), %%eax\n\t"           \
                         "mov 0x14(%%esp), %%ecx\n\t"           \
                         "mov 0x18(%%esp), %%edx\n\t"           \
                         "mov 0x1c(%%esp), %%esi\n\t"           \
                         "push 0xc(%%esp)\n\t"                  \
                         "call *%%ebx\n\t"                      \
                         "lea 0x4(%%esp), %%esp\n\t"            \
                         "pop %%esi\n\t"                        \
                         "pop %%ebx\n\t"                        \
                         "ret" :: "i"(target));                  \
        __builtin_unreachable();                                \
    }

// Three and four registers into a body, stack words after them, caller
// cleans: the same shape as NFS_TAKE_PAIR_CDECL_R_ with more slots. The body
// takes the registers in the order of the name, then the stack words. All of
// them go down before `mov %0, %%eax`, so eax may be one of them. Each named
// family below says which body asked for it.
#define NFS_TAKE_TRIPLE_CDECL_R_(marker, first, second, third, count,       \
                                 returns, name, params, body)               \
    marker __attribute__((naked)) returns name params {                     \
        __asm__ volatile(NFS_TAKE_PUSH_##count                              \
                         "push %%" #third "\n\t"                            \
                         "push %%" #second "\n\t"                           \
                         "push %%" #first "\n\t"                            \
                         "mov %0, %%eax\n\t"                                \
                         "call *%%eax\n\t"                                  \
                         NFS_TAKE_THREE_DROP_##count                        \
                         "ret" :: "i"(&body));                              \
        __builtin_unreachable();                                            \
    }
#define NFS_TAKE_QUAD_CDECL_R_(marker, first, second, third, fourth, count, \
                               returns, name, params, body)                 \
    marker __attribute__((naked)) returns name params {                     \
        __asm__ volatile(NFS_TAKE_PUSH_##count                              \
                         "push %%" #fourth "\n\t"                           \
                         "push %%" #third "\n\t"                            \
                         "push %%" #second "\n\t"                           \
                         "push %%" #first "\n\t"                            \
                         "mov %0, %%eax\n\t"                                \
                         "call *%%eax\n\t"                                  \
                         NFS_TAKE_FOUR_DROP_##count                         \
                         "ret" :: "i"(&body));                              \
        __builtin_unreachable();                                            \
    }

// 0x005B0400.
#define NFS_TAKE_ECX_ESI_EDX_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_ECX_ESI_EDX_CDECL, ecx, esi, edx,    \
                             count, returns, name, params, body)
// 0x00654170, 0x005B6FE0.
#define NFS_TAKE_EAX_ECX_EBX_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_EAX_ECX_EBX_CDECL, eax, ecx, ebx,    \
                             count, returns, name, params, body)
// 0x0064FF50, 0x0060C200, 0x00615000.
#define NFS_TAKE_EAX_ECX_EDI_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_EAX_ECX_EDI_CDECL, eax, ecx, edi,    \
                             count, returns, name, params, body)
// 0x00851080, 0x00834C9B, 0x0060E480.
#define NFS_TAKE_EAX_EBX_EDI_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_EAX_EBX_EDI_CDECL, eax, ebx, edi,    \
                             count, returns, name, params, body)
// 0x0060E5A0, 0x0073C020.
#define NFS_TAKE_EAX_EDX_EDI_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_EAX_EDX_EDI_CDECL, eax, edx, edi,    \
                             count, returns, name, params, body)
// 0x0084FE10, whose callers already pass through
// NFS_PASS_EAX_EDI_EBX_CDECL_R.
#define NFS_TAKE_EAX_EDI_EBX_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_EAX_EDI_EBX_CDECL, eax, edi, ebx,    \
                             count, returns, name, params, body)
// 0x00864E10.
#define NFS_TAKE_ECX_ESI_EDI_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_ECX_ESI_EDI_CDECL, ecx, esi, edi,    \
                             count, returns, name, params, body)
// 0x004A0B10.
#define NFS_TAKE_ECX_EDX_EDI_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_ECX_EDX_EDI_CDECL, ecx, edx, edi,    \
                             count, returns, name, params, body)
// 0x0085C770.
#define NFS_TAKE_ESI_EDI_EBX_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_ESI_EDI_EBX_CDECL, esi, edi, ebx,    \
                             count, returns, name, params, body)
// 0x008359A0.
#define NFS_TAKE_EBX_ESI_EDI_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_EBX_ESI_EDI_CDECL, ebx, esi, edi,    \
                             count, returns, name, params, body)
// 0x00858D10.
#define NFS_TAKE_EAX_EDI_ECX_ESI_CDECL_R(count, returns, name, params, body) \
    NFS_TAKE_QUAD_CDECL_R_(NFS_TAKES_EAX_EDI_ECX_ESI_CDECL, eax, edi, ecx,   \
                           esi, count, returns, name, params, body)
// 0x0076C500.
#define NFS_TAKE_ESI_EDI_EAX_EBX_CDECL_R(count, returns, name, params, body) \
    NFS_TAKE_QUAD_CDECL_R_(NFS_TAKES_ESI_EDI_EAX_EBX_CDECL, esi, edi, eax,   \
                           ebx, count, returns, name, params, body)
// 0x00614340.
#define NFS_TAKE_EDX_ECX_EAX_EDI_CDECL_R(count, returns, name, params, body) \
    NFS_TAKE_QUAD_CDECL_R_(NFS_TAKES_EDX_ECX_EAX_EDI_CDECL, edx, ecx, eax,   \
                           edi, count, returns, name, params, body)
// 0x0083DC70: cursor in eax, range table in edx, substitute byte in bl.
#define NFS_TAKE_EAX_EDX_EBX_CDECL_R(count, returns, name, params, body)    \
    NFS_TAKE_TRIPLE_CDECL_R_(NFS_TAKES_EAX_EDX_EBX_CDECL, eax, edx, ebx,    \
                             count, returns, name, params, body)
// 0x007E89A0: records in ecx, count in edx, keys in esi and edi.
#define NFS_TAKE_ECX_EDX_ESI_EDI_CDECL_R(count, returns, name, params, body) \
    NFS_TAKE_QUAD_CDECL_R_(NFS_TAKES_ECX_EDX_ESI_EDI_CDECL, ecx, edx, esi,   \
                           edi, count, returns, name, params, body)

// Calls into the game with any set of registers and any number of stack
// words, caller cleaning. Parameters as in every PASS family: the stack words
// first, then the registers in the order of the name. The thunk puts down all
// four callee-saved registers whatever the set, so every offset is the same:
// the first stack word at 0x14, the first register argument right after the
// last stack word. The registers are read first; then `.rept` copies the
// stack words, every `push` from one offset because each moves esp by the
// word it copies. ebp carries the target, since no set here passes ebp.
#define NFS_PASS_LOAD_(reg, index, count)                                   \
    "mov 0x14+4*" #count "+4*" #index "(%%esp), %%" #reg "\n\t"
#define NFS_PASS_REGS_CDECL_R_(count, returns, name, params, target, loads) \
    __attribute__((naked)) returns name params {                            \
        __asm__ volatile("push %%ebx\n\t"                                   \
                         "push %%esi\n\t"                                   \
                         "push %%edi\n\t"                                   \
                         "push %%ebp\n\t"                                   \
                         loads                                              \
                         ".rept " #count "\n\t"                             \
                         "push 0x10+4*" #count "(%%esp)\n\t"                \
                         ".endr\n\t"                                        \
                         "mov " NFS_ASM_IMM(0) ", %%ebp\n\t"                \
                         "call *%%ebp\n\t"                                  \
                         "lea 4*" #count "(%%esp), %%esp\n\t"               \
                         "pop %%ebp\n\t"                                    \
                         "pop %%edi\n\t"                                    \
                         "pop %%esi\n\t"                                    \
                         "pop %%ebx\n\t"                                    \
                         "ret" :: "i"(target));                             \
        __builtin_unreachable();                                            \
    }
#define NFS_PASS1_(a, count, returns, name, params, target)                 \
    NFS_PASS_REGS_CDECL_R_(count, returns, name, params, target,            \
                           NFS_PASS_LOAD_(a, 0, count))
#define NFS_PASS2_(a, b, count, returns, name, params, target)              \
    NFS_PASS_REGS_CDECL_R_(count, returns, name, params, target,            \
                           NFS_PASS_LOAD_(a, 0, count)                      \
                           NFS_PASS_LOAD_(b, 1, count))
#define NFS_PASS3_(a, b, c, count, returns, name, params, target)           \
    NFS_PASS_REGS_CDECL_R_(count, returns, name, params, target,            \
                           NFS_PASS_LOAD_(a, 0, count)                      \
                           NFS_PASS_LOAD_(b, 1, count)                      \
                           NFS_PASS_LOAD_(c, 2, count))
#define NFS_PASS4_(a, b, c, d, count, returns, name, params, target)        \
    NFS_PASS_REGS_CDECL_R_(count, returns, name, params, target,            \
                           NFS_PASS_LOAD_(a, 0, count)                      \
                           NFS_PASS_LOAD_(b, 1, count)                      \
                           NFS_PASS_LOAD_(c, 2, count)                      \
                           NFS_PASS_LOAD_(d, 3, count))

// 0x0085BDA0 from 0x0085CD00.
#define NFS_PASS_ECX_CDECL_R(count, returns, name, params, target)          \
    NFS_PASS1_(ecx, count, returns, name, params, target)
// 0x008448F0 from 0x008449B0.
#define NFS_PASS_EAX_ECX_CDECL_R(count, returns, name, params, target)      \
    NFS_PASS2_(eax, ecx, count, returns, name, params, target)
// From 0x00851410.
#define NFS_PASS_ECX_EBX_CDECL_R(count, returns, name, params, target)      \
    NFS_PASS2_(ecx, ebx, count, returns, name, params, target)
// 0x00825413 from 0x008256EE and 0x00825636.
#define NFS_PASS_ECX_EDI_CDECL_R(count, returns, name, params, target)      \
    NFS_PASS2_(ecx, edi, count, returns, name, params, target)
// The two below take stack words, which NFS_PASS_EAX_ESI_CDECL_R and
// NFS_PASS_EAX_EBX_CDECL_R do not: 0x008638A0 from 0x00863A40, and the
// callees of 0x00833C45 and 0x0085CA00.
#define NFS_PASS_EAX_ESI_STACK_CDECL_R(count, returns, name, params, target) \
    NFS_PASS2_(eax, esi, count, returns, name, params, target)
#define NFS_PASS_EAX_EBX_STACK_CDECL_R(count, returns, name, params, target) \
    NFS_PASS2_(eax, ebx, count, returns, name, params, target)
// 0x00864E10 from 0x00865490 and 0x00864F40.
#define NFS_PASS_ECX_ESI_EDI_CDECL_R(count, returns, name, params, target)  \
    NFS_PASS3_(ecx, esi, edi, count, returns, name, params, target)
// With stack words and an answer, which NFS_PASS_EAX_ECX_EDX_ESI_CDECL has
// not: the callee of 0x008541E0.
#define NFS_PASS_EAX_ECX_EDX_ESI_STACK_CDECL_R(count, returns, name, params, \
                                               target)                       \
    NFS_PASS4_(eax, ecx, edx, esi, count, returns, name, params, target)
// 0x00497A90 from 0x00498420: ComposeBoth takes ecx, esi, eax, edx.
#define NFS_PASS_ECX_ESI_EAX_EDX_CDECL_R(count, returns, name, params, target) \
    NFS_PASS4_(ecx, esi, eax, edx, count, returns, name, params, target)
// Two more sets the register-argument queue logged.
// 0x00856070 from 0x008563D0.
#define NFS_PASS_EDX_EBX_CDECL_R(count, returns, name, params, target)      \
    NFS_PASS2_(edx, ebx, count, returns, name, params, target)
#define NFS_PASS_EDX_ESI_CDECL_R(count, returns, name, params, target)      \
    NFS_PASS2_(edx, esi, count, returns, name, params, target)
#define NFS_PASS_EAX_EBX_ESI_EDI_CDECL_R(count, returns, name, params,      \
                                         target)                            \
    NFS_PASS4_(eax, ebx, esi, edi, count, returns, name, params, target)
// 0x0085C770 from 0x0085CA00: esi, edi and ebx, two stack words.
#define NFS_PASS_ESI_EDI_EBX_CDECL_R(count, returns, name, params, target)  \
    NFS_PASS3_(esi, edi, ebx, count, returns, name, params, target)
// 0x004875B0 from 0x004879B0: eax, esi, edi and edx, one stack word.
#define NFS_PASS_EAX_ESI_EDI_EDX_CDECL_R(count, returns, name, params,      \
                                         target)                            \
    NFS_PASS4_(eax, esi, edi, edx, count, returns, name, params, target)
// eax, edi and ebx with stack words: 0x0060E480 from lua_getinfo 0x00614F40,
// two stack words and the answer in eax (`mov ebx,eax` at 0x00614F84).
#define NFS_PASS_EAX_EDI_EBX_STACK_CDECL_R(count, returns, name, params,    \
                                           target)                          \
    NFS_PASS3_(eax, edi, ebx, count, returns, name, params, target)
// 0x007F369D from 0x007F3767 and 0x007F37E7, one stack word.
#define NFS_PASS_EDX_EDI_CDECL_R(count, returns, name, params, target)      \
    NFS_PASS2_(edx, edi, count, returns, name, params, target)
// 0x0083DB90 from 0x0083DE40, and 0x00864140 from 0x00864210.
#define NFS_PASS_ECX_ESI_CDECL_R(count, returns, name, params, target)      \
    NFS_PASS2_(ecx, esi, count, returns, name, params, target)

// The same three registers, said in the head of a definition rather than by a
// macro that writes the definition itself. A template cannot go through
// NFS_TAKE_ESI_EDI_CDECL -- the macro takes a name, and `BindClosure<Body>` is
// not one -- so the Lua registrars write their thunk out by hand and mark it
// with this. The marker expands to nothing; it exists so that `make livein`
// can read from the head what no calling convention can say, which is that
// this replacement does receive esi and edi from its caller. Getting it wrong
// costs a silent hole in the check, not a compile error, so the name spells
// the registers in the same order and case as the macro above.
#define NFS_TAKES_EAX_ESI_EDI_CDECL
#define NFS_TAKES_EAX_ECX_ESI_CDECL
#define NFS_TAKES_ESI_EDI_CDECL
#define NFS_TAKES_ESI_EAX_CDECL
#define NFS_TAKES_ESI_CDECL
#define NFS_TAKES_EAX_ESI_EDI_EDX_CDECL
#define NFS_TAKES_ECX_ESI_EAX_EDX_CDECL
#define NFS_TAKES_EDX_CDECL
#define NFS_TAKES_ECX_CDECL
#define NFS_TAKES_EAX_CDECL
#define NFS_TAKES_EBX_CDECL
#define NFS_TAKES_EDI_CDECL
#define NFS_TAKES_EAX_ECX_CDECL
#define NFS_TAKES_EAX_EDX_CDECL
#define NFS_TAKES_EAX_EBX_CDECL
#define NFS_TAKES_EAX_EDI_CDECL
#define NFS_TAKES_ECX_EBX_CDECL
#define NFS_TAKES_ECX_ESI_CDECL
#define NFS_TAKES_ECX_EDI_CDECL
#define NFS_TAKES_EDX_EBX_CDECL
#define NFS_TAKES_EDX_ESI_CDECL
#define NFS_TAKES_EDX_EDI_CDECL
#define NFS_TAKES_EBX_ESI_CDECL
#define NFS_TAKES_EBX_EDI_CDECL
#define NFS_TAKES_EAX_ECX_EDI_CDECL
#define NFS_TAKES_EAX_EBX_EDI_CDECL
#define NFS_TAKES_EAX_EDX_EDI_CDECL
#define NFS_TAKES_EAX_EDI_EBX_CDECL
#define NFS_TAKES_ECX_ESI_EDI_CDECL
#define NFS_TAKES_ECX_EDX_EDI_CDECL
#define NFS_TAKES_ESI_EDI_EBX_CDECL
#define NFS_TAKES_EBX_ESI_EDI_CDECL
#define NFS_TAKES_EAX_EDI_ECX_ESI_CDECL
#define NFS_TAKES_ESI_EDI_EAX_EBX_CDECL
#define NFS_TAKES_EDX_ECX_EAX_EDI_CDECL
#define NFS_TAKES_ECX_EDX_CDECL
#define NFS_TAKES_ECX_ESI_EDX_CDECL
#define NFS_TAKES_EAX_ECX_EBX_CDECL
#define NFS_TAKES_EAX_EDX_EBX_CDECL
#define NFS_TAKES_ECX_EDX_ESI_EDI_CDECL
// The unwind helpers in sehunwind.cpp and platform/native_unwind.cpp
// take the frame in ebp and a code or funclet in eax and ecx, on top of
// stdcall stack words.
#define NFS_TAKES_EAX_EBP_STDCALL
#define NFS_TAKES_EAX_ECX_EBP_STDCALL
// Bodies of the CRT's x87 and SEH helpers, naked copies of the
// original: they read the caller's frame in ebp or ebx and pass codes
// in eax, ecx and edx between each other.
#define NFS_TAKES_EBP_CDECL
#define NFS_TAKES_EBP_EDX_CDECL
#define NFS_TAKES_EBP_ECX_CDECL
#define NFS_TAKES_EBP_EBX_CDECL
