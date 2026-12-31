#include "simple_logger.h"

#include "gfc_input.h"
#include "gf3d_vgraphics.h"

#include "basketball.h"
#include "level.h"
#include "gamestate.h"
#include "replay.h"
#include "ui.h"
#include "particle.h"

#define REPLAY_SPEED 0.5f
#define ORBIT_RADIUS 120.0f
#define ORBIT_HEIGHT 60.0f
#define ORBIT_SPEED 0.8f // radians per second

typedef struct
{
    Entity* entity;
    Entity* parent;
    GFC_Vector3D position;
    GFC_Vector3D rotation;
    GFC_Vector3D scale;
    GFC_Vector3D worldPosition;
    GFC_Vector3D worldRotation;
    GFC_Vector3D worldScale;
    GFC_Color color;
    Uint8 hidden;
} EntitySnap;

typedef struct
{
    int count;
    EntitySnap snaps[REPLAY_MAX_ENTITY];
} ReplayFrame;

static ReplayFrame _frames[REPLAY_FRAMES];
static int _head = 0; // where the next frame gets written
static int _count = 0; // how many frames are valid

static float _camera_orbit = 0;

static float _playhead = 0;

void replay_enter()
{
    if (replay_frame_count() < GAME_FPS)
    {
        gamestate_request(GS_PLAYING);
        return;
    }
    _playhead = 0; // 0 means its the oldest frame
}

void replay_exit()
{
    replay_apply(replay_frame_count() - 1);
}

void replay_update(float deltaTime)
{
    _playhead += REPLAY_SPEED;
    if (_playhead >= replay_frame_count() - 1)
    {
        gamestate_request(GS_PLAYING);
    }
    //TODO: a skip replay button
}

void replay_draw()
{
    GFC_Matrix4* view = gf3d_vgraphics_get_view_matrix();
    Entity* basketball;

    replay_apply((int)_playhead);

    basketball = get_game_ball();
    if (view && basketball)
    {
        GFC_Vector3D b = basketball->worldPosition;
        GFC_Vector3D eye = gfc_vector3d(
            b.x + cosf(_camera_orbit) * ORBIT_RADIUS,
            b.y + sinf(_camera_orbit) * ORBIT_RADIUS,
            b.z + ORBIT_HEIGHT
        );gfc_matrix4_view(*view, eye, b, gfc_vector3d(0,0,1));
    }


    level_draw(level_get_current());
    entity_system_draw();
    particle_draw();

    if ((SDL_GetTicks() / 400) % 2 == 0) // "REPLAY blinks every 0.4 seconds"
        ui_text("REPLAY", 30, 60, GFC_COLOR_WHITE);
    ui_text("Press A or Enter to skip", 30, 1000, GFC_COLOR_WHITE);
}

void replay_clear()
{
    _head = 0;
    _count = 0;
}

int replay_frame_count()
{
    return _count;
}

/// index 0 means the oldest, _count-1 = newest
static ReplayFrame* replay_get(int index)
{
    int oldest = (_head - _count + REPLAY_FRAMES) % REPLAY_FRAMES;
    if (index < 0 || index >= _count)
        return NULL;
    return &_frames[(oldest + index) % REPLAY_FRAMES];
}

void replay_record()
{
    ReplayFrame* frame = &_frames[_head];
    int max = entity_system_get_max();

    frame->count = 0; // frame starts empty

    for (int i = 0; i < max; i++)
    {
        Entity* entity = entity_system_get_nth(i);
        if (!entity) continue; // empty entity slot
        if (frame->count >= REPLAY_MAX_ENTITY) break; // snapshot list full

        EntitySnap* snap = &frame->snaps[frame->count];

        snap->entity = entity;
        snap->parent = entity->parent;
        snap->position = entity->localPosition;
        snap->rotation = entity->localRotation;
        snap->scale = entity->localScale;
        snap->worldPosition = entity->worldPosition;
        snap->worldRotation = entity->worldRotation;
        snap->worldScale = entity->worldScale;
        snap->color = entity->color;
        snap->hidden = entity->hidden;

        frame->count++;
    }
    _head = (_head + 1) % REPLAY_FRAMES; // next frame goes in the next slot
    if (_count < REPLAY_FRAMES) _count++; // buffer fills up, then stays full
}

void replay_apply(int index)
{
    ReplayFrame* frame = replay_get(index); // reading a stored frame, so replay_get is right here
    if (!frame) return;

    for (int i = 0; i < frame->count; i++)
    {
        EntitySnap* snap = &frame->snaps[i];
        Entity* entity = snap->entity;
        if (!entity) continue;

        entity->parent = snap->parent;
        entity->localPosition = snap->position;
        entity->localRotation = snap->rotation;
        entity->localScale = snap->scale;
        entity->worldPosition = snap->worldPosition;
        entity->worldRotation = snap->worldRotation;
        entity->worldScale = snap->worldScale;
        entity->color = snap->color;
        entity->hidden = snap->hidden;
    }
}
