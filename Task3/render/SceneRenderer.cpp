
#include "SceneRenderer.h"
#include "stb_image.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <string>
#include <iostream>
#include <random>

void SceneRenderer::bindPart(const Part& part) const
{
    glBindVertexArray(part.vao);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, part.texture);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, part.normalMap);

    glUniform1i(hasTextureLocation, part.texture != 0);
    glUniform1i(hasNormalMapLocation, part.normalMap != 0);

    glUniform3f(diffuseLocation, part.diffuse.x, part.diffuse.y, part.diffuse.z);
    glUniform3f(emissionLocation, part.emission.x, part.emission.y, part.emission.z);
    glUniform1f(opacityLocation, part.opacity);
}

namespace
{

    struct Heightmap
    {
        int width;
        int height;
        std::vector<unsigned char> pixels;
    };

    sf::Vector3f calculateNormal(
        const sf::Vector3f& a,
        const sf::Vector3f& b,
        const sf::Vector3f& c)
    {
        const sf::Vector3f u = b - a;
        const sf::Vector3f v = c - a;

        sf::Vector3f normal{
            u.y * v.z - u.z * v.y,
            u.z * v.x - u.x * v.z,
            u.x * v.y - u.y * v.x
        };

        return normal.normalized();
    }

    Mesh makeTerrain(const Heightmap& heightmap)
    {
        constexpr int step = 4;
        constexpr float spacing = 0.5f;
        constexpr float maxHeight = 12.f;

        Mesh mesh;
        mesh.material.diffuseMap = "assets/snow.png";

        const int width = heightmap.width / step;
        const int height = heightmap.height / step;

        for (int z = 0; z < height; ++z)
        {
            for (int x = 0; x < width; ++x)
            {
                const int pixelX = x * step;
                const int pixelZ = z * step;

                const unsigned char value =
                    heightmap.pixels[pixelZ * heightmap.width + pixelX];

                const float y = (value / 255.f) * maxHeight;

                const float worldX = (x - width / 2.f) * spacing;
                const float worldZ = (z - height / 2.f) * spacing;

                mesh.vertices.push_back({
                    { worldX, y, worldZ },
                    { x / 10.f, z / 10.f },
                    { 0, 1, 0 }
                    });
            }
        }

        const auto grid = mesh.vertices;

        mesh.vertices.clear();
        mesh.vertices.reserve((width - 1) * (height - 1) * 6);

        for (int z = 0; z < height - 1; ++z)
        {
            for (int x = 0; x < width - 1; ++x)
            {
                const int a = z * width + x;
                const int b = (z + 1) * width + x;
                const int c = (z + 1) * width + (x + 1);
                const int d = z * width + (x + 1);

                const auto normal1 = calculateNormal(
                    grid[a].position,
                    grid[b].position,
                    grid[c].position
                );

                const auto normal2 = calculateNormal(
                    grid[a].position,
                    grid[c].position,
                    grid[d].position
                );

                Vertex a1 = grid[a];
                Vertex b1 = grid[b];
                Vertex c1 = grid[c];

                a1.normal = normal1;
                b1.normal = normal1;
                c1.normal = normal1;

                Vertex a2 = grid[a];
                Vertex c2 = grid[c];
                Vertex d2 = grid[d];

                a2.normal = normal2;
                c2.normal = normal2;
                d2.normal = normal2;

                mesh.vertices.insert(mesh.vertices.end(), {
                    a1, b1, c1,
                    a2, c2, d2
                    });
            }
        }

        return mesh;
    }

    Heightmap loadHeightmap(const std::string& path)
    {
        int width, height, channels;

        stbi_set_flip_vertically_on_load(true);

        unsigned char* data = stbi_load(
            path.c_str(),
            &width,
            &height,
            &channels,
            1
        );

        if (!data)
            throw std::runtime_error("Cannot load heightmap: " + path);

        Heightmap result;
        result.width = width;
        result.height = height;
        result.pixels.assign(data, data + width * height);

        stbi_image_free(data);

        return result;
    }

    GLuint createShaderProgram()
    {
        std::ifstream vertFile("shaders/model.vert");
        std::ifstream fragFile("shaders/model.frag");

        if (!vertFile || !fragFile)
            throw std::runtime_error("Cannot open shader files");

        std::ostringstream vertStream;
        std::ostringstream fragStream;

        vertStream << vertFile.rdbuf();
        fragStream << fragFile.rdbuf();

        const std::string vertCode = vertStream.str();
        const std::string fragCode = fragStream.str();

        const char* vertSource = vertCode.c_str();
        const char* fragSource = fragCode.c_str();

        GLint success = GL_FALSE;
        char log[2048]{};

        GLuint vertex = glCreateShader(GL_VERTEX_SHADER);

        glShaderSource(vertex, 1, &vertSource, nullptr);
        glCompileShader(vertex);
        glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);

        if (!success)
        {
            glGetShaderInfoLog(vertex, sizeof(log), nullptr, log);
            glDeleteShader(vertex);
            throw std::runtime_error(std::string("model.vert: ") + log);
        }

        GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);

        glShaderSource(fragment, 1, &fragSource, nullptr);
        glCompileShader(fragment);
        glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);

        if (!success)
        {
            glGetShaderInfoLog(fragment, sizeof(log), nullptr, log);
            glDeleteShader(vertex);
            glDeleteShader(fragment);
            throw std::runtime_error(std::string("model.frag: ") + log);
        }

        GLuint program = glCreateProgram();

        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);

        glDeleteShader(vertex);
        glDeleteShader(fragment);

        glGetProgramiv(program, GL_LINK_STATUS, &success);

        if (!success)
        {
            glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            glDeleteProgram(program);
            throw std::runtime_error(std::string("Shader link failed: ") + log);
        }

        return program;
    }

    float distanceSquared(
        const sf::Vector3f& a,
        const sf::Vector3f& b)
    {
        const float dx = a.x - b.x;
        const float dz = a.z - b.z;

        return dx * dx + dz * dz;
    }
}

SceneRenderer::SceneRenderer()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(.13f, .21f, .32f, 1);

    const Heightmap heightmap = loadHeightmap("assets/heightmap.png");

    heightmapWidth = heightmap.width;
    heightmapHeight = heightmap.height;
    heightmapPixels = heightmap.pixels;

    constexpr float terrainMaxHeight = 12.f;
    const auto highestSample = *std::max_element(heightmap.pixels.begin(), heightmap.pixels.end());
    maxTerrainHeight = (highestSample / 255.f) * terrainMaxHeight;

    ground = { assets.upload(makeTerrain(heightmap)) };

    airship = assets.loadObject("vintage_airship/vintage_airship.obj");
    tree = assets.loadObject("christmas-tree-3d-scan/Christmas Tree Color mm.obj");
    parcel = assets.loadObject("parcel/parcel.obj");
    balloon = assets.loadObject("hot_air_balloon/hot_air_balloon.obj");
    stormCloud = assets.loadObject("storm_cloud/storm_cloud.obj");

    std::mt19937 rng(std::random_device{}());

    std::uniform_real_distribution<float> position(-40.f, 40.f);
    std::uniform_real_distribution<float> altitude(8.f, 14.f);
    std::uniform_real_distribution<float> balloonAltitude(5.f, 9.f);

    for (int i = 0; i < 5; ++i)
    {
        const float x = position(rng);
        const float z = position(rng);
        const float y = terrainHeight(x, z) + altitude(rng);

        stormCloudPositions.push_back({ x, y, z });
    }

    constexpr float minBalloonDistance = 7.f;
    constexpr float minCloudDistance = 6.f;
    constexpr float minTreeDistance = 10.f;

    for (int i = 0; i < 5; ++i)
    {
        for (int attempt = 0; attempt < 100; ++attempt)
        {
            const float x = position(rng);
            const float z = position(rng);

            const sf::Vector3f candidate{
                x,
                terrainHeight(x, z) + balloonAltitude(rng),
                z
            };

            bool valid = distanceSquared(
                candidate, { 0.f, 0.f, 0.f }
            ) >= minTreeDistance * minTreeDistance;

            for (const auto& balloon : balloonPositions)
            {
                if (distanceSquared(candidate, balloon) <
                    minBalloonDistance * minBalloonDistance)
                {
                    valid = false;
                    break;
                }
            }

            for (const auto& cloud : stormCloudPositions)
            {
                if (distanceSquared(candidate, cloud) <
                    minCloudDistance * minCloudDistance)
                {
                    valid = false;
                    break;
                }
            }

            if (valid)
            {
                balloonPositions.push_back(candidate);
                break;
            }
        }
    }

    program = createShaderProgram();

    try
    {
        auto location = [this](const char* name)
            {
                GLint id = glGetUniformLocation(program, name);

                if (id < 0)
                    throw std::runtime_error(std::string("Missing uniform: ") + name);

                return id;
            };

        offsetLocation = location("offset");
        yawLocation = location("yaw");
        aspectLocation = location("aspect");

        cameraPositionLocation = location("cameraPosition");
        cameraTargetLocation = location("cameraTarget");
        cameraUpLocation = location("cameraUp");

        hasTextureLocation = location("hasTexture");
        hasNormalMapLocation = location("hasNormalMap");

        diffuseLocation = location("diffuse");
        emissionLocation = location("emission");

        spotlightEnabledLocation = location("spotlightEnabled");
        spotlightPositionLocation = location("spotlightPosition");
        spotlightDirectionLocation = location("spotlightDirection");
        spotlightColorLocation = location("spotlightColor");
        opacityLocation = location("opacity");

        glUseProgram(program);

        glUniform1i(location("uTexture"), 0);
        glUniform1i(location("uNormalMap"), 1);
    }
    catch (...)
    {
        glUseProgram(0);
        glDeleteProgram(program);
        throw;
    }
}

SceneRenderer::~SceneRenderer()
{
    glUseProgram(0);
    glDeleteProgram(program);
}

float SceneRenderer::terrainHeight(float worldX, float worldZ) const
{
    constexpr float step = 4.f;
    constexpr float spacing = 0.5f;
    constexpr float maxHeight = 12.f;

    const float gridWidth = static_cast<float>(heightmapWidth) / step;
    const float gridHeight = static_cast<float>(heightmapHeight) / step;

    const float pixelX =
        (worldX / spacing + gridWidth / 2.f) * step;

    const float pixelZ =
        (worldZ / spacing + gridHeight / 2.f) * step;

    const float x = std::clamp(
        pixelX,
        0.f,
        static_cast<float>(heightmapWidth - 1)
    );

    const float z = std::clamp(
        pixelZ,
        0.f,
        static_cast<float>(heightmapHeight - 1)
    );

    const int x0 = static_cast<int>(x);
    const int z0 = static_cast<int>(z);

    const int x1 = std::min(x0 + 1, heightmapWidth - 1);
    const int z1 = std::min(z0 + 1, heightmapHeight - 1);

    const float tx = x - x0;
    const float tz = z - z0;

    auto sample = [&](int px, int pz)
        {
            return heightmapPixels[pz * heightmapWidth + px]
                / 255.f * maxHeight;
        };

    const float h00 = sample(x0, z0);
    const float h10 = sample(x1, z0);
    const float h01 = sample(x0, z1);
    const float h11 = sample(x1, z1);

    const float h0 = h00 + (h10 - h00) * tx;
    const float h1 = h01 + (h11 - h01) * tx;

    return h0 + (h1 - h0) * tz;
}

void SceneRenderer::drawObject(
    const Object& model,
    sf::Vector3f position,
    float yaw) const
{
    glUniform3f(
        offsetLocation,
        position.x,
        position.y,
        position.z
    );

    glUniform1f(yawLocation, yaw);

    for (const auto& part : model)
    {
        if (part.opacity >= 1.f)
        {
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
        else
        {
            glEnable(GL_BLEND);
            glDepthMask(GL_FALSE);
        }

        bindPart(part);
        glDrawArrays(GL_TRIANGLES, 0, part.count);
    }

    glDepthMask(GL_TRUE);
    glEnable(GL_BLEND);
}

void SceneRenderer::render(
    const World& world,
    const Airship& ship,
    const Camera& camera,
    unsigned width,
    unsigned height)
{
    glUseProgram(program);

    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUniform1f(
        aspectLocation,
        static_cast<float>(width) / height
    );

    const float shipTerrainHeight =
        terrainHeight(ship.position.x, ship.position.z);
    const float shipWorldHeight = std::max(shipTerrainHeight, ship.position.y);
    const float cameraHeightCorrection = shipWorldHeight - ship.position.y;

    glUniform3f(
        cameraPositionLocation,
        camera.position.x,
        camera.position.y + cameraHeightCorrection,
        camera.position.z
    );

    glUniform3f(
        cameraTargetLocation,
        camera.target.x,
        camera.target.y + cameraHeightCorrection,
        camera.target.z
    );

    glUniform3f(
        cameraUpLocation,
        camera.up.x,
        camera.up.y,
        camera.up.z
    );
    
    const sf::Vector3f shipPosition{
        ship.position.x,
        shipWorldHeight,
        ship.position.z
    };

    const sf::Vector3f spotlightPosition{
    shipPosition.x,
    shipPosition.y - 0.5f,
    shipPosition.z
    };

    const sf::Vector3f spotlightDirection{ 0.f, -1.f, 0.f };

    glUniform1i(spotlightEnabledLocation, spotlightEnabled);

    glUniform3f(
        spotlightPositionLocation,
        spotlightPosition.x,
        spotlightPosition.y,
        spotlightPosition.z
    );

    glUniform3f(
        spotlightDirectionLocation,
        spotlightDirection.x,
        spotlightDirection.y,
        spotlightDirection.z
    );

    glUniform3f(
        spotlightColorLocation,
        1.f, 0.95f, 0.8f
    );

    drawObject(ground);

    const sf::Vector3f treePosition{
        0.f,
        terrainHeight(0.f, 0.f),
        0.f
    };

    drawObject(tree, treePosition);

    for (const auto& position : balloonPositions)
    {
        drawObject(balloon, position);
    }

    for (const auto& box : world.parcels())
        drawObject(parcel, box.position, box.yaw);

    drawObject(airship, shipPosition, ship.yaw);

    auto sortedClouds = stormCloudPositions;

    const sf::Vector3f renderCameraPosition{
        camera.position.x,
        camera.position.y + cameraHeightCorrection,
        camera.position.z
    };

    std::sort(
        sortedClouds.begin(),
        sortedClouds.end(),
        [&renderCameraPosition](const auto& a, const auto& b)
        {
            const auto distance = [&renderCameraPosition](const auto& p)
                {
                    const auto delta = p - renderCameraPosition;
                    return delta.x * delta.x +
                        delta.y * delta.y +
                        delta.z * delta.z;
                };

            return distance(a) > distance(b);
        }
    );

    for (const auto& position : sortedClouds)
    {
        drawObject(stormCloud, position);
    }

    if (const GLenum error = glGetError())
        throw std::runtime_error(
            "OpenGL error: " + std::to_string(error)
        );
}