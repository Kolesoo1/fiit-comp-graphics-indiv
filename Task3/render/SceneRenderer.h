#pragma once
#include "GpuAssets.h"
#include "game/World.h"
#include "game/Airship.h"
#include <SFML/System/Clock.hpp>

class SceneRenderer
{
public:
    SceneRenderer();
    ~SceneRenderer();
    SceneRenderer(const SceneRenderer&) = delete;
    SceneRenderer& operator=(const SceneRenderer&) = delete;
    void render(const World& world, const Airship& ship, const Camera& camera, unsigned width, unsigned height);

private:
    int heightmapWidth = 0;
    int heightmapHeight = 0;
    std::vector<unsigned char> heightmapPixels;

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

    Object ground, airship, tree, parcel;

    void bindPart(const Part& part) const;
    void drawObject(const Object& model, sf::Vector3f position = {}, float yaw = 0) const;
};
