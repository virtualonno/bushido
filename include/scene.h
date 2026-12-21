#ifndef SCENE_H
#define SCENE_H

#include <sys/types.h>
#include <libgte.h>
#include "scene_node.h"

extern struct SceneNode *gRenderQueue[512];

void Init3dEngine(void);
void BeginSceneFrame(VECTOR *target, SVECTOR *rotation, int distance);
void EndSceneFrame(void);

extern short gSceneUnreadFlag; /* written, never read */
extern unsigned short gSceneFrameCounter;
extern struct SceneNode *gCameraNodePtr;
extern short gSinLutQ12[4097];

/* Display list submission, node math, and shadow projection. */
void SubmitSceneDisplayList(void);
void TrapInvalidPrimType(void);
void BuildNegatedNodeRotation(struct SceneNode *node);
void UpdateNodeWorldMatrix(struct SceneNode *node);
void Init3dEngineNoOp(void);
int ComputeAcosQ12(int ratio);
void BuildShadowProjectionMatrix(void);
void ProjectMatrixToShadowPlane(MATRIX *src, MATRIX *dst, int planeY);

#endif
