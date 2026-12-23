#pragma once
#include "GpuAssets.h"
#include "game/World.h"
#include "game/Airship.h"
#include <SFML/System/Clock.hpp>
#include <vector>
#include <SFML/System/Vector3.hpp>

class SceneRenderer
{
public:
    SceneRenderer();
    ~SceneRenderer();
    SceneRenderer(const SceneRenderer&) = delete;
    SceneRenderer& operator=(const SceneRenderer&) = delete;
    void render(const World& world, const Airship& ship, const Camera& camera, unsigned width, unsigned height);
    float maximumTerrainHeight() const { return maxTerrainHeight; }
    float terrainHeightAt(float worldX, float worldZ) const
    {
        return terrainHeight(worldX, worldZ);
    }
    void setSpotlightEnabled(bool enabled)
    {
        spotlightEnabled = enabled;
    }

private:
    int heightmapWidth = 0;
    int heightmapHeight = 0;
    std::vector<unsigned char> heightmapPixels;
    float maxTerrainHeight = 0.f;
    GLint spotlightEnabledLocation;
    GLint spotlightPositionLocation;
    GLint spotlightDirectionLocation;
    GLint spotlightColorLocation;

    bool spotlightEnabled = true;

    float terrainHeight(float worldX, float worldZ) const;

    GpuAssets assets;
    GLuint program;
    GLint offsetLocation;
    GLint yawLocation;
    GLint aspectLocation;
    GLint cameraPositionLocation;
    GLint cameraTargetLocation;
    GLint cameraUpLocation;
    GLint hasTextureLocation;
    GLint hasNormalMapLocation;
    GLint diffuseLocation;
    GLint emissionLocation;
    GLint opacityLocation;

    Object ground, airship, tree, parcel, balloon, stormCloud;
    std::vector<sf::Vector3f> stormCloudPositions;
    std::vector<sf::Vector3f> balloonPositions;

    void bindPart(const Part& part) const;
    void drawObject(const Object& model, sf::Vector3f position = {}, float yaw = 0) const;
};