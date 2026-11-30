#pragma once

#include "Entity.h"
#include "Animation.h"

struct SDL_Texture;

class Checkpoint : public Entity
{
public:

    Checkpoint();
    virtual ~Checkpoint();

    bool Start();
    bool Update(float dt);
    bool Draw();
    bool CleanUp();

    void OnSensorBegin(b2ShapeId sensor, PhysBody* other) override;

    // position = el punto de Tiled: centro de la base del sprite (donde se apoya en el suelo)

private:

    bool activated = false;
    int size = 16;
    SDL_Texture* texture = nullptr;
    AnimationSet anims;
    PhysBody* pbody = nullptr;
};