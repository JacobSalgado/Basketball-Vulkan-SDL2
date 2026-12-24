#ifndef __MODEL_H__
#define __MODEL_H__

#include "gf3d_mesh.h"

#define MAX_LIGHTS 5 // 4 stadium lights and 1 ball light

typedef struct
{
    GFC_Vector4D position; // xyz world position, w range
    GFC_Vector4D direction; // xyz aim, w inner angle
    GFC_Vector4D color; // rgb = color, alpha = intensity
    GFC_Vector4D params; // cos outer angle, yzw unused
} SpotLightUBO;         // 4 spotlights * 16 bytes = 64 bytes

typedef struct
{
    Uint8               _inuse;
    Uint32              _refCount;
    GFC_TextLine        filename;
    Texture             *texture;
    Mesh                *mesh; // mesh contains the buffers
}Model;

typedef struct
{
    GFC_Matrix4     model;
    GFC_Matrix4     view;
    GFC_Matrix4     proj;
    GFC_Vector4D    color;
    GFC_Vector4D    ambient; // rgb ambient light
    GFC_Vector4D    lightInfo; // x is the num of active lights
    SpotLightUBO lights[MAX_LIGHTS];
}ModelUBO;

void model_init_system(Uint32 modelCount);

void model_close_system();

void model_free(Model* model);

void model_delete(Model* model);

/**
 * @brief draw a sprite to the screen with NULLable options
 * @param model the model to draw
 * @param modelMat model's world transform (position, rotation, and scale)
 * @param color color mod
 */
void model_draw(
    Model           *model,
    GFC_Matrix4     modelMat,
    GFC_Color       color
    );

Model* model_new(void);

/**
 * @brief render a model through a given pipeline
 */
void model_queue_render(Model *model, GFC_Matrix4 mat, GFC_Color colorMod);

ModelUBO model_get_ubo(
    GFC_Matrix4 modelMat,
    GFC_Color colorMod
    );

/**
 * @brief load the model from a given filename
 * @param filename the model file to be loaded
 */
Model *model_load(const char *filename);

Model* model_get_by_filename(const char* filename);

Pipeline* model_get_pipeline(void);



#endif
