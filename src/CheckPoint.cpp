#include "Checkpoint.h"
#include "Engine.h"
#include "Textures.h"
#include "Render.h"
#include "Physics.h"
#include "Player.h"
#include "Log.h"
#include "Scene.h"

Checkpoint::Checkpoint() : Entity(EntityType::CHECKPOINT)
{
    name = "checkpoint";
}

Checkpoint::~Checkpoint() {}

bool Checkpoint::Start()
{
    // Ajustar la base a la línea de tiles más cercana, por si el punto de Tiled no está exacto
    position.setY(std::round(position.getY() / 16.0f) * 16.0f);

    // Sprite y animaciones del nodo <checkpoint> del config
    size = parameters.attribute("size").as_int(size);
    texture = Engine::GetInstance().textures->Load(parameters.attribute("texture").as_string());
    anims.LoadFromTSX(parameters.attribute("tsx").as_string());
    anims.SetCurrent("off");

    // Sensor del tamaño del sprite, apoyado en el suelo: su centro está medio sprite por encima del punto.
    // Cinemático: no cae ni se mueve, pero detecta al player
    pbody = Engine::GetInstance().physics->CreateRectangleSensor((int)position.getX(), (int)position.getY() - size / 2, size, size, bodyType::KINEMATIC);
    pbody->listener = this;
    pbody->ctype = ColliderType::CHECKPOINT;

    return true;
}

bool Checkpoint::Update(float dt)
{
    anims.Update(dt);
    return true;
}

bool Checkpoint::Draw()
{
    // El punto es la base del sprite: se dibuja desde medio sprite a la izquierda y un sprite entero hacia arriba
    SDL_Rect frame = anims.GetCurrentFrame();
    Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - size / 2, (int)position.getY() - size, &frame);
    return true;
}

bool Checkpoint::CleanUp()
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

void Checkpoint::OnSensorBegin(b2ShapeId sensor, PhysBody* other)
{
    if (activated || other->ctype != ColliderType::PLAYER) return;

    activated = true;
    anims.SetCurrent("on");

    // Avisar al player: a partir de ahora reaparece aquí.
    // other->listener es la entidad dueña del cuerpo que ha entrado: el player
    Player* player = dynamic_cast<Player*>(other->listener);
    if (player != nullptr) player->SetCheckpoint(position);

    // Autoguardado (lo pide el A2). El sonido irá en la fase 9
    Engine::GetInstance().scene->SaveGame();
    LOG("Checkpoint activated at %.0f, %.0f", position.getX(), position.getY());
}

// Al cargar partida: encendido o apagado, sin avisar al player (eso ya lo hace la partida guardada)
void Checkpoint::SetActivated(bool on)
{
    activated = on;
    anims.SetCurrent(on ? "on" : "off");
}