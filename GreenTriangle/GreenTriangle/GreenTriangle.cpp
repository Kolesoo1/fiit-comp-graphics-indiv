
#include <SFML/Window.hpp>
#include <glad/glad.h>

#include <iostream>
#include <optional>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>

std::string LoadShaderSource(const std::string& path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        std::cerr << "Failed to open shader file: " << path << '\n';

        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    if (file.bad())
    {
        std::cerr << "Failed to read shader file: " << path << '\n';

        return "";
    }

    return buffer.str();
}

void ShaderLog(GLuint shader)
{
    GLint infoLogLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLogLength);

    if (infoLogLength > 1)
    {
        std::vector<char> infoLog(infoLogLength);

        glGetShaderInfoLog(
            shader,
            infoLogLength,
            nullptr,
            infoLog.data()
        );

        std::cout << "Shader InfoLog: "
            << infoLog.data()
            << '\n';
    }
}

GLuint CompileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);

    if (shader == 0)
    {
        std::cerr << "Failed to create shader\n";
        return 0;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (success != GL_TRUE)
    {
        std::cerr << "Shader compilation failed\n";
        ShaderLog(shader);

        glDeleteShader(shader);
        return 0;
    }

    std::cout << "Shader compiled successfully\n";

    return shader;
}

void ProgramLog(GLuint program)
{
    GLint infoLogLength = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infoLogLength);

    if (infoLogLength > 1)
    {
        std::vector<char> infoLog(infoLogLength);

        glGetProgramInfoLog(
            program,
            infoLogLength,
            nullptr,
            infoLog.data()
        );

        std::cout << "Program InfoLog: "
            << infoLog.data()
            << '\n';
    }
}

GLuint CreateShaderProgram(GLuint vertexShader, GLuint fragmentShader)
{
    GLuint program = glCreateProgram();

    if (program == 0)
    {
        std::cerr << "Failed to create shader program\n";
        return 0;
    }

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    glLinkProgram(program);

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (success != GL_TRUE)
    {
        std::cerr << "Program linking failed\n";
        ProgramLog(program);

        glDeleteProgram(program);
        return 0;
    }

    std::cout << "Shader program linked successfully\n";

    return program;
}

sf::Window InitWindow(int width = 800, int height = 600)
{
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Attribute::Core;

    return sf::Window(
        sf::VideoMode({
            sf::VideoMode(sf::Vector2u(
                static_cast<unsigned int>(width),
                static_cast<unsigned int>(height)
            )),
        }),
        "Green Triangle - OpenGL",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );
}

int main()
{
    sf::Window window = InitWindow();

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(sf::Context::getFunction)))
    {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << '\n';

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    std::string vertexShaderSource = LoadShaderSource("shaders/vertex.glsl");
    std::string fragmentShaderSource = LoadShaderSource("shaders/fragment.glsl");

    if (vertexShaderSource.empty() || fragmentShaderSource.empty())
    {
        return -1;
    }

    GLuint vertexShader = CompileShader(
        GL_VERTEX_SHADER,
        vertexShaderSource.c_str()
    );

    GLuint fragmentShader = CompileShader(
        GL_FRAGMENT_SHADER,
        fragmentShaderSource.c_str()
    );

    if (vertexShader == 0 || fragmentShader == 0)
    {
        if (vertexShader != 0)
            glDeleteShader(vertexShader);

        if (fragmentShader != 0)
            glDeleteShader(fragmentShader);

        return -1;
    }

    GLuint shaderProgram = CreateShaderProgram(
        vertexShader,
        fragmentShader
    );

    if (shaderProgram == 0)
    {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return -1;
    }

    GLint positionAttribute = glGetAttribLocation(
        shaderProgram,
        "position"
    );

    if (positionAttribute == -1)
    {
        std::cerr << "Failed to get position attribute\n";

        glDeleteProgram(shaderProgram);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return -1;
    }

    std::cout << "Position attribute location: " << positionAttribute << '\n';

    float vertices[] =
    {
        -0.5f, -0.5f,
         0.5f, -0.5f,
         0.0f,  0.5f
    };

    GLuint VAO = 0;
    GLuint VBO = 0;

    // VAO и VBO
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    if (VAO == 0 || VBO == 0)
    {
        std::cerr << "Failed to create VAO or VBO\n";

        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteProgram(shaderProgram);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return -1;
    }
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    // атрибуты
    glEnableVertexAttribArray(positionAttribute);

    glVertexAttribPointer(
        positionAttribute,
        2,
        GL_FLOAT,
        GL_FALSE,
        2 * sizeof(float),
        nullptr
    );

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
        }

        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);

        glDrawArrays(GL_TRIANGLES, 0, 3);

        window.display();
    }

    // Освобождение ресурсов
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return 0;
}
