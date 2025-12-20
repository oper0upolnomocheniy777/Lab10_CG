#include <SFML/Window.hpp>
#include <GL/glew.h>
#include <iostream>
#include <vector>

void ShaderLog(unsigned int shader) {
    int infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1) {
        int charsWritten = 0;
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        std::cout << "InfoLog: " << infoLog.data() << std::endl;
    }
}

// Функция для проверки ошибок OpenGL
void checkGLError(const char* context) {
    GLenum error = glGetError();
    while (error != GL_NO_ERROR) {
        std::cout << "OpenGL error in " << context << ": " << error << std::endl;
        error = glGetError();
    }
}

int main() {
    // 1. Инициализация окна (шаг из презентации) - SFML 3.0 синтаксис
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.stencilBits = 8;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(sf::VideoMode({ 800, 600 }),
        "Green Triangle - OpenGL",
        sf::State::Windowed,
        settings);
    window.setVerticalSyncEnabled(true);

    // Инициализация GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Не удалось инициализировать GLEW" << std::endl;
        return -1;
    }

    // 2. Инициализация шейдеров
    // Вершинный шейдер
    const char* vertexShaderSource = R"(
        #version 330 core
        layout(location = 0) in vec3 aPos;
        void main() {
            gl_Position = vec4(aPos, 1.0);
        }
    )";

    // Фрагментный шейдер (зелёный цвет)
    const char* fragmentShaderSource = R"(
        #version 330 core
        out vec4 FragColor;
        void main() {
            FragColor = vec4(0.0, 1.0, 0.0, 1.0);
        }
    )";

    // 2.1 Создание объектов шейдеров
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    checkGLError("glCreateShader");

    // 2.2 Инициализация исходным кодом
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    checkGLError("glShaderSource");

    // 2.3 Компиляция
    glCompileShader(vertexShader);
    glCompileShader(fragmentShader);
    checkGLError("glCompileShader");

    // 2.4 Обработка ошибок
    std::cout << "Vertex shader log:" << std::endl;
    ShaderLog(vertexShader);
    std::cout << "Fragment shader log:" << std::endl;
    ShaderLog(fragmentShader);

    // 3. Инициализация шейдерной программы
    GLuint shaderProgram = glCreateProgram();
    checkGLError("glCreateProgram");

    // 3.1 Присоединение шейдеров
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    checkGLError("glAttachShader");

    // 3.2 Линковка программы
    glLinkProgram(shaderProgram);
    checkGLError("glLinkProgram");

    // 3.3 Проверка линковки
    GLint linkSuccess;
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &linkSuccess);
    if (!linkSuccess) {
        char infoLog[512];
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "Program linking error: " << infoLog << std::endl;
    }

    // 4. Получение id атрибутов из шейдерной программы
    GLint positionAttrib = glGetAttribLocation(shaderProgram, "aPos");
    if (positionAttrib == -1) {
        std::cout << "Error: attribute 'aPos' not found in shader program" << std::endl;
    }
    else {
        std::cout << "Attribute 'aPos' location: " << positionAttrib << std::endl;
    }
    checkGLError("glGetAttribLocation");

    // 5. Инициализация VBO
    float vertices[] = {
        -0.5f, -0.5f, 0.0f,  // левый нижний
         0.5f, -0.5f, 0.0f,  // правый нижний
         0.0f,  0.9f, 0.0f   // верхний
    };

    GLuint VBO;
    glGenBuffers(1, &VBO);
    checkGLError("glGenBuffers");

    // 5.1 Биндинг VBO
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    checkGLError("glBindBuffer");

    // 5.2 Заполнение данными
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    checkGLError("glBufferData");

    // 5.3 Разбиндинг (хороший тон)
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkGLError("glBindBuffer unbind");

    // 6. Создание VAO
    GLuint VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    checkGLError("glGenVertexArrays");

    // 6.1 Привязка VBO к VAO
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glVertexAttribPointer(positionAttrib, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(positionAttrib);
    checkGLError("glVertexAttribPointer");

    // 6.2 Разбиндинг
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    checkGLError("unbind buffers");

    // 7. Основной цикл отрисовки
    while (window.isOpen()) {
        // Обработка событий SFML 3.0
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        // 7.1 Очистка экрана чёрным цветом
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        checkGLError("glClear");

        // 7.2 Установка шейдерной программы
        glUseProgram(shaderProgram);
        checkGLError("glUseProgram");

        // 7.3 Включение аттрибута
        glEnableVertexAttribArray(positionAttrib);
        checkGLError("glEnableVertexAttribArray");

        // 7.4 Биндинг VAO
        glBindVertexArray(VAO);
        checkGLError("glBindVertexArray");

        // 7.5 Отрисовка треугольника
        glDrawArrays(GL_TRIANGLES, 0, 3);
        checkGLError("glDrawArrays");

        // 7.6 Отображение результата
        window.display();
    }

    // 8. Очистка ресурсов
    glDisableVertexAttribArray(positionAttrib);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    std::cout << "Program finished successfully" << std::endl;
    return 0;
}