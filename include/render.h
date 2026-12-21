#ifndef RENDER_H
#define RENDER_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "scene_node.h"

/* The polygon drawers of the dispatch tables (otz.c) take their inputs in registers. */
void DrawPolyF3Lit(void);
void DrawPolyFt3Lit(void);
void DrawPolyFt3Unlit(void);
void DrawPolyFt3DoubleLit(void);
void DrawPolyF4Lit(void);
void DrawPolyFt4Lit(void);
void DrawPolyFt4Unlit(void);
void DrawPolyFt4DoubleLit(void);
void DrawPolyG3Lit(void);
void DrawPolyGt3Lit(void);
void DrawPolyGt3DoubleLit(void);
void DrawPolyG4Lit(void);
void DrawPolyGt4Lit(void);
void DrawPolyGt4DoubleLit(void);
void DrawPolyF4WithDrawMode(void);
void IgnoreSkinnedPolyF3(void);
void IgnoreSkinnedPolyF4(void);
void DrawSkinnedPolyFt3Prelit(void);
void DrawSkinnedPolyFt4Prelit(void);
void DrawSkinnedPolyGt3Prelit(void);
void DrawSkinnedPolyGt4Prelit(void);
void DrawPolyFt3LitDynamic(void);
void DrawPolyFt3DoubleLitDynamic(void);
void DrawPolyFt4LitDynamic(void);
void DrawPolyFt4DoubleLitDynamic(void);
void DrawPolyGt3LitDynamic(void);
void DrawPolyGt4LitDynamic(void);
void DrawShadowPolyF3Dynamic(void);
void DrawShadowPolyF4Dynamic(void);

void RenderSceneDisplayList(void);
void *RenderSkinnedSkeletalMesh(MATRIX **boneMatrices, void *modelData, MATRIX *viewMatrix, int scaleShift);
short *DrawSubdivPolyFt4Dynamic(int count, void *vertices, short *faces, int lodAndFlags);

void BuildRotationMatrixFast(SVECTOR *angles, MATRIX *matrix);
void MulMatrix3x3Fast(MATRIX *left, MATRIX *right, MATRIX *out);
void InterpolateOrthonormalMatrix(const MATRIX *from, const MATRIX *to, int weight, MATRIX *out);
void TransformSvectorByMatrix(MATRIX *matrix, SVECTOR *in, VECTOR *out);
void SetGteRotAndTransMatrix(MATRIX *matrix);
void GetGteFarColor(CVECTOR *color);
int ComputeVectorLength3D(int x, int y, int z);
int ComputeVectorLengthSq3D(int x, int y, int z);
void CopyWordsFast(const void *source, void *dest, unsigned int byteCount);

/* Reads no arguments; two call sites in fighter_cloth.c pass diagnostic arguments in $a0/$a1. */
void TriggerDebugTrap(void);

#define SKINNED_PRELIT_COLOR_MAX 500
extern CVECTOR gSkinnedPrelitColors[SKINNED_PRELIT_COLOR_MAX];

/* First-person POV overlay model, mesh tpage/CLUT relocation, and VRAM strip backup. */
#define POV_OVERLAY_BUFFER_SIZE 0x4000
extern char gPovOverlayModelBuffer[POV_OVERLAY_BUFFER_SIZE];
struct SceneNode *LoadPovOverlayModel(int fighterSlot, char *resource);
void UpdatePovOverlayModel(int orbitAngle);
void DrawOverlayPolyF3(void);
void DrawOverlayPolyF4(void);
void DrawOverlayPolyFt3(void);
void DrawOverlayPolyFt4(void);

extern short gPrimRecordHalfwords[44];
void OffsetNodeMeshTPageClut(struct SceneNode *node, short pageDx, short pageDy, short clutDx, short clutDy);
void OffsetMeshStreamTPageClut(short pageDx, short pageDy, short clutDx, short clutDy);
void OffsetFlatTexturedTriTPageClut(POLY_FT3 *poly, int pageDx, int pageDy, int clutDx, int clutDy);
void OffsetFlatTexturedQuadTPageClut(POLY_FT4 *poly, int pageDx, int pageDy, int clutDx, int clutDy);
void OffsetGouraudTexturedTriTPageClut(POLY_GT3 *poly, int pageDx, int pageDy, int clutDx, int clutDy);
void OffsetGouraudTexturedQuadTPageClut(POLY_GT4 *poly, int pageDx, int pageDy, int clutDx, int clutDy);
short OffsetPackedTPage(short tpage, int pageDx, int pageDy);
short OffsetPackedClut(short clut, int clutDx, int clutDy);
void OffsetModelSlotTPageClut(int modelSlot, int pageDx, int pageDy, int clutDx, int clutDy);

u_long *BackupVramStrip(u_long *buffer);
int RestoreVramStrip(void);

#endif
