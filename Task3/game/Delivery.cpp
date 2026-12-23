#include "World.h"
#include <algorithm>

namespace
{
constexpr float gravity = 9.81f;
constexpr float halfHeight = 0.1596f;
}

void World::dropParcel(sf::Vector3f position, float yaw)
{
    position.y -= 0.65f + halfHeight;
    if (position.y <= halfHeight) return;
    parcels_.push_back({position, yaw, 0.f});
}

void World::updateParcels(float dt,
                          const std::function<float(float, float)>& terrainHeight)
{
    for (auto& parcel : parcels_)
    {
        parcel.position.y += parcel.velocityY * dt - 0.5f * gravity * dt * dt;
        parcel.velocityY -= gravity * dt;
    }

    std::erase_if(parcels_, [&](const Parcel& parcel) {
        return parcel.position.y - halfHeight <=
            terrainHeight(parcel.position.x, parcel.position.z);
    });
}
