#ifndef STAGE_ENV_H
#define STAGE_ENV_H

void CullStageAndQueueFog(int fogStartDepth);

void InitStageRenderEnvironment(int stageId);
void LoadStageAndLighting(int stageId);

extern int gStageRenderFlags;

/* Stage tile near-clip control. */
void DisableStageTileNearClip(void);
void SetStageTileNearClip(int enabled);
int IsStageTileNearClipEnabled(void);

/* Stage 12 ocean wave mesh. */
int InitOceanWaveMesh(void);
void UpdateOceanWaveMesh(void);
int SampleOceanWaveEdgeX(int worldZ);
int SampleOceanWaveVelocity(void);
void DrawOceanWaveMesh(void);

/* Water VRAM scrolling, animated texture swaps, and Stage 1 waterfall splashes. */
void ResetWaterScrollOffset(void);
void UpdateWaterTextureScroll(int index);
void UpdateStage1WaterfallSplashes(void);
void QueueAnimatedVramTextures(int animIndex, int slot);

/* Camera sightline grid. */
void ClearSightlineGrid(void);
void TraceCameraSightlineTo(int targetX, int targetZ);
void EndSceneFrameNoOp(void);

/* Cuttable stage props and cuttable_fade.s drawers. */
void InitCuttableProps(unsigned int *resource, int slot, unsigned int *propMarkers);
void TriggerCuttablePropFall(int propIndex, int heading);
void UpdateCuttableProps(void);
void RelocateCuttableProps(int delta);
void DrawFadingPolyFt3(void);
void DrawFadingPolyFt4(void);

#endif
