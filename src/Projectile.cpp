#include "Projectile.h"
#include "Engine.h"
#include "Render.h"
#include "Physics.h"
#include "Log.h"
#include "Textures.h"
#include "Enemy.h"

Projectile::Projectile() : Entity(EntityType::PROJECTILE)
{
    name = "projectile";
}

Projectile::~Projectile() {}

bool Projectile::Start()
{
    // Valores del nodo <shoot> del config, que le pasa el player con SetParameters()
    speed = parameters.attribute("speed").as_float();
    lifetime = parameters.attribute("lifetime").as_float();
    size = parameters.attribute("size").as_int(size);

    // Cuerpo dinámico con un sensor: detecta lo que toca, pero no rebota ni empuja nada
    pbody = Engine::GetInstance().physics->CreateRectangleSensor((int)position.getX(), (int)position.getY(), size, size, bodyType::DYNAMIC);
    pbody->listener = this;
    pbody->ctype = ColliderType::PROJECTILE;
    b2Body_SetGravityScale(pbody->body, 0.0f);   // va en línea recta, no cae

    // Sprite y animación del config
    texture = Engine::GetInstance().textures->Load(parameters.attribute("texture").as_string());
    anims.LoadFromTSX(parameters.attribute("tsx").as_string());
    anims.SetCurrent("spin");

    return true;
}

bool Projectile::Update(float dt)
{
    // Velocidad constante en su dirección; Box2D la integra con su paso fijo, así que va igual a cualquier FPS
    Engine::GetInstance().physics->SetLinearVelocity(pbody, direction.getX() * speed, direction.getY() * speed);

    int x, y;
    pbody->GetPosition(x, y);
    position.setX((float)x);
    position.setY((float)y);

    // Desaparece al acabarse su tiempo de vida (dt en segundos)
    lifetime -= dt;
    if (lifetime <= 0.0f) Destroy();

    anims.Update(dt);   // avanzar la animación de giro

    return true;
}

bool Projectile::Draw()
{
    SDL_Rect frame = anims.GetCurrentFrame();
    Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - size / 2, (int)position.getY() - size / 2, &frame);
    return true;
}

bool Projectile::CleanUp()
{
    if (pbody != nullptr)
    {
        pbody->listener = nullptr;
        Engine::GetInstance().physics->DeletePhysBody(pbody);
        pbody = nullptr;
    }

    if (texture != nullptr)
    {
        Engine::GetInstance().textures->UnLoad(texture);
        texture = nullptr;
    }

    return true;
}

void Projectile::OnSensorBegin(b2ShapeId sensor, PhysBody* other)
{
    switch (other->ctype)
    {
    case ColliderType::PLATFORM:
    case ColliderType::DAMAGE:
        Destroy();   // choca con una pared, el suelo o unos pinchos
        break;

    case ColliderType::ENEMY:
    {
        // other->listener es la entidad dueña del cuerpo tocado: el enemigo
        Enemy* enemy = dynamic_cast<Enemy*>(other->listener);
        if (enemy != nullptr) enemy->Kill();
        Destroy();
        break;
    }

    default:
        break;       // el player, el vacío y lo demás no le afectan
    }
}