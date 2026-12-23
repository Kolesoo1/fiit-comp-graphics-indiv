#pragma once

#include <SFML/System/Vector3.hpp>
#include <vector>

struct Parcel
{
    sf::Vector3f position;
    float yaw;
    float velocityY;
};

class World
{
public:
    void dropParcel(sf::Vector3f position, float yaw);
    void updateParcels(float dt);

    const std::vector<Parcel>& parcels() const { return parcels_; }

private:
    std::vector<Parcel> parcels_;
};
