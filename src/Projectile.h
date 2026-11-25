#pragma once

#include "Entity.h"
#include "Animation.h"

struct SDL_Texture;

class Projectile : public Entity
{
public:

    Projectile();
    virtual ~Projectile();

    bool Start();
    bool Update(float dt);
    bool Draw();
    bool CleanUp();

    void OnSensorBegin(b2ShapeId sensor, PhysBody* other) override;

    // Lo rellena quien dispara, antes de que empiece: (0,-1) arriba, (0,1) abajo
    Vector2D direction = Vector2D(0.0f, 1.0f);

private:

    float speed = 0.0f;
    float lifetime = 0.0f;   // segundos que le quedan antes de desaparecer
    int size = 4;            // lado del cuadrado, en píxeles
    PhysBody* pbody = nullptr;

    SDL_Texture* texture = nullptr;
    AnimationSet anims;
};