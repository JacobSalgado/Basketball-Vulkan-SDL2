#include "gf3d_mesh.h"
#include "simple_logger.h"
#include "simple_json.h"

#include "gf3d_swapchain.h"
#include "gf3d_vgraphics.h"
#include "gf3d_pipeline.h"

#include "model.h"
#include "backboard.h"

typedef struct
{
    Particle*   particleList;
    Uint32      particleCount;
    Pipeline*   pipe;
    Vkdevice    device;
    Texture*    defaultTexture;
    Model*      quad;
} ParticleManager;

static ParticleManager _particleManager = {0};

static void particle_close()
{
    if (_particleManager.particleList)
        free(_particleManager.particleList);
    model_free(_particleManager.quad);
    memset(&_particleManager, 0, sizeOf(ParticeManager));
}

void particle_system_init(int particleMax)
{
    if (particleMax == 0)
    {
        slog("cannot initialize paraticle system since there are 0 particles");
        return;
    }

    _particleManager.device = gf3d_vgraphics_get_default_logical_device();
    _particleManager.modelList = gfc_allocate_array(sizeof(Particle), particleMax);

    _particleManager = particleMax;

    _particleManager.quad = model_load("models/particle.model");
    if (!_particleManager.quad || !_particleManager.quad->mesh)
    {
        slog("FAILED TO LOAD PARTICLE QUAD");
        return;
    }

    //  pipeline call
    _particleManager.pipe = gf3d_pipeline_create_from_config(
        _particleManager.device,
        "config/particle_pipeline.cfg",
        gf3d_vgraphics_get_view_extent(),
        particleMax,
        gf3d_mesh_get_bind_description(),
        gf3d_mesh_get_attribute_descriptions(NULL),
        MESH_ATTRIBUTE_COUNT,
        sizeof(ParticleUBO),
        VK_INDEX_TYPE_UINT32
    );

    if (!_particleManager.pipe)
    {
        slog("FAILED TO CREATE PIPELINE FOR PARTICLES");
        slog_sync();
        //model_close();
        return;
    }

    gf3d_pipeline_add_to_render_order(_particleManager.pipe);
    slog ("particle system initialized: %d particles", particleMax);
    atexit(particle_close);
}

ParticleUBO particle_get_ubo(GFC_Matrix4 particleMat, GFC_Color colorMod)
{
    ParticleUBO ubo = {0};
    GFC_Matrix4 *view;

    gfc_matrix4_copy(ubo.model, particleMat);

    view = gf3d_vgraphics_get_view_matrix();
    if (view)
        gfc_matrix4_copy(ubo.view, *view);

    gf3d_vgraphics_get_projection_matrix(&ubo.proj);
    ubo.color = gfc_color_to_vector4f(colorMod);
    lighting_fill_ubo(&ubo);

    return ubo;
}

void particle_emit(Particle p)
{
    for (int i = 0; i < _particleManager.particleCount; i++)
    {
        Particle* slot = &_particleManager.particleList[i];
        if (slot->active) continue;

        *slot = p; // the * copies every field
        slot->active = 1;
        slot->lifeTime = p.lifeMax;
        return;
    }
}

void particle_update(float deltaTime)
{
    for (int i = 0; i < _particleManager.particleCount; i++)
    {
        Particle* p = &_particleManager.particleList[i];
        if (!p->active) continue;


        _particleManager.lifeTime -= deltaTime;
        if (_particleManager.lifeTime <= 0)
        {
            _particleManager.active = 0;
            continue; // particle expired
        }

        p->velocity.z -= p->gravity * deltaTime;
        p->velocity.x *= p->drag;
        p->velocity.y *= p->drag;
        p->velocity.z *= p->drag;

        p->position.x += p->velocity.x * deltaTime;
        p->position.y += p->velocity.y * deltaTime;
        p->position.z += p->velocity.z * deltaTime;
    }
}

// linear interpolation
static float lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

void particle_draw()
{
    GFC_Matrix4* view = gf3d_vgraphics_get_view_matrix();
    ParticleUBO ubo;

    if (!_particleManager.pipe || !_particleManager.quad || !view) return;

    for (int i = 0; i < _particleManager.particleMax; i++)
    {
        Particle* p = &_particleManager.particleList[i];
        float t, size, brightness;
        if (!p->active) continue; // this particle is not active

        t = 1.0f - (p->lifeTime / p->lifeMax); // 0 at birth, 1 at death
        size = lerpf(p->sizeStart, p->sizeEnd, t);
        brightness = (1.0f - t) * (1.0f - t); // this is how it fades out, faster near the end

        gfc_matrix4_copy(ubo.view, *view);
        gf3d_vgraphics_get_projection_matrix(&ubo.proj);
        ubo.centerSize = gfc_vector4d(p->position.x, p->position.y, p->position.z, size);
        ubo.color = gfc_vector4d(
            lerpf(p->colorStart.r, p->colorEnd.r, t),
            lerpf(p->colorStart.g, p->colorEnd.g, t),
            lerpf(p->colorStart.b, p->colorEnd.b, t),
            brightness
        );

        gf3d_mesh_queue_render(_particleManager.quad->mesh, _particleManager.pipe, &ubo, _particleManager.quad->texture);
    }
}

void particle_clear()
{
    for (int i = 0; i < _particleManager.particleMax; i++)
    {
        _particleManager.particleList[i].active = 0;
    }
}
