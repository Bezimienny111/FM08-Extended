#include <windows.h>
#include <stdio.h>
#include <string.h>

// Owned synthetic pages only. The emitted C# tail has the exact European
// setup stack shape: saved EBP, two locals, return address; no FM execution.
static __declspec(naked) int __cdecl invoke(void)
{
    __asm {
        push ebp
        push ebx
        push esi
        push edi
        mov dword ptr ds:[10000808h], esp
        push offset returned
        push 22222222h
        push 11111111h
        push 87654321h
        mov ebp, 12345000h
        mov eax, 11112222h
        mov ecx, 22223333h
        mov edx, 33334444h
        mov ebx, 44445555h
        mov esi, 55556666h
        mov edi, 66667777h
        push 246h
        popfd
        push 10000000h
        ret
returned:
        mov dword ptr ds:[10000820h], eax
        mov dword ptr ds:[10000824h], ecx
        mov dword ptr ds:[10000828h], edx
        mov dword ptr ds:[1000082Ch], ebx
        mov dword ptr ds:[10000830h], esi
        mov dword ptr ds:[10000834h], edi
        mov dword ptr ds:[10000838h], ebp
        mov dword ptr ds:[1000080Ch], esp
        pushfd
        pop eax
        mov dword ptr ds:[1000083Ch], eax
        // Replay the original tail's ADD on the same numeric stack value.
        // ADD ESP,8 legitimately changes arithmetic flags after POPFD.
        mov eax, esp
        sub eax, 12
        add eax, 8
        pushfd
        pop eax
        mov dword ptr ds:[10000840h], eax
        pop edi
        pop esi
        pop ebx
        pop ebp
        xor eax, eax
        ret
    }
}
static unsigned int read32(unsigned int address) { return *(unsigned int *)address; }
int main(int argc, char **argv)
{
    FILE *f;
    unsigned char code[128];
    size_t length;
    // callback(group), cdecl: capture, deliberately clobber volatile GPRs,
    // arithmetic flags and DF, then return. The tail must restore all of them.
    const unsigned char callback[] = {0x8B,0x44,0x24,4,0xA3,0,8,0,0x10,
        0xFF,5,4,8,0,0x10,0x31,0xC0,0x31,0xC9,0x31,0xD2,0xF9,0xFD,0xC3};
    if (argc != 2 || !(f = fopen(argv[1], "rb"))) return 2;
    length = fread(code, 1, sizeof code, f); fclose(f);
    if (length < 15 || length == sizeof code || sizeof(void *) != 4) return 3;
    if (VirtualAlloc((void *)0x10000000, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) != (void *)0x10000000) return 4;
    memcpy((void *)0x10000000, code, length);
    memcpy((void *)0x10000100, callback, sizeof callback);
    { DWORD old; if (!VirtualProtect((void *)0x10000000, 0x1000, PAGE_EXECUTE_READWRITE, &old)) return 5; }
    if (!FlushInstructionCache(GetCurrentProcess(), (void *)0x10000000, 0x200)) return 6;
    if (invoke() || read32(0x10000800) != 0x12345000 || read32(0x10000804) != 1
        || read32(0x10000808) != read32(0x1000080C)
        || read32(0x10000820) != 0x11112222 || read32(0x10000824) != 0x22223333
        || read32(0x10000828) != 0x33334444 || read32(0x1000082C) != 0x44445555
        || read32(0x10000830) != 0x55556666 || read32(0x10000834) != 0x66667777
        || read32(0x10000838) != 0x87654321 || (read32(0x1000083C) & 0x400) != 0
        || (read32(0x1000083C) & 0x8D5) != (read32(0x10000840) & 0x8D5)) {
        unsigned int at;
        puts("FAIL emitted European setup tail ABI");
        for (at = 0x10000800; at <= 0x1000083C; at += 4) printf("%08X=%08X\n", at, read32(at));
        return 7;
    }
    puts("PASS emitted European setup tail: callback/stack/all GPRs/flags/DF/native epilogue; owned x86 process only");
    return 0;
}
