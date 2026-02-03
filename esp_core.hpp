#pragma once
#include <windows.h>
#include <math.h>
#include "imgui/imgui.h"

// --------------------------------------------------------------------------------
// 极简 SDK & Offsets (需要根据当前游戏版本更新 Offsets)
// --------------------------------------------------------------------------------

namespace Offsets {
    // 示例 Offsets (Use hazedumper to update these)
    constexpr uintptr_t dwLocalPlayer = 0xDEF97C;
    constexpr uintptr_t dwEntityList = 0x4E051DC;
    constexpr uintptr_t dwViewMatrix = 0x4DF6024;

    constexpr uintptr_t m_iTeamNum = 0xF4;
    constexpr uintptr_t m_iHealth = 0x100;
    constexpr uintptr_t m_vecOrigin = 0x138;
    constexpr uintptr_t m_dwBoneMatrix = 0x26A8;
    constexpr uintptr_t m_pStudioHdr = 0x2950; // StudioHdr pointer
}

// --------------------------------------------------------------------------------
// Studio SDK Structures (Simplified)
// --------------------------------------------------------------------------------
struct Vector { float x, y, z; };
struct Matrix3x4 { float m[3][4]; };

struct mstudiobone_t {
    int sznameindex;
    inline char * const pszName( void ) const { return ((char *)this) + sznameindex; }
    int parent;      // parent bone
    int bonecontroller[6]; 
    Vector pos;
    float quat[4];
    Vector rot;
    Vector posscale;
    Vector rotscale;
    float poseToBone[3][4];
    float qAlignment[4];
    int flags;       // BONE_USED_BY_HITBOX = 0x00000100
    int proctype;
    int procindex;
    mutable int physicsbone;
    inline void * pProcedure( void ) const { if (procindex == 0) return NULL; else return  (void *)(((char *)this) + procindex); };
    int surfacepropidx;
    inline char * const pszSurfaceProp( void ) const { return ((char *)this) + surfacepropidx; }
    int contents;
    int unused[8];
};

struct studiohdr_t {
    int id;
    int version;
    int checksum;
    char name[64];
    int length;
    Vector eyeposition;
    Vector illumposition;
    Vector hull_min;
    Vector hull_max;
    Vector view_bbmin;
    Vector view_bbmax;
    int flags;
    int numbones;    // Number of bones
    int boneindex;   // Offset to mstudiobone_t

    inline mstudiobone_t *pBone( int i ) const { 
        if (i < 0 || i >= numbones) return nullptr;
        return (mstudiobone_t *)(((char *)this) + boneindex) + i; 
    };
};

// 矩阵转换
bool WorldToScreen(const Vector& origin, ImVec2& screen, float* viewMatrix) {
    float w = viewMatrix[12] * origin.x + viewMatrix[13] * origin.y + viewMatrix[14] * origin.z + viewMatrix[15];
    if (w < 0.01f) return false;

    const auto& io = ImGui::GetIO();
    float invw = 1.0f / w;
    float x = viewMatrix[0] * origin.x + viewMatrix[1] * origin.y + viewMatrix[2] * origin.z + viewMatrix[3];
    float y = viewMatrix[4] * origin.x + viewMatrix[5] * origin.y + viewMatrix[6] * origin.z + viewMatrix[7];

    float width = io.DisplaySize.x;
    float height = io.DisplaySize.y;

    float x_c = width / 2;
    float y_c = height / 2;

    x = x_c + (x_c * x * invw + 0.5f);
    y = y_c - (y_c * y * invw + 0.5f);

    screen = ImVec2(x, y);
    return true;
}

Vector GetBonePos(uintptr_t boneMatrixPtr, int boneID) {
    if (!boneMatrixPtr) return {0,0,0};
    // x = [0][3], y = [1][3], z = [2][3]
    return {
        *(float*)(boneMatrixPtr + 0x30 * boneID + 0x0C),
        *(float*)(boneMatrixPtr + 0x30 * boneID + 0x1C),
        *(float*)(boneMatrixPtr + 0x30 * boneID + 0x2C)
    };
}

// --------------------------------------------------------------------------------
// ESP 功能实现
// --------------------------------------------------------------------------------

struct ESPConfig {
    bool bBox = true;
    bool bBone = true;
    bool bSnapline = true;
} g_ESP;

void DrawESP() {
    static uintptr_t client_dll = (uintptr_t)GetModuleHandleA("client.dll");
    if (!client_dll) return;

    // ViewMatrix
    float viewMatrix[16];
    memcpy(&viewMatrix, (void*)(client_dll + Offsets::dwViewMatrix), sizeof(viewMatrix));

    // LocalPlayer
    uintptr_t localPlayer = *(uintptr_t*)(client_dll + Offsets::dwLocalPlayer);
    if (!localPlayer) return;

    int localTeam = *(int*)(localPlayer + Offsets::m_iTeamNum);
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    
    // Entity Loop
    for (int i = 1; i < 64; i++) {
        uintptr_t entity = *(uintptr_t*)(client_dll + Offsets::dwEntityList + i * 0x10);
        if (!entity || entity == localPlayer) continue;

        int health = *(int*)(entity + Offsets::m_iHealth);
        if (health <= 0 || health > 100) continue;

        int team = *(int*)(entity + Offsets::m_iTeamNum);
        if (team == localTeam) continue; // 排除队友

        // --- Box & Snapline ---
        Vector origin = *(Vector*)(entity + Offsets::m_vecOrigin);
        
        // Use Bone matrix for Head position
        uintptr_t boneMatrix = *(uintptr_t*)(entity + Offsets::m_dwBoneMatrix);
        if (!boneMatrix) continue;

        Vector head = GetBonePos(boneMatrix, 8); // 8 is usually head, good enough for box
        head.z += 15.0f; 

        ImVec2 screenOrigin, screenHead;
        if (!WorldToScreen(origin, screenOrigin, viewMatrix)) continue;
        if (!WorldToScreen(head, screenHead, viewMatrix)) continue;

        float h = screenOrigin.y - screenHead.y;
        float w = h * 0.5f;

        // Box
        if (g_ESP.bBox) {
            draw->AddRect(
                ImVec2(screenHead.x - w / 2, screenHead.y),
                ImVec2(screenHead.x + w / 2, screenOrigin.y),
                IM_COL32(255, 0, 0, 255), 1.0f
            );
        }

        // Snapline
        if (g_ESP.bSnapline) {
             draw->AddLine(
                ImVec2(ImGui::GetIO().DisplaySize.x / 2, ImGui::GetIO().DisplaySize.y),
                screenOrigin,
                IM_COL32(255, 255, 255, 255)
            );
        }

        // --- Bones (Dynamic StudioHdr Method) ---
        if (g_ESP.bBone) {
            uintptr_t pCStudioHdr = *(uintptr_t*)(entity + Offsets::m_pStudioHdr);
            if (!pCStudioHdr) continue;

            // pCStudioHdr 指向 CStudioHdr 对象，我们需要再读一次获取真正的 studiohdr_t*
            // CStudioHdr 类的第一个成员通常就是指向 studiohdr_t 的指针
            studiohdr_t* hdr = *(studiohdr_t**)(pCStudioHdr);
            
            // Safety & Magic check (IDST = 1414743113)
            if (!hdr || hdr->id != 1414743113) continue;
            
            // Safety check
            if (hdr->numbones <= 0 || hdr->numbones > 256) continue;

            for (int j = 0; j < hdr->numbones; j++) {
                mstudiobone_t* bone = hdr->pBone(j);
                if (!bone) continue;

                // 核心: 只有当骨骼有父节点 且 该骨骼被用于Hitbox时才绘制
                // BONE_USED_BY_HITBOX = 0x00000100
                if (bone->parent >= 0 && (bone->flags & 0x100)) {
                    int parentIdx = bone->parent;
                    
                    Vector childPos = GetBonePos(boneMatrix, j);
                    Vector parentPos = GetBonePos(boneMatrix, parentIdx);

                    // Filter 0,0,0
                    if ((fabs(childPos.x) < 1.f && fabs(childPos.y) < 1.f && fabs(childPos.z) < 1.f) ||
                        (fabs(parentPos.x) < 1.f && fabs(parentPos.y) < 1.f && fabs(parentPos.z) < 1.f)) continue;

                    ImVec2 sChild, sParent;
                    if (WorldToScreen(childPos, sChild, viewMatrix) && WorldToScreen(parentPos, sParent, viewMatrix)) {
                        draw->AddLine(sChild, sParent, IM_COL32(0, 255, 0, 255), 1.0f);
                    }
                }
            }
        }
    }
}
