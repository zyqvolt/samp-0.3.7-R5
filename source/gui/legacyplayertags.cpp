#include "gui/playertags.h"

#include <string.h>

// 0x001029b0
__declspec(align(4)) BYTE g_legacyPlayerTagStorage[448] = {
    0x9a, 0x99, 0x99, 0xbe, 0x8f, 0xc2, 0xf5, 0xbc, 0x6f, 0x12, 0x03, 0xbb, 0x00, 0x00, 0x00, 0xff, 0x9a, 0x99, 0x99, 0xbe, 0x8f, 0xc2, 0xf5, 0x3c, 0x6f, 0x12, 0x03, 0xbb,
    0x00, 0x00, 0x00, 0xff, 0x9a, 0x99, 0x99, 0x3e, 0x8f, 0xc2, 0xf5, 0x3c, 0x6f, 0x12, 0x03, 0xbb, 0x00, 0x00, 0x00, 0xff, 0x9a, 0x99, 0x99, 0x3e, 0x8f, 0xc2, 0xf5, 0xbc,
    0x6f, 0x12, 0x03, 0xbb, 0x00, 0x00, 0x00, 0xff, 0xe1, 0x7a, 0x94, 0xbe, 0x0a, 0xd7, 0xa3, 0xbc, 0x6f, 0x12, 0x83, 0xba, 0x1e, 0x15, 0x7d, 0xff, 0xe1, 0x7a, 0x94, 0xbe,
    0x0a, 0xd7, 0xa3, 0x3c, 0x6f, 0x12, 0x83, 0xba, 0x1e, 0x15, 0x7d, 0xff, 0xe1, 0x7a, 0x94, 0x3e, 0x0a, 0xd7, 0xa3, 0x3c, 0x6f, 0x12, 0x83, 0xba, 0x1e, 0x15, 0x7d, 0xff,
    0xe1, 0x7a, 0x94, 0x3e, 0x0a, 0xd7, 0xa3, 0xbc, 0x6f, 0x12, 0x83, 0xba, 0x1e, 0x15, 0x7d, 0xff, 0xe1, 0x7a, 0x94, 0xbe, 0x0a, 0xd7, 0xa3, 0xbc, 0x00, 0x00, 0x00, 0x00,
    0x28, 0x22, 0xc3, 0xff, 0xe1, 0x7a, 0x94, 0xbe, 0x0a, 0xd7, 0xa3, 0x3c, 0x00, 0x00, 0x00, 0x00, 0x28, 0x22, 0xc3, 0xff, 0xe1, 0x7a, 0x94, 0x3e, 0x0a, 0xd7, 0xa3, 0x3c,
    0x00, 0x00, 0x00, 0x00, 0x28, 0x22, 0xc3, 0xff, 0xe1, 0x7a, 0x94, 0x3e, 0x0a, 0xd7, 0xa3, 0xbc, 0x00, 0x00, 0x00, 0x00, 0x28, 0x22, 0xc3, 0xff, 0x15, 0x15, 0x15, 0x15,
    0x15, 0x15, 0x15, 0x15, 0x15, 0x58, 0x00, 0x15, 0x15, 0x00, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15,
    0x07, 0x08, 0x0a, 0x11, 0x0d, 0x17, 0x0f, 0x06, 0x0a, 0x0a, 0x0d, 0x11, 0x08, 0x0a, 0x08, 0x0a, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0a, 0x0a,
    0x11, 0x11, 0x11, 0x0b, 0x15, 0x0e, 0x0e, 0x0f, 0x10, 0x0d, 0x0c, 0x10, 0x10, 0x08, 0x0a, 0x0f, 0x0c, 0x12, 0x10, 0x11, 0x0d, 0x11, 0x0f, 0x0e, 0x0d, 0x0f, 0x0e, 0x15,
    0x0e, 0x0d, 0x0e, 0x0a, 0x0a, 0x0a, 0x11, 0x0d, 0x0d, 0x0d, 0x0d, 0x0b, 0x0d, 0x0d, 0x07, 0x0d, 0x0d, 0x06, 0x07, 0x0c, 0x06, 0x14, 0x0d, 0x0d, 0x0d, 0x0d, 0x09, 0x0b,
    0x08, 0x0d, 0x0c, 0x11, 0x0c, 0x0c, 0x0b, 0x0d, 0x0a, 0x0d, 0x11, 0x15, 0x0d, 0x15, 0x06, 0x0d, 0x0a, 0x11, 0x0d, 0x0d, 0x0d, 0x20, 0x0e, 0x0a, 0x16, 0x15, 0x0e, 0x15,
    0x15, 0x06, 0x06, 0x0a, 0x0a, 0x0b, 0x0d, 0x15, 0x0d, 0x15, 0x0b, 0x0a, 0x15, 0x15, 0x0b, 0x0d, 0x07, 0x08, 0x0d, 0x0d, 0x0d, 0x0d, 0x0a, 0x0d, 0x0d, 0x15, 0x0b, 0x0e,
    0x11, 0x0a, 0x15, 0x0d, 0x0b, 0x11, 0x0b, 0x0b, 0x0d, 0x0d, 0x0d, 0x08, 0x0d, 0x0b, 0x0b, 0x0e, 0x15, 0x15, 0x15, 0x0b, 0x0e, 0x0e, 0x0e, 0x0e, 0x0e, 0x0e, 0x14, 0x0f,
    0x0d, 0x0d, 0x0d, 0x0d, 0x08, 0x08, 0x08, 0x08, 0x10, 0x10, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0f, 0x0f, 0x0f, 0x0f, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d,
    0x0d, 0x0d, 0x14, 0x0b, 0x0d, 0x0d, 0x0d, 0x0d, 0x06, 0x06, 0x06, 0x06, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x11, 0x0d, 0x0d, 0x0d, 0x0d, 0x0d, 0x0c, 0x0d, 0x0c};

// 0x000ea68c
const float g_legacyPlayerTagInv256 = 0.00390625f;
// 0x000ea690
const float g_legacyPlayerTagInv16 = 0.0625f;

struct LegacyHealthBarVertex
{
    float x, y, z;
    DWORD color;
};
#define HealthBarBDRVertices ((LegacyHealthBarVertex*)(g_legacyPlayerTagStorage))
#define HealthBarBGVertices ((LegacyHealthBarVertex*)(g_legacyPlayerTagStorage + 64))
#define HealthBarVertices ((LegacyHealthBarVertex*)(g_legacyPlayerTagStorage + 128))
#define HealthBarVertices_s LegacyHealthBarVertex

// R5 address to verify
void CLegacyPlayerTags::NameTextVertex_s::Initialise(float fX, float fY, float fTu, float fTv)
{
    memcpy(&x, &fX, 4);
    memcpy(&y, &fY, 4);
    z = 0;
    memcpy(&tu, &fTu, 4);
    memcpy(&tv, &fTv, 4);
}

// R5 address to verify
CLegacyPlayerTags::CLegacyPlayerTags(IDirect3DDevice9* pDevice)
{
    m_pDevice = pDevice;
    m_pTexture = NULL;
    m_pVB = NULL;
    m_pOldStates = NULL;
    m_pNewStates = NULL;

    m_fCharWidth = 0.0f;
    m_fCharHeight = 0.0f;
    m_fScale = 0.0075f;
}

// 0x0006ded0
CLegacyPlayerTags::~CLegacyPlayerTags()
{
    if (m_pTexture)
        m_pTexture->Release();
    if (m_pVB)
        m_pVB->Release();
    if (m_pOldStates)
        m_pOldStates->Release();
    if (m_pNewStates)
        m_pNewStates->Release();
}

// 0x0006e4d0
void CLegacyPlayerTags::Begin()
{
    if ((!m_pOldStates) || (!m_pNewStates))
    {
        RestoreDeviceObjects();
        if ((!m_pOldStates) || (!m_pNewStates))
            return;
    }
    m_pOldStates->Capture();
    m_pNewStates->Apply();
}

// 0x0006e510
void CLegacyPlayerTags::End()
{
    if (!m_pOldStates)
    {
        RestoreDeviceObjects();
        if (!m_pOldStates)
            return;
    }
    m_pOldStates->Apply();
}

// R5 address to verify
void CLegacyPlayerTags::Draw(D3DXMATRIX* pWorldTransform, char* pNameText, DWORD dwColor, float fHealth)
{
    if ((!m_pVB) || (!m_pTexture))
    {
        RestoreDeviceObjects();
        if ((!m_pVB) || (!m_pTexture))
            return;
    }

    // Set the world transform.
    m_pDevice->SetTransform(D3DTS_WORLD, pWorldTransform);

    // --- begin: NameTag drawing... ---
    m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    m_pDevice->SetStreamSource(0, m_pVB, 0, sizeof(NameTextVertex_s));
    m_pDevice->SetTexture(0, m_pTexture);
    m_pDevice->SetFVF((D3DFVF_XYZ | D3DFVF_TEX1));

    int len = (int)strlen(pNameText);
    if (len > 80)
        len = 80;

    NameTextVertex_s* vert_ptr = 0;
    m_pVB->Lock(0, 0, (void**)&vert_ptr, D3DLOCK_DISCARD);

    float fX = 0.0f;
    for (int i = 0; i < len; i++)
    {
        fX += (float)g_legacyPlayerTagStorage[192 + (int)(signed char)pNameText[i]] * m_fScale;
    }
    fX = -(fX / 2);

    for (int i = 0; i < len; i++)
    {
        InitQuad(pNameText[i], fX, 0.05f, vert_ptr);
        fX += (float)g_legacyPlayerTagStorage[192 + (int)(signed char)pNameText[i]] * m_fScale;
        vert_ptr += 6;
    }

    m_pVB->Unlock();

    m_pDevice->DrawPrimitive(D3DPT_TRIANGLELIST, 0, len * 2);
    // --- end: NameTag drawing ---

    // --- begin: HealthBar drawing... ---
    m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, 0xFFFFFFFF);
    m_pDevice->SetTexture(0, NULL);
    m_pDevice->SetFVF((D3DFVF_XYZ | D3DFVF_DIFFUSE));

    if (fHealth > 100.0f)
        fHealth = 100.0f;
    if (fHealth < 0.0f)
        fHealth = 0.0f;

    HealthBarBGVertices[0].x = HealthBarBGVertices[1].x = (0.0058f * fHealth) - 0.29f;

    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, HealthBarBDRVertices, sizeof(HealthBarVertices_s));
    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, HealthBarBGVertices, sizeof(HealthBarVertices_s));
    m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, HealthBarVertices, sizeof(HealthBarVertices_s));
    // --- end: HealthBar drawing ---
}

// 0x0006df10
__declspec(naked) void CLegacyPlayerTags::InitQuad(char c, float x, float y2, NameTextVertex_s* pVB)
{
    // clang-format off
    __asm {
        sub esp, 8
        movsx eax, byte ptr [esp + 0xc]
        movzx edx, byte ptr g_legacyPlayerTagStorage[eax + 192]
        mov dword ptr [esp + 0xc], edx
        mov edx, eax
        and edx, 0x8000000f
        fild dword ptr [esp + 0xc]
        push esi
        push edi
        fst dword ptr [esp + 0x14]
        fmul dword ptr [ecx + 0x1c]
        fadd dword ptr [esp + 0x18]
        fld dword ptr [ecx + 0x18]
        fmul dword ptr [ecx + 0x1c]
        fadd dword ptr [esp + 0x1c]
        jns quad_6d98d
        dec edx
        or edx, 0xfffffff0
        inc edx
    quad_6d98d:
        mov dword ptr [esp + 8], edx
        fild dword ptr [esp + 8]
        sub eax, edx
        mov edx, dword ptr [esp + 0x18]
        fmul g_legacyPlayerTagInv16
        fld dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], eax
        fdiv dword ptr [ecx + 0x14]
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x1c]
        mov dword ptr [eax + 4], ecx
        xor ecx, ecx
        mov dword ptr [eax + 8], ecx
        mov esi, eax
        fmul g_legacyPlayerTagInv16
        fadd st(0),st(1)
        fstp dword ptr [esp + 8]
        fild dword ptr [esp + 0x14]
        fmul g_legacyPlayerTagInv256
        fst dword ptr [esp + 0x14]
        fadd g_legacyPlayerTagInv16
        fst dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x18]
        fstp dword ptr [eax]
        fld st(1)
        fstp dword ptr [eax + 0xc]
        fstp dword ptr [eax + 0x10]
        mov dword ptr [eax + 0x14], edx
        mov edx, dword ptr [esp + 0x14]
        fld st(1)
        mov dword ptr [eax + 0x24], edx
        fstp dword ptr [eax + 0x18]
        mov edx, dword ptr [esp + 8]
        fstp dword ptr [eax + 0x20]
        mov dword ptr [eax + 0x1c], ecx
        mov dword ptr [eax + 0x34], edx
        fld st(1)
        mov edx, dword ptr [esp + 0x14]
        fstp dword ptr [eax + 0x28]
        mov dword ptr [eax + 0x38], edx
        mov dword ptr [eax + 0x30], ecx
        fstp dword ptr [eax + 0x2c]
        mov edi, dword ptr [esi]
        lea edx, [eax + 0x3c]
        mov dword ptr [edx], edi
        mov edi, dword ptr [esi + 4]
        mov dword ptr [edx + 4], edi
        mov edi, dword ptr [esi + 8]
        mov dword ptr [edx + 8], edi
        mov edi, dword ptr [esi + 0xc]
        mov esi, dword ptr [esi + 0x10]
        mov dword ptr [edx + 0xc], edi
        mov dword ptr [edx + 0x10], esi
        mov esi, dword ptr [eax + 0x28]
        lea edx, [eax + 0x50]
        mov dword ptr [edx], esi
        mov esi, dword ptr [eax + 0x2c]
        mov dword ptr [edx + 4], esi
        mov esi, dword ptr [eax + 0x30]
        mov dword ptr [edx + 8], esi
        mov esi, dword ptr [eax + 0x34]
        mov dword ptr [edx + 0xc], esi
        mov esi, dword ptr [eax + 0x38]
        mov dword ptr [edx + 0x10], esi
        fstp dword ptr [eax + 0x64]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [eax + 0x68], edx
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [eax + 0x6c], ecx
        mov ecx, dword ptr [esp + 8]
        pop edi
        mov dword ptr [eax + 0x70], ecx
        mov dword ptr [eax + 0x74], edx
        pop esi
        add esp, 8
        ret 0x10
    }
    // clang-format on
}

// 0x0006e040
void CLegacyPlayerTags::DeleteDeviceObjects()
{
    if (m_pVB)
    {
        m_pVB->Release();
        m_pVB = NULL;
    }

    if (m_pOldStates)
    {
        m_pOldStates->Release();
        m_pOldStates = NULL;
    }

    if (m_pNewStates)
    {
        m_pNewStates->Release();
        m_pNewStates = NULL;
    }
}

// 0x0006e090
void CLegacyPlayerTags::RestoreDeviceObjects()
{
    if (!m_pTexture)
    {
        if (FAILED(D3DXCreateTextureFromFileExA(m_pDevice, "bland.png", D3DX_DEFAULT, D3DX_DEFAULT, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, D3DX_DEFAULT,
                                                D3DX_DEFAULT, 0, NULL, NULL, &m_pTexture)))
        {
            m_pTexture = NULL;
        }
        else
        {
            D3DSURFACE_DESC desc;
            m_pTexture->GetLevelDesc(0, &desc);
            m_fCharWidth = desc.Width * g_legacyPlayerTagInv16;
            m_fCharHeight = desc.Height * g_legacyPlayerTagInv16;
        }
    }

    if (!m_pVB)
    {
        if (FAILED(m_pDevice->CreateVertexBuffer(((80 * 6) + 1) * sizeof(NameTextVertex_s), D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC, (D3DFVF_XYZ | D3DFVF_TEX1), D3DPOOL_DEFAULT,
                                                 &m_pVB, NULL)))
        {
            m_pVB = NULL;
        }
    }

    if (!m_pOldStates)
    {
        D3DXMATRIX matTemp;
        D3DXMatrixIdentity(&matTemp);

        m_pDevice->BeginStateBlock();
        m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
        m_pDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        m_pDevice->SetRenderState(D3DRS_CLIPPING, TRUE);
        m_pDevice->SetRenderState(D3DRS_VERTEXBLEND, FALSE);
        m_pDevice->SetRenderState(D3DRS_CLIPPLANEENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        m_pDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, 0xFFFFFFFF);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        m_pDevice->SetTransform(D3DTS_WORLD, &matTemp);
        m_pDevice->SetStreamSource(0, NULL, 0, 0);
        m_pDevice->SetTexture(0, NULL);
        m_pDevice->SetFVF(0);
        m_pDevice->EndStateBlock(&m_pOldStates);
    }

    if (!m_pNewStates)
    {
        m_pDevice->BeginStateBlock();
        m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
        m_pDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
        m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        m_pDevice->SetRenderState(D3DRS_CLIPPING, TRUE);
        m_pDevice->SetRenderState(D3DRS_VERTEXBLEND, FALSE);
        m_pDevice->SetRenderState(D3DRS_CLIPPLANEENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
        m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        m_pDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
        m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        m_pDevice->EndStateBlock(&m_pNewStates);
    }
}

#undef HealthBarBDRVertices
#undef HealthBarBGVertices
#undef HealthBarVertices
#undef HealthBarVertices_s
