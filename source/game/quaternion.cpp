#include "game/quaternion.h"

#include "game/game.h"
#include "game/util.h"

#include <d3dx9.h>

#include <math.h>
#include <string.h>
// g_quaternionOppositeThreshold moved to util.cpp (R5 0x100ed478); asm-pinned floats moved to gui.cpp

// R5 address to verify
void GameQuaternionToMatrixComponents(const GameQuaternion* quaternion, CMatrix* matrix)
{
    GameQuaternionComponentsToMatrix(quaternion->w, quaternion->x, quaternion->y, quaternion->z, &matrix->right.x, &matrix->right.y, &matrix->right.z, &matrix->up.x, &matrix->up.y,
                                     &matrix->up.z, &matrix->at.x, &matrix->at.y, &matrix->at.z);
}

// 0x000b5210
void GameQuaternionFromMatrix(const CMatrix* matrix, GameQuaternion* out)
{
    struct
    {
        D3DXQUATERNION quaternion;
        D3DXQUATERNION* result;
        DWORD target;
    } callArgs;
    callArgs.result = &callArgs.quaternion;
    // GTA SA virtual addresses: USA 7EB5C0; all other version values use EU 7EB600.
    callArgs.target = g_gameVersion == 1 ? 0x7eb5c0 : 0x7eb600;
    // clang-format off
    __asm {
        push matrix
        push callArgs.result
        mov eax, callArgs.target
        call eax
        pop edx
        pop edx
    }
    // clang-format on
    out->w = callArgs.quaternion.w;
    memcpy(&out->x, &callArgs.quaternion.x, sizeof(float));
    memcpy(&out->y, &callArgs.quaternion.y, sizeof(float));
    memcpy(&out->z, &callArgs.quaternion.z, sizeof(float));
}

// Snapshot both inputs in D3DX x,y,z,w order before publishing the result.
// 0x000b5480
void GameQuaternionSlerp(GameQuaternion* out, const GameQuaternion* from, const GameQuaternion* to, float amount)
{
    D3DXQUATERNION first, second, result;
    first.w = from->w;
    first.x = from->x;
    first.y = from->y;
    first.z = from->z;
    second.w = to->w;
    second.x = to->x;
    second.y = to->y;
    second.z = to->z;
    D3DXQuaternionSlerp(&result, &first, &second, amount);
    *(volatile float*)&out->w = result.w;
    out->x = result.x;
    out->y = result.y;
    out->z = result.z;
}

// 0x000b5500
void GameQuaternionNormalize(GameQuaternion* quaternion)
{
    D3DXQUATERNION input, output;
    memcpy(&input.w, &quaternion->w, 4);
    memcpy(&input.x, &quaternion->x, sizeof(float));
    memcpy(&input.y, &quaternion->y, sizeof(float));
    memcpy(&input.z, &quaternion->z, sizeof(float));
    D3DXQuaternionNormalize(&output, &input);
    memcpy(&quaternion->w, &output.w, 4);
    memcpy(&quaternion->x, &output.x, sizeof(float));
    memcpy(&quaternion->y, &output.y, sizeof(float));
    memcpy(&quaternion->z, &output.z, sizeof(float));
}

// The original keeps sx, sz, xz and xy in x87 registers but spills other
// products to float. VC7 C++ reschedules/spills these differently; explicit x87
// preserves the native rounding boundaries and caller precision control.
// Flags, padding and translation are untouched; zero input is not special-cased.
// 0x000b5300
__declspec(naked) void GameQuaternionToMatrixBody(const GameQuaternion* quaternion, CMatrix* matrix)
{
    // clang-format off
    __asm {
        // Raw cdecl frame; x,y,z are retained while scale is computed.
        sub esp,0x30
        mov eax,dword ptr [esp + 0x34]
        fld float ptr [eax + 0x4]
        mov ecx,dword ptr [eax]
        fld float ptr [eax + 0x8]
        mov dword ptr [esp + 0x34],ecx
        fld float ptr [eax + 0xc]
        fld float ptr [eax + 0xc]
        fld float ptr [eax + 0x8]
        fld float ptr [eax + 0x4]
        fld st(0)
        fmul st(0),st(1)
        fld st(2)
        fmul st(0),st(3)
        faddp st(1),st(0)
        fld st(3)
        fmul st(0),st(4)
        faddp st(1),st(0)
        fld float ptr [esp + 0x34]
        fmul float ptr [esp + 0x34]
        // scale = float(2 / (((x*x+y*y)+z*z)+w*w)).
        faddp st(1),st(0)
        fdivr float ptr g_quaternionMatrixTwo
        fstp float ptr [esp + 0x34]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        // sx and sz remain extended; only sy is rounded to float here.
        fld float ptr [esp + 0x34]
        fmul st(0),st(3)
        fld float ptr [esp + 0x34]
        fmul st(0),st(3)
        fstp float ptr [esp + 0x1c]
        fld float ptr [esp + 0x34]
        fmul st(0),st(2)
        fld float ptr [eax]
        mov eax,dword ptr [esp + 0x38]
        fld st(0)
        // wx,wy,wz,xx,yy,zz,yz have native float-store boundaries.
        fmul st(0),st(3)
        fstp float ptr [esp]
        fld float ptr [esp + 0x1c]
        fmul st(0),st(1)
        fstp float ptr [esp + 0x4]
        fmul st(0),st(1)
        fstp float ptr [esp + 0x8]
        fld st(1)
        fmul st(0),st(5)
        fstp float ptr [esp + 0xc]
        fld float ptr [esp + 0x1c]
        fmul st(0),st(4)
        fstp float ptr [esp + 0x10]
        fld st(0)
        fmul st(0),st(3)
        fstp float ptr [esp + 0x14]
        fmul st(0),st(3)
        fstp float ptr [esp + 0x24]
        fmul st(0),st(1)
        fstp st(2)
        fstp st(0)
        fld float ptr [esp + 0x1c]
        fmul st(0),st(2)
        fld float ptr [esp + 0x14]
        fadd float ptr [esp + 0x10]
        fsubr float ptr g_quaternionMatrixOne
        // Publish nine basis components in native order; xz and xy stay extended.
        fstp float ptr [eax]
        fld float ptr [esp + 0x8]
        fadd st(0),st(1)
        fstp float ptr [eax + 0x4]
        fld st(1)
        fsub float ptr [esp + 0x4]
        fstp float ptr [eax + 0x8]
        fsub float ptr [esp + 0x8]
        fstp float ptr [eax + 0x10]
        fld float ptr [esp + 0x14]
        fadd float ptr [esp + 0xc]
        fsubr float ptr g_quaternionMatrixOne
        fstp float ptr [eax + 0x14]
        fld float ptr [esp]
        fadd float ptr [esp + 0x24]
        fstp float ptr [eax + 0x18]
        fld float ptr [esp + 0x4]
        fadd st(0),st(1)
        fstp float ptr [eax + 0x20]
        fstp st(0)
        fstp st(0)
        fld float ptr [esp + 0x24]
        fsub float ptr [esp]
        fstp float ptr [eax + 0x24]
        fld float ptr [esp + 0x10]
        fadd float ptr [esp + 0xc]
        fsubr float ptr g_quaternionMatrixOne
        fstp float ptr [eax + 0x28]
        add esp,0x30
        ret
    }
    // clang-format on
}

// Native forwarding entry shares the cdecl argument frame with the body.
// R5 address to verify
__declspec(naked) void GameQuaternionToMatrix(const GameQuaternion* quaternion, CMatrix* matrix)
{
    // clang-format off
    __asm { jmp GameQuaternionToMatrixBody }
    // clang-format on
}

// CRT helper uses x87 ST0 for its argument/result, rather than a C stack argument.
// 0x000cb570
extern "C" void __cdecl _CIasin();

// Euler inputs are radians. Native FSIN/FCOS and mixed float/x87 intermediates
// implement the half-angle rotation; all inputs are consumed before output stores.
// 0x000b5560
__declspec(naked) void GameQuaternionFromEuler(const CVector* angles, GameQuaternion* quaternion)
{
    // clang-format off
    __asm {
        sub esp,0x10
        mov eax,dword ptr [esp + 0x14]
        fld float ptr [eax + 0x8]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fld float ptr [eax + 0x4]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fstp float ptr [esp + 0x4]
        fld float ptr [eax]
        mov eax,dword ptr [esp + 0x18]
        fmul float ptr g_textDrawHalf
        fld st(0)
        fcos
        fstp float ptr [esp]
        fxch st(3)
        fsin
        fstp float ptr [esp + 0x14]
        fsin
        fstp float ptr [esp + 0x8]
        fxch st(1)
        fsin
        fxch st(1)
        fld float ptr [esp + 0x8]
        fmul st(0),st(2)
        fstp float ptr [esp + 0xc]
        fld float ptr [esp]
        fmul float ptr [esp + 0x4]
        fmul st(0),st(1)
        fld float ptr [esp + 0xc]
        fmul float ptr [esp + 0x14]
        faddp st(1),st(0)
        fstp float ptr [eax]
        fld float ptr [esp + 0x4]
        fmul st(0),st(2)
        fmul st(0),st(1)
        fld float ptr [esp + 0x8]
        fmul float ptr [esp + 0x14]
        fmul float ptr [esp]
        fsubp st(1),st(0)
        fstp float ptr [eax + 0x4]
        fxch st(1)
        fmul float ptr [esp + 0x14]
        fmul float ptr [esp + 0x4]
        fld float ptr [esp + 0x8]
        fmul float ptr [esp]
        fmul st(0),st(2)
        faddp st(1),st(0)
        fstp float ptr [eax + 0x8]
        fld float ptr [esp + 0x14]
        fmul float ptr [esp]
        fmul float ptr [esp + 0x4]
        fld float ptr [esp + 0xc]
        fmul st(0),st(2)
        fsubp st(1),st(0)
        fstp float ptr [eax + 0xc]
        fstp st(0)
        add esp,0x10
        ret
    }
    // clang-format on
}

// Native FPATAN and CRT asin return radians, without clamping or normalization.
// Inputs are re-read after each output store; overlapping buffers follow that order.
// 0x000b5620
__declspec(naked) void GameQuaternionToEuler(const GameQuaternion* quaternion, CVector* angles)
{
    // clang-format off
    __asm {
        sub esp,0xc
        push esi
        mov esi,dword ptr [esp + 0x14]
        fld float ptr [esi]
        push edi
        fld st(0)
        mov edi,dword ptr [esp + 0x1c]
        fmul st(0),st(1)
        fstp float ptr [esp + 0x10]
        fstp st(0)
        fld float ptr [esi + 0x4]
        fld st(0)
        fmul st(0),st(1)
        fstp float ptr [esp + 0x8]
        fstp st(0)
        fld float ptr [esi + 0x8]
        fld st(0)
        fmul st(0),st(1)
        fstp float ptr [esp + 0x18]
        fstp st(0)
        fld float ptr [esi + 0xc]
        fld st(0)
        fmul st(0),st(1)
        fstp float ptr [esp + 0xc]
        fstp st(0)
        fld float ptr [esi + 0x8]
        fmul float ptr [esi + 0x4]
        fld float ptr [esi + 0xc]
        fmul float ptr [esi]
        faddp st(1),st(0)
        fadd st(0),st(0)
        fld float ptr [esp + 0x8]
        fsub float ptr [esp + 0x18]
        fsub float ptr [esp + 0xc]
        fadd float ptr [esp + 0x10]
        fpatan
        fstp float ptr [edi]
        fld float ptr [esi + 0xc]
        fmul float ptr [esi + 0x4]
        fld float ptr [esi + 0x8]
        fmul float ptr [esi]
        fsubp st(1),st(0)
        fmul float ptr g_quaternionEulerNegativeTwo
        call _CIasin
        fstp float ptr [edi + 0x4]
        fld float ptr [esi + 0xc]
        fmul float ptr [esi + 0x8]
        fld float ptr [esi + 0x4]
        fmul float ptr [esi]
        faddp st(1),st(0)
        fadd st(0),st(0)
        fld float ptr [esp + 0x18]
        fadd float ptr [esp + 0x8]
        fsubr float ptr [esp + 0xc]
        fadd float ptr [esp + 0x10]
        fpatan
        fstp float ptr [edi + 0x8]
        pop edi
        pop esi
        add esp,0xc
        ret
    }
    // clang-format on
}

// Selected static CRT helper, not a recovered SA-MP implementation.
// 0x000cb098
extern "C" double __cdecl _copysign(double magnitude, double sign);

// Native register/spill boundaries and unordered comparisons are observable.
// Square-root terms are clamped with the original x87 status tests, then signs
// are copied from the three antisymmetric differences by the selected CRT.
// 0x000b4d70
void GameMatrixComponentsToQuaternion(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22, float* w, float* x, float* y, float* z)
{
    float term = m00 + m11 + m22 + 1.0f;
    if (term < 0.0f)
        term = 0.0f;
    float qw = (float)(sqrt(term) * 0.5f);
    term = m00 + 1.0f - m11 - m22;
    if (term < 0.0f)
        term = 0.0f;
    float qx = (float)(sqrt(term) * 0.5f);
    term = 1.0f - m00 + m11 - m22;
    if (term < 0.0f)
        term = 0.0f;
    float qy = (float)(sqrt(term) * 0.5f);
    term = 1.0f - m00 - m11 + m22;
    if (term < 0.0f)
        term = 0.0f;
    float qz = (float)(sqrt(term) * 0.5f);
    if (qw < 0.0f)
        qw = 0.0f;
    if (qx < 0.0f)
        qx = 0.0f;
    if (qy < 0.0f)
        qy = 0.0f;
    if (qz < 0.0f)
        qz = 0.0f;
    float sx = (float)_copysign(qx, (double)(m21 - m12));
    float sy = (float)_copysign(qy, (double)(m02 - m20));
    float sz = (float)_copysign(qz, (double)(m10 - m01));
    *w = qw;
    *x = sx;
    *y = sy;
    *z = sz;
}

// Inputs are passed by value before the conversion publishes w,x,y,z.
// R5 address to verify
void GameQuaternionFromMatrixComponents(const CMatrix* matrix, GameQuaternion* out)
{
    GameMatrixComponentsToQuaternion(matrix->right.x, matrix->right.y, matrix->right.z, matrix->up.x, matrix->up.y, matrix->up.z, matrix->at.x, matrix->at.y, matrix->at.z, &out->w,
                                     &out->x, &out->y, &out->z);
}

// The four input components are passed by value, without normalization.
// Keep products in x87 registers until the native output stores. Output order
// is 00,11,22,10,01,20,02,21,12; output pointers may alias.
// 0x000b4f10
void GameQuaternionComponentsToMatrix(float w, float x, float y, float z, float* m00, float* m01, float* m02, float* m10, float* m11, float* m12, float* m20, float* m21,
                                      float* m22)
{
    float sqw = w * w;
    float sqx = x * x;
    float sqy = y * y;
    float sqz = z * z;
    *m00 = (float)(sqx - sqy - sqz + sqw);
    *m11 = (float)(-sqx + sqy - sqz + sqw);
    *m22 = (float)(-sqx - sqy + sqz + sqw);
    float tmp1 = x * y;
    float tmp2 = z * w;
    *m10 = (float)(2.0f * (tmp1 + tmp2));
    *m01 = (float)(2.0f * (tmp1 - tmp2));
    tmp1 = x * z;
    tmp2 = y * w;
    *m20 = 2.0f * (tmp1 - tmp2);
    *m02 = 2.0f * (tmp1 + tmp2);
    tmp1 = y * z;
    tmp2 = x * w;
    *m21 = 2.0f * (tmp1 + tmp2);
    *m12 = 2.0f * (tmp1 - tmp2);
}

// Half cross-product and half(1+dot), then normalization; no opposite fallback.
// 0x000b69f0
__declspec(naked) void GameQuaternionFromVectorsHalf(GameQuaternion* out, const CVector* from, const CVector* to)
{
    // clang-format off
    __asm {
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax + 4]
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax + 8]
        fsubp st(1),st
        fld dword ptr [ecx]
        fmul dword ptr [eax + 8]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax]
        fsubp st(1),st
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax]
        fld dword ptr [ecx]
        fmul dword ptr [eax + 4]
        fsubp st(1),st
        fstp dword ptr [esp + 8]
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax + 8]
        faddp st(1),st
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax + 4]
        mov eax, dword ptr [esp + 0x10]
        push eax
        faddp st(1),st
        fstp dword ptr [esp + 0x18]
        fxch st(1)
        fmul g_textDrawHalf
        fstp dword ptr [eax + 4]
        fmul g_textDrawHalf
        fstp dword ptr [eax + 8]
        fld dword ptr [esp + 0xc]
        fmul g_textDrawHalf
        fstp dword ptr [eax + 0xc]
        fld dword ptr [esp + 0x18]
        fadd g_quaternionMatrixOne
        fmul g_textDrawHalf
        fstp dword ptr [eax]
        call GameQuaternionNormalize
        add esp, 0x10
        ret
    }
    // clang-format on
}

// x squared plus y squared plus z squared then w squared.
// R5 address to verify
__declspec(naked) float GameQuaternionLengthSquared(const GameQuaternion* quaternion)
{
    // clang-format off
    __asm {
        mov eax, dword ptr [esp + 4]
        fld dword ptr [eax + 0xc]
        fld dword ptr [eax + 8]
        fld dword ptr [eax + 4]
        fld dword ptr [eax]
        fld st(1)
        fmul st(0),st(2)
        fld st(3)
        fmul st(0),st(4)
        faddp st(1),st
        fld st(4)
        fmul st(0),st(5)
        faddp st(1),st
        fld st(1)
        fmul st(0),st(2)
        faddp st(1),st
        fstp st(4)
        fstp st(0)
        fstp st(0)
        fstp st(0)
        ret
    }
    // clang-format on
}

// Separate identical native adapter; original distinct name is unresolved.
// R5 address to verify
void GameQuaternionFromMatrixComponents4DA0(const CMatrix* matrix, GameQuaternion* out)
{
    GameMatrixComponentsToQuaternion(matrix->right.x, matrix->right.y, matrix->right.z, matrix->up.x, matrix->up.y, matrix->up.z, matrix->at.x, matrix->at.y, matrix->at.z, &out->w,
                                     &out->x, &out->y, &out->z);
}

// Separate identical native adapter, no implicit normalization.
// R5 address to verify
void GameQuaternionToMatrixComponents4F60(const GameQuaternion* quaternion, CMatrix* matrix)
{
    GameQuaternionComponentsToMatrix(quaternion->w, quaternion->x, quaternion->y, quaternion->z, &matrix->right.x, &matrix->right.y, &matrix->right.z, &matrix->up.x, &matrix->up.y,
                                     &matrix->up.z, &matrix->at.x, &matrix->at.y, &matrix->at.z);
}
