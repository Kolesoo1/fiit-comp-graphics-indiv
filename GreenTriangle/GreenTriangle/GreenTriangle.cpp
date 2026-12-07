#include <glad/glad.h>

#include <SFML/Window.hpp>
#include <SFML/Window/Context.hpp>

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

// Размеры окна
constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;

GLuint vertexShader = 0;
GLuint fragmentShader = 0;
GLuint shaderProgram = 0;

GLuint VAO = 0;
GLuint VBO = 0;

GLint positionAttribute = -1;


sf::Window InitWindow(int width, int height);
bool Init();
bool InitShader();
bool InitBuffers();
void Draw();
void Release();
std::string LoadShaderSource(const std::string& filePath);
std::string ShaderLog(GLuint shader);
std::string ProgramLog(GLuint program);
GLuint CompileShader(GLenum type, const std::string& source);
GLuint CreateShaderProgram(GLuint vertexShader, GLuint fragmentShader);


sf::Window InitWindow(int width, int height)
{
    sf::ContextSettings settings;

    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Attribute::Core;

    return sf::Window(
        sf::VideoMode(sf::Vector2u(
            static_cast<unsigned int>(width),
            static_cast<unsigned int>(height)
        )),
        "Green Triangle - OpenGL",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );
}


std::string LoadShaderSource(const std::string& filePath)
{
    std::ifstream file(filePath);

    if (!file.is_open())
    {
        std::cerr << "Failed to open shader file: "
            << filePath << '\n';

        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    if (file.bad())
    {
        std::cerr << "Failed to read shader file: "
            << filePath << '\n';

        return "";
    }

    return buffer.str();
}


std::string ShaderLog(GLuint shader)
{
    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);

    if (logLength <= 1)
        return "";

    std::string log(static_cast<size_t>(logLength), '\0');

    glGetShaderInfoLog(
        shader,
        logLength,
        nullptr,
        log.data()
    );

    return log;
}


std::string ProgramLog(GLuint program)
{
    GLint logLength = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);

    if (logLength <= 1)
        return "";

    std::string log(static_cast<size_t>(logLength), '\0');

    glGetProgramInfoLog(
        program,
        logLength,
        nullptr,
        log.data()
    );

    return log;
}


GLuint CompileShader(GLenum type, const std::string& source)
{
    GLuint shader = glCreateShader(type);

    if (shader == 0)
    {
        std::cerr << "Failed to create shader\n";
        return 0;
    }

    const char* sourceCode = source.c_str();

    // Загружается код шейдера в объект
    glShaderSource(
        shader,
        1,
        &sourceCode,
        nullptr
    );

    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (success != GL_TRUE)
    {
        std::cerr << "Shader compilation failed:\n"
            << ShaderLog(shader) << '\n';

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}


GLuint CreateShaderProgram(
    GLuint vertexShader,
    GLuint fragmentShader
)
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
        std::cerr << "Shader program linking failed:\n"
            << ProgramLog(program) << '\n';

        glDeleteProgram(program);
        return 0;
    }

    return program;
}


bool InitShader()
{
    std::string vertexSource = LoadShaderSource("shaders/vertex.glsl");

    std::string fragmentSource = LoadShaderSource("shaders/fragment.glsl");

    if (vertexSource.empty() || fragmentSource.empty())
        return false;

    vertexShader = CompileShader(GL_VERTEX_SHADER, vertexSource);

    if (vertexShader == 0)
        return false;
    
    fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (fragmentShader == 0)
        return false;

    shaderProgram = CreateShaderProgram(vertexShader, fragmentShader);

    if (shaderProgram == 0)
        return false;

    positionAttribute = glGetAttribLocation(shaderProgram, "position");

    if (positionAttribute == -1)
    {
        std::cerr << "Attribute 'position' not found\n";
        return false;
    }

    return true;
}


bool InitBuffers()
{
    float vertices[] =
    {
        -1.0f, -1.0f,
         1.0f, -1.0f,
         0.0f,  1.0f
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    if (VAO == 0 || VBO == 0)
    {
        std::cerr << "Failed to create vertex buffers\n";
        return false;
    }

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    // Передаём координаты вершин в видеопамять
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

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

    return true;
}


bool Init()
{
    if (!InitShader())
        return false;

    if (!InitBuffers())
        return false;

    return true;
}


void Draw()
{
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(shaderProgram);
    glBindVertexArray(VAO);

    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindVertexArray(0);
}


void Release()
{
    if (VAO != 0)
    {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }

    if (VBO != 0)
    {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }

    if (shaderProgram != 0)
    {
        glDeleteProgram(shaderProgram);
        shaderProgram = 0;
    }

    if (vertexShader != 0)
    {
        glDeleteShader(vertexShader);
        vertexShader = 0;
    }

    if (fragmentShader != 0)
    {
        glDeleteShader(fragmentShader);
        fragmentShader = 0;
    }

    positionAttribute = -1;
}


int main()
{
    sf::Window window = InitWindow(
        WINDOW_WIDTH,
        WINDOW_HEIGHT
    );

    if (!window.setActive(true))
    {
        std::cerr << "Failed to activate OpenGL context\n";
        return -1;
    }
    
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(sf::Context::getFunction)))
    {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    // Задаём область окна
    glViewport(0, 0, static_cast<GLsizei>(WINDOW_WIDTH), static_cast<GLsizei>(WINDOW_HEIGHT));

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    if (!Init())
    {
        Release();
        return -1;
    }

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* resized =
                event->getIf<sf::Event::Resized>())
            {
                glViewport(
                    0,
                    0,
                    static_cast<GLsizei>(resized->size.x),
                    static_cast<GLsizei>(resized->size.y)
                );
            }
        }

        Draw();

        window.display();
    }

    Release();

    return 0;
}