#pragma once

// Fixed operations reconstructed from the PC executable. Candidate source calls these helpers;
// arbitrary inline assembly in submissions remains forbidden. Transform labels allow one use per function.
#define fnv_X87TransformVectors(n,src,dst,matrix) __asm { \
__asm mov edx, n \
__asm cmp edx, 0 \
__asm jne La74895 \
__asm jmp La748fb \
__asm La74895: \
__asm mov eax, src \
__asm mov ebx, dst \
__asm mov ecx, matrix \
__asm La7489e: \
__asm fld dword ptr [eax] \
__asm fmul dword ptr [ecx] \
__asm fld dword ptr [eax + 4] \
__asm fmul dword ptr [ecx + 4] \
__asm fld dword ptr [eax + 8] \
__asm fmul dword ptr [ecx + 8] \
__asm fxch st(1) \
__asm faddp st(2), st(0) \
__asm fld dword ptr [eax] \
__asm fmul dword ptr [ecx + 0xc] \
__asm fxch st(2) \
__asm faddp st(1), st(0) \
__asm fxch st(1) \
__asm fld dword ptr [eax + 4] \
__asm fmul dword ptr [ecx + 0x10] \
__asm fld dword ptr [eax + 8] \
__asm fmul dword ptr [ecx + 0x14] \
__asm fxch st(3) \
__asm fstp dword ptr [ebx] \
__asm faddp st(1), st(0) \
__asm fld dword ptr [eax] \
__asm fmul dword ptr [ecx + 0x18] \
__asm fxch st(2) \
__asm faddp st(1), st(0) \
__asm fld dword ptr [eax + 4] \
__asm fmul dword ptr [ecx + 0x1c] \
__asm fld dword ptr [eax + 8] \
__asm fmul dword ptr [ecx + 0x20] \
__asm fxch st(1) \
__asm faddp st(3), st(0) \
__asm fxch st(1) \
__asm fstp dword ptr [ebx + 4] \
__asm faddp st(1), st(0) \
__asm add eax, 0xc \
__asm add ebx, 0xc \
__asm fstp dword ptr [ebx - 4] \
__asm dec edx \
__asm jne La7489e \
__asm La748fb: \
}

#define fnv_X87TransformPoints(n,src,dst,matrix,tx,ty,tz) __asm { \
__asm mov edx, n \
__asm cmp edx, 0 \
__asm jne La74985 \
__asm jmp La749fe \
__asm La74985: \
__asm mov eax, src \
__asm mov ebx, dst \
__asm mov ecx, matrix \
__asm La7498e: \
__asm fld dword ptr [eax] \
__asm fmul dword ptr [ecx] \
__asm fld dword ptr [eax + 4] \
__asm fmul dword ptr [ecx + 4] \
__asm fld dword ptr [eax + 8] \
__asm fmul dword ptr [ecx + 8] \
__asm fxch st(1) \
__asm faddp st(2), st(0) \
__asm fld dword ptr [eax] \
__asm fmul dword ptr [ecx + 0xc] \
__asm fxch st(2) \
__asm faddp st(1), st(0) \
__asm fxch st(1) \
__asm fld dword ptr [eax + 4] \
__asm fmul dword ptr [ecx + 0x10] \
__asm fld dword ptr [eax + 8] \
__asm fmul dword ptr [ecx + 0x14] \
__asm fxch st(1) \
__asm faddp st(2), st(0) \
__asm fxch st(2) \
__asm fadd tx \
__asm fld dword ptr [ecx + 0x18] \
__asm fxch st(2) \
__asm faddp st(3), st(0) \
__asm fxch st(1) \
__asm fmul dword ptr [eax] \
__asm fld dword ptr [ecx + 0x1c] \
__asm fld dword ptr [ecx + 0x20] \
__asm fxch st(1) \
__asm fmul dword ptr [eax + 4] \
__asm fxch st(4) \
__asm fadd ty \
__asm fxch st(1) \
__asm fmul dword ptr [eax + 8] \
__asm fxch st(4) \
__asm faddp st(2), st(0) \
__asm fxch st(2) \
__asm fstp dword ptr [ebx] \
__asm faddp st(2), st(0) \
__asm fstp dword ptr [ebx + 4] \
__asm fadd tz \
__asm add eax, 0xc \
__asm add ebx, 0xc \
__asm fstp dword ptr [ebx - 4] \
__asm dec edx \
__asm jne La7498e \
__asm La749fe: \
}
