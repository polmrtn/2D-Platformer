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

    // Guardar y cargar partida
    bool IsActivated() const { return activated; }
    void SetActivated(bool on);

    
private:

    bool activated = false;
    int size = 16;
    SDL_Texture* texture = nullptr;
    AnimationSet anims;
    PhysBody* pbody = nullptr;
};