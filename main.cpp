
#include <glew.h>
#include <glfw3.h>
#include <iostream>
#include <random>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp> //this library is essential for using glm::value_ptr

/*handmade includes*/
#include "src_code/3d_space/3d_space.h"
#include "src_code/camera/camera.h"
#include "src_code/3d_objects/scenary/buildings/wall/wall.h"
#include "src_code/3d_objects/scenary/buildings/fences/wallFence/wallFence.h"
#include "src_code/utils/instanceRenderer/instanceRenderer.h"
#include "src_code/3d_objects/scenary/furniture/parkBench/parkBench.h"
#include "src_code/3d_objects/scenary/plants/tree/tree.h"
#include "src_code/utils/animatedModel/animatedModel.h"

// Variables globales para la retícula
unsigned int crosshair, crosshairVAO, crosshairVBO;
unsigned int crosshairShaderProgram;

// Variables globales para el cubo
unsigned int cubeVAO, cubeVBO;
unsigned int cubeShaderProgram;

void setupCube() {
    // Shader del cubo (igual que el grid)
    const char* cubeVertexShader = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    void main() {
        gl_Position = projection * view * model * vec4(aPos, 1.0);
    }
    )";

    const char* cubeFragmentShader = R"(
    #version 330 core
    out vec4 FragColor;
    uniform vec3 cubeColor;
    void main() {
        FragColor = vec4(cubeColor, 1.0);
    }
    )";

    // Compilar shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &cubeVertexShader, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &cubeFragmentShader, NULL);
    glCompileShader(fragmentShader);

    cubeShaderProgram = glCreateProgram();
    glAttachShader(cubeShaderProgram, vertexShader);
    glAttachShader(cubeShaderProgram, fragmentShader);
    glLinkProgram(cubeShaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Líneas del cubo wireframe (1m x 1m x 1m)
    float cubeLines[] = {
        // Base (y = 0)
        -0.5f, 0.0f, -0.5f,  0.5f, 0.0f, -0.5f,
         0.5f, 0.0f, -0.5f,  0.5f, 0.0f,  0.5f,
         0.5f, 0.0f,  0.5f, -0.5f, 0.0f,  0.5f,
        -0.5f, 0.0f,  0.5f, -0.5f, 0.0f, -0.5f,
        
        // Tapa (y = 1)
        -0.5f, 1.0f, -0.5f,  0.5f, 1.0f, -0.5f,
         0.5f, 1.0f, -0.5f,  0.5f, 1.0f,  0.5f,
         0.5f, 1.0f,  0.5f, -0.5f, 1.0f,  0.5f,
        -0.5f, 1.0f,  0.5f, -0.5f, 1.0f, -0.5f,
        
        // Conexiones verticales
        -0.5f, 0.0f, -0.5f, -0.5f, 1.0f, -0.5f,
         0.5f, 0.0f, -0.5f,  0.5f, 1.0f, -0.5f,
         0.5f, 0.0f,  0.5f,  0.5f, 1.0f,  0.5f,
        -0.5f, 0.0f,  0.5f, -0.5f, 1.0f,  0.5f
    };

    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);
    
    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeLines), cubeLines, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
}

void drawCube(Camera& camera) {
    glUseProgram(cubeShaderProgram);
    
    // Posición del cubo: 0m en X, 0.5m en Y (centro), 0m en Z
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.5f, 0.0f, 0.0f));
    
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(16.0f/9.0f);
    
    // Enviar matrices al shader
    glUniformMatrix4fv(glGetUniformLocation(cubeShaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(cubeShaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(cubeShaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    
    // Color rojo
    glUniform3f(glGetUniformLocation(cubeShaderProgram, "cubeColor"), 1.0f, 0.0f, 0.0f);
    
    // Dibujar el cubo
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_LINES, 0, 24);
    glBindVertexArray(0);
}

// Shader sources
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
uniform vec2 screenSize;
void main() {
    vec2 normalizedPos = (aPos / screenSize) * 2.0 - 1.0;
    normalizedPos.y = -normalizedPos.y; // Flip Y
    gl_Position = vec4(normalizedPos, 0.0, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
void main() {
    FragColor = vec4(1.0, 0.0, 0.0, 1.0); // Rojo
}
)";

void setupCrosshair() {
    
    // Crear shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    crosshairShaderProgram = glCreateProgram();
    glAttachShader(crosshairShaderProgram, vertexShader);
    glAttachShader(crosshairShaderProgram, fragmentShader);
    glLinkProgram(crosshairShaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Crear geometría de la retícula
    float crosshairVertices[] = {
        // Línea horizontal (relativa al centro)
        -15.0f, 0.0f,
         15.0f, 0.0f,
        // Línea vertical
         0.0f, -15.0f,
         0.0f,  15.0f
    };

    glGenVertexArrays(1, &crosshairVAO);
    glGenBuffers(1, &crosshairVBO);

    glBindVertexArray(crosshairVAO);
    glBindBuffer(GL_ARRAY_BUFFER, crosshairVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(crosshairVertices), crosshairVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
}

void drawCrosshair(int windowWidth, int windowHeight) {
    glDisable(GL_DEPTH_TEST);
    
    glUseProgram(crosshairShaderProgram);
    
    // Pasar tamaño de pantalla al shader
    int screenSizeLoc = glGetUniformLocation(crosshairShaderProgram, "screenSize");
    glUniform2f(screenSizeLoc, (float)windowWidth, (float)windowHeight);
    
    glBindVertexArray(crosshairVAO);
    
    // Configurar para dibujar líneas
    glLineWidth(2.0f);
    
    // Dibujar líneas (traducir al centro de la pantalla)
    glUniform2f(screenSizeLoc, (float)windowWidth, (float)windowHeight);
    
    // Calcular offset al centro
    int centerX = windowWidth / 2;
    int centerY = windowHeight / 2;
    
    // Actualizar vertices con posición central
    float crosshairVertices[] = {
        // Línea horizontal
        (float)(centerX - 15), (float)centerY,
        (float)(centerX + 15), (float)centerY,
        // Línea vertical
        (float)centerX, (float)(centerY - 15),
        (float)centerX, (float)(centerY + 15)
    };
    
    glBindBuffer(GL_ARRAY_BUFFER, crosshairVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(crosshairVertices), crosshairVertices);
    
    glDrawArrays(GL_LINES, 0, 4);
    
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
}

//callback para entrada/salida del mouse de la ventana
void cursor_enter_callback(GLFWwindow* window, int entered) {
    if (entered) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
        std::cout << "Mouse entered the window - cursor hidden" << std::endl;
    } else {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        std::cout << "Mouse left the window - cursor normal" << std::endl;
    }
}

// Callback para errores de GLFW
void error_callback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << std::endl;
}

// Callback para el framebuffer
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

int main() {
    // Inicializar GLFW
    glfwSetErrorCallback(error_callback);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(0.0f, 360.0f);

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    // Configurar versión de OpenGL
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Crear ventana
    GLFWwindow* window = glfwCreateWindow(1280, 720, "3D Space Debug", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    // Hacer el contexto actual
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Configurar callback para entrada/salida del mouse
    glfwSetCursorEnterCallback(window, cursor_enter_callback);

    //configuracion inicial del mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    // Inicializar GLEW
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        glfwTerminate();
        return -1;
    }

    // Configurar OpenGL
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glViewport(0, 0, 1280, 720);

    //setups generales
    setupCrosshair();
    setupCube();

    // Crear objetos de la escena
    Space3D space(140.0f);
    Camera camera(glm::vec3(0.0f, 5.0f, 60.0f));

    Wall BoundingWall_left(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(-69.0f, 0.0f, 0.0f), // posición
        125.0f,                        // largo (X local)
        1.0f,                        // alto
        0.4f,                        // grosor
        90.0f                        // yaw en grados
    );

    Wall BoundingWall_right(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(69.0f, 0.0f, 0.0f), // posición
        125.0f,                        // largo (X local)
        1.0f,                        // alto
        0.4f,                        // grosor
        90.0f                        // yaw en grados
    );

     Wall BoundingWall_front(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(0.0f, 0.0f, 61.0f), // posición
        140.0f,                        // largo (X local)
        1.0f,                        // alto
        0.4f,                        // grosor
        0.0f                        // yaw en grados
    );

    Wall BoundingWall_back(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(0.0f, 0.0f, -61.0f), // posición
        140.0f,                        // largo (X local)
        1.0f,                        // alto
        0.4f,                        // grosor
        0.0f                        // yaw en grados
    );

    Wall EntranceWall_left(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(-10.0f, 0.0f, 46.0f), // posición
        31.0f,                        // largo (X local)
        1.0f,                        // alto
        0.4f,                        // grosor
        90.0f                        // yaw en grados
    );

    Wall EntranceWall_Right(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(10.0f, 0.0f, 46.0f), // posición
        31.0f,                        // largo (X local)
        1.0f,                        // alto
        0.4f,                        // grosor
        90.0f                        // yaw en grados
    );

    Wall ScenaryWall_00(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(-32.5f, 0.0f, 51.0f), // posición
        20.0f,                        // largo (X local)
        1.5f,                        // alto
        0.4f,                        // grosor
        90.0f                        // yaw en grados
    );

    Wall ScenaryWall_01(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(-33.3f, 0.0f, 37.0f), // posición
        8.5f,                        // largo (X local)
        1.5f,                        // alto
        0.4f,                        // grosor
        101.0f                        // yaw en grados
    );

    Wall ScenaryWall_02(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(-35.0f, 0.0f, 18.5f), // posición
        20.8f,                        // largo (X local)
        1.5f,                        // alto
        0.4f,                        // grosor
        83.0f                        // yaw en grados
    );

    Wall ScenaryWall_03(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(-35.0f, 0.0f, -8.7f), // posición
        23.0f,                        // largo (X local)
        1.5f,                        // alto
        0.4f,                        // grosor
        90.0f                        // yaw en grados
    );

    Wall ScenaryWall_04(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(-35.0f, 0.0f, -43.15f), // posición
        35.5f,                        // largo (X local)
        1.5f,                        // alto
        0.4f,                        // grosor
        90.0f                        // yaw en grados
    );

    Wall ScenaryWall_05(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(14.25f, 0.0f, 31.0f), // posición
        8.3f,                        // largo (X local)
        1.5f,                        // alto
        0.4f,                        // grosor
        0.0f                        // yaw en grados
    );

    Wall ScenaryWall_06(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(29.65f, 0.0f, 27.0f), // posición
        14.25f,                        // largo (X local)
        1.5f,                        // alto
        0.4f,                        // grosor
        20.0f                        // yaw en grados
    );

    Wall ScenaryWall_07(
        "./resources/buildings/wall/Bricks/",
        "Bricks064_1K-JPG_",
        glm::vec3(37.5f, 0.0f, 6.1f), // posición
        27.75f,                        // largo (X local)
        1.5f,                        // alto
        0.4f,                        // grosor
        95.0f                        // yaw en grados
    );

    //Algorimto para crear paredes en forma circular - inicia
    int NumberOfSegments = 25;
    float CircleRadius = 20.0f;
    float SegmentAngleDegrees = 360.0f / NumberOfSegments;
    float SegmentAngleRadians = glm::radians(SegmentAngleDegrees);
    float pos_x = 0.0f;
    float pos_z = 0.0f;
    std::vector<Wall> circleWalls;

    for( int i=0; i<NumberOfSegments; i++ ) {
        
            /*
                La siguiente linea de código es la parte más importante de este bloque.
                Ya que el angulo que se obtiene orignalmente (SegmentAngleDegrees) solamente indica el punto
                sobre la circunferencia del angulo que se crea entre cada segmento, tomando como punto de inicio
                el origen del circulo hasta el punto en la circunferencia. Es decir: se calculo angulo radial, más no el tangencial.

                Para obtener al angulo tangencial primero se debe de ubicar el angulo radial y despues sumar o
                añadir la mitad del angulo del segmento, para asi obtener el angulo tangencial. Es en este ultimo
                angulo en el que se debe de rotar cada segmento para que queden alineados correctamente. Ya que el origen de cada
                segmento o pared se toma desde el centro de la misma, y no desde uno de sus extremos.
            */
            float CurrentAngleDegrees = (i * SegmentAngleDegrees) + (SegmentAngleDegrees / 2.0f);
            
            
            float CurrentAngleRadians = glm::radians(CurrentAngleDegrees);
            float CurrentWallLength = 2.0f * CircleRadius * sin(SegmentAngleRadians / 2.0f);

            pos_x = CircleRadius * cos(CurrentAngleRadians);
            pos_z = CircleRadius * sin(CurrentAngleRadians);

            float currentRotation = 90.0f - CurrentAngleDegrees;
            
            circleWalls.emplace_back(
                "./resources/buildings/wall/Bricks/",
                "Bricks064_1K-JPG_",
                glm::vec3(pos_x, 0.0f, pos_z), // posición
                CurrentWallLength + 0.175f,             // largo (X local)
                0.5f,                          // alto
                0.4f,                          // grosor
                currentRotation                // yaw en grados
            );

    }
    //Algorimto para crear paredes en forma circular - termina

    /*Seccion dedicada a las instancias de rejas - inicia*/
    // 1. Crea y carga el modelo una sola vez
    Model fenceModel;
    if (!fenceModel.LoadFromFile("./resources/buildings/wall/Classic Railings/Classic+railings.obj")) {
        std::cerr << "Error cargando el modelo de la valla" << std::endl;
    }

    // 2. Define las transformaciones para cada instancia (ejemplo: 5 vallas en posiciones diferentes)
    
    //sección para la parre trasera de la valla
    std::vector<glm::mat4> fenceInstanceMatrices_back;
    glm::vec3 basePosition(-68.0f, 1.0f, -61.0f);  // Posición base (igual a Fence_back original)
    glm::vec3 baseRotationDeg(0.0f, 90.0f, 0.0f); // Rotación base en grados
    glm::vec3 baseScale(0.007f);                  // Escala base

    for (int i = 0; i < 138; ++i) {  // 138 instancias como ejemplo
        glm::mat4 instanceMatrix(1.0f);

        // Traslación: desplaza cada instancia en X (ej: 10m entre cada una)
        glm::vec3 position = basePosition + glm::vec3(i * 1.0f, 0.0f, 0.0f);
        instanceMatrix = glm::translate(instanceMatrix, position);

        // Rotación: aplica la rotación base (convierte grados a radianes)
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));

        // Escala
        instanceMatrix = glm::scale(instanceMatrix, baseScale);

        fenceInstanceMatrices_back.push_back(instanceMatrix);
    }

    // Sección izquierda
    std::vector<glm::mat4> fenceInstanceMatrices_left;
    glm::vec3 basePosition_left(-69.0f, 1.0f, -60.0f);  // Posición base izquierda (ajusta según el área)
    glm::vec3 baseRotationDeg_left(0.0f, 0.0f, 0.0f);  // Rotación base izquierda (sin rotación Y, paralela al eje Z)
    glm::vec3 baseScale_left(0.007f);

    for (int i = 0; i < 123; ++i) {  // 123 instancias izquierdas (ajusta según el largo del muro izquierdo)
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position = basePosition_left + glm::vec3(0.0f, 0.0f, i * 1.0f);  // Desplaza en Z
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_left.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_left.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_left.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, baseScale_left);
        fenceInstanceMatrices_left.push_back(instanceMatrix);
    }

    // Sección derecha (nueva)
    std::vector<glm::mat4> fenceInstanceMatrices_right;
    glm::vec3 basePosition_right(69.0f, 1.0f, -60.0f);  // Posición base derecha
    glm::vec3 baseRotationDeg_right(0.0f, 180.0f, 0.0f); // Rotación base derecha (180° en Y para orientar hacia adentro)
    glm::vec3 baseScale_right(0.007f);

    for (int i = 0; i < 123; ++i) {  // 125 instancias derechas
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position = basePosition_right + glm::vec3(0.0f, 0.0f, i * 1.0f);  // Desplaza en Z
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_right.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_right.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_right.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, baseScale_right);
        fenceInstanceMatrices_right.push_back(instanceMatrix);
    } 
    
    //sección para la parre trasera de la valla
    std::vector<glm::mat4> fenceInstanceMatrices_front_left;
    glm::vec3 basePosition_front_left(-69.0f, 1.0f, 61.0f);  // Posición base (igual a Fence_back original)
    glm::vec3 baseRotationDeg_front_left(0.0f, 90.0f, 0.0f); // Rotación base en grados
    glm::vec3 baseScale_front_left(0.007f);                  // Escala base

    for (int i = 0; i < 59; ++i) {  // 55 instancias como ejemplo
        glm::mat4 instanceMatrix(1.0f);

        // Traslación: desplaza cada instancia en X (ej: 10m entre cada una)
        glm::vec3 position = basePosition_front_left + glm::vec3(i * 1.0f, 0.0f, 0.0f);
        instanceMatrix = glm::translate(instanceMatrix, position);

        // Rotación: aplica la rotación base (convierte grados a radianes)
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_front_left.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_front_left.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_front_left.x), glm::vec3(1.0f, 0.0f, 0.0f));

        // Escala
        instanceMatrix = glm::scale(instanceMatrix, baseScale_front_left);

        fenceInstanceMatrices_front_left.push_back(instanceMatrix);
    }

     //sección para la parre trasera de la valla
    std::vector<glm::mat4> fenceInstanceMatrices_front_right;
    glm::vec3 basePosition_front_right(11.0f, 1.0f, 61.0f);  // Posición base (igual a Fence_back original)
    glm::vec3 baseRotationDeg_front_right(0.0f, 90.0f, 0.0f); // Rotación base en grados
    glm::vec3 baseScale_front_right(0.007f);                  // Escala base

    for (int i = 0; i < 59; ++i) {  // 55 instancias como ejemplo
        glm::mat4 instanceMatrix(1.0f);

        // Traslación: desplaza cada instancia en X (ej: 10m entre cada una)
        glm::vec3 position = basePosition_front_right + glm::vec3(i * 1.0f, 0.0f, 0.0f);
        instanceMatrix = glm::translate(instanceMatrix, position);

        // Rotación: aplica la rotación base (convierte grados a radianes)
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_front_right.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_front_right.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_front_right.x), glm::vec3(1.0f, 0.0f, 0.0f));

        // Escala
        instanceMatrix = glm::scale(instanceMatrix, baseScale_front_right);

        fenceInstanceMatrices_front_right.push_back(instanceMatrix);
    }

    //Entrance wall left
    std::vector<glm::mat4> fenceInstanceMatrices_entrance_left;
    glm::vec3 basePosition_entrance_left(-10.0f, 1.0f, 32.0f);  // Posición base izquierda
    glm::vec3 baseRotationDeg_entrance_left(0.0f, 0.0f, 0.0f);  // Rotación base izquierda (sin rotación Y, paralela al eje Z)
    glm::vec3 baseScale_entrance_left(0.007f);

    for (int i = 0; i < 29; ++i) {  // 30 instancias izquierdas
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position = basePosition_entrance_left + glm::vec3(0.0f, 0.0f, i * 1.0f);  // Desplaza en Z
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_entrance_left.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_entrance_left.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_entrance_left.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, baseScale_entrance_left);
        fenceInstanceMatrices_entrance_left.push_back(instanceMatrix);
    }

    //Entrance wall right
    std::vector<glm::mat4> fenceInstanceMatrices_entrance_right;
    glm::vec3 basePosition_entrance_right(10.0f, 1.0f, 32.0f);  // Posición base derecha
    glm::vec3 baseRotationDeg_entrance_right(0.0f, 0.0f, 0.0f);  // Rotación base derecha (sin rotación Y, paralela al eje Z)
    glm::vec3 baseScale_entrance_right(0.007f);

    for (int i = 0; i < 29; ++i) {  // 30 instancias derechas
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position = basePosition_entrance_right + glm::vec3(0.0f, 0.0f, i * 1.0f);  // Desplaza en Z
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_entrance_right.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_entrance_right.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(baseRotationDeg_entrance_right.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, baseScale_entrance_right);
        fenceInstanceMatrices_entrance_right.push_back(instanceMatrix);
    }

    // 3. Configura las instancias en el modelo
    std::vector<glm::mat4> allFenceInstances;
    allFenceInstances.insert(allFenceInstances.end(), fenceInstanceMatrices_back.begin(), fenceInstanceMatrices_back.end());
    allFenceInstances.insert(allFenceInstances.end(), fenceInstanceMatrices_left.begin(), fenceInstanceMatrices_left.end());
    allFenceInstances.insert(allFenceInstances.end(), fenceInstanceMatrices_right.begin(), fenceInstanceMatrices_right.end());
    allFenceInstances.insert(allFenceInstances.end(), fenceInstanceMatrices_front_left.begin(), fenceInstanceMatrices_front_left.end());
    allFenceInstances.insert(allFenceInstances.end(), fenceInstanceMatrices_front_right.begin(), fenceInstanceMatrices_front_right.end());
    allFenceInstances.insert(allFenceInstances.end(), fenceInstanceMatrices_entrance_left.begin(), fenceInstanceMatrices_entrance_left.end());
    allFenceInstances.insert(allFenceInstances.end(), fenceInstanceMatrices_entrance_right.begin(), fenceInstanceMatrices_entrance_right.end());

    fenceModel.SetInstanceData(allFenceInstances);
    /*Seccion dedicada a las instancias de rejas - termina*/

    // Carga el modelo de banco una sola vez
    Model parkBenchModel;
    if (!parkBenchModel.LoadFromFile("./resources/scenary/Bench/Bench_4.obj")) {
        std::cerr << "Error cargando el modelo del banco" << std::endl;
    }

    // Crea las matrices de instancia para los bancos (basado en las posiciones, rotaciones y escalas originales)
    std::vector<glm::mat4> parkBenchInstances;

    // Banco 00: pos (9,0,57), rot (0,0,0), scale (1.25,1.25,1.25)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.0f, 0.0f, 57.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(1.25f, 1.25f, 1.25f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        parkBenchInstances.push_back(instanceMatrix);
    }

    // Banco 01: pos (9,0,47), rot (0,0,0), scale (1.25,1.25,1.25)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.0f, 0.0f, 47.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(1.25f, 1.25f, 1.25f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        parkBenchInstances.push_back(instanceMatrix);
    }

    // Banco 02: pos (9,0,37), rot (0,0,0), scale (1.25,1.25,1.25)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.0f, 0.0f, 37.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(1.25f, 1.25f, 1.25f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        parkBenchInstances.push_back(instanceMatrix);
    }

    // Banco 03: pos (-9,0,57), rot (0,180,0), scale (1.25,1.25,1.25)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-9.0f, 0.0f, 57.0f);
        glm::vec3 rotationDeg(0.0f, 180.0f, 0.0f);
        glm::vec3 scale(1.25f, 1.25f, 1.25f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        parkBenchInstances.push_back(instanceMatrix);
    }

    // Banco 04: pos (-9,0,47), rot (0,180,0), scale (1.25,1.25,1.25)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-9.0f, 0.0f, 47.0f);
        glm::vec3 rotationDeg(0.0f, 180.0f, 0.0f);
        glm::vec3 scale(1.25f, 1.25f, 1.25f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        parkBenchInstances.push_back(instanceMatrix);
    }

    // Banco 05: pos (-9,0,37), rot (0,180,0), scale (1.25,1.25,1.25)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-9.0f, 0.0f, 37.0f);
        glm::vec3 rotationDeg(0.0f, 180.0f, 0.0f);
        glm::vec3 scale(1.25f, 1.25f, 1.25f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        parkBenchInstances.push_back(instanceMatrix);
    }

    // Configura los datos de instancias en el modelo
    parkBenchModel.SetInstanceData(parkBenchInstances);

    // Carga el modelo de árbol una sola vez
    Model treeModel;
    if (!treeModel.LoadFromFile("./resources/scenary/Arboles/cgaxis_model_62_21/cgaxis_models_62_21.obj")) {
        std::cerr << "Error cargando el modelo del árbol" << std::endl;
    }

    // Crea las matrices de instancia para los árboles (basado en las posiciones, rotaciones aleatorias y escalas originales)
    std::vector<glm::mat4> treeInstances;

    // Árbol 00: pos (9,0,52), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.2f, 0.0f, 52.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

    // Árbol 01: pos (9,0,42), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.3f, 0.0f, 42.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

    // Árbol 02: pos (9,0,32), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.3f, 0.0f, 32.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

    // Árbol 03: pos (-9,0,52), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-8.7f, 0.0f, 52.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

    // Árbol 04: pos (-9,0,42), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-8.7f, 0.0f, 42.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

    // Árbol 05: pos (-9,0,32), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-8.7f, 0.0f, 32.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }


    // Árbol 06: pos (0,0,50), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(0.0f, 0.0f, 50.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

    // Árbol 07: pos (0,0,37), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(0.0f, 0.0f, 37.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

    // Árbol 08: pos (0,0,37), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-11.5f, 0.0f, 47.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

      // Árbol 08: pos (0,0,37), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-11.5f, 0.0f, 37.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

       // Árbol 08: pos (0,0,37), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-11.5f, 0.0f, 57.0f);
        glm::vec3 rotationDeg(0.0f, dis(gen), 0.0f);  // Rotación aleatoria en Y
        glm::vec3 scale(0.025f, 0.025f, 0.025f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        treeInstances.push_back(instanceMatrix);
    }

    // Configura los datos de instancias en el modelo
    treeModel.SetInstanceData(treeInstances);

    // Carga el modelo de árbol una sola vez
    Model MacetaModel;
    if (!MacetaModel.LoadFromFile("./resources/scenary/Arboles/Maceta/Maceta.obj")) {
        std::cerr << "Error cargando el modelo del árbol" << std::endl;
    }

    // Crea las matrices de instancia para los árboles (basado en las posiciones, rotaciones aleatorias y escalas originales)
    std::vector<glm::mat4> MacetaInstances;
    
    // Árbol 00: pos (9,0,52), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.0f, 0.0f, 52.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(0.01f, 0.01f, 0.01f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        MacetaInstances.push_back(instanceMatrix);
    }
    
    // Árbol 01: pos (9,0,42), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.0f, 0.0f, 42.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(0.01f, 0.01f, 0.01f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        MacetaInstances.push_back(instanceMatrix);
    }
    
    // Árbol 02: pos (9,0,32), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(9.0f, 0.0f, 32.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(0.01f, 0.01f, 0.01f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        MacetaInstances.push_back(instanceMatrix);
    }
    
    // Árbol 03: pos (-9,0,52), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-9.0f, 0.0f, 52.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(0.01f, 0.01f, 0.01f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        MacetaInstances.push_back(instanceMatrix);
    }
    
    // Árbol 04: pos (-9,0,42), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-9.0f, 0.0f, 42.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(0.01f, 0.01f, 0.01f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        MacetaInstances.push_back(instanceMatrix);
    }
    
    // Árbol 05: pos (-9,0,32), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-9.0f, 0.0f, 32.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(0.01f, 0.01f, 0.01f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        MacetaInstances.push_back(instanceMatrix);
    }
    
    // Árbol 06: pos (0,0,50), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-0.3f, 0.0f, 50.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(0.01f, 0.01f, 0.01f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        MacetaInstances.push_back(instanceMatrix);
    }
    
    //maceta 07: pos (0,0,37), rot (0, aleatorio, 0), scale (0.025,0.025,0.025)
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-0.3f, 0.0f, 37.0f);
        glm::vec3 rotationDeg(0.0f, 0.0f, 0.0f);
        glm::vec3 scale(0.01f, 0.01f, 0.01f);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        MacetaInstances.push_back(instanceMatrix);
    }
    
    // Configura los datos de instancias en el modelo
    MacetaModel.SetInstanceData(MacetaInstances);

    //Domos
    Model ModelDome;
    if (!ModelDome.LoadFromFile("./resources/scenary/Domo/domo.obj")) {
        std::cerr << "Error cargando el modelo del domo" << std::endl;
    }

    float baseDomeRotationy = -120.0f;
    float DomeScale = 15.0f;
    float DomeScale_right_00 = 13.5f;
    std::vector<glm::mat4> domeInstances;
    
    //centro
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(0.0f, 0.001f, 0.0f);
        glm::vec3 rotationDeg(0.0f, baseDomeRotationy + (-90.0f) - 2.5f, 0.0f);
        glm::vec3 scale(DomeScale, DomeScale, DomeScale);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        domeInstances.push_back(instanceMatrix);
    }

    // domos izquierda
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-50.0f, 0.001f, 40.0f);
        glm::vec3 rotationDeg(0.0f, baseDomeRotationy + 35.0f, 0.0f);
        glm::vec3 scale(DomeScale, DomeScale, DomeScale);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        domeInstances.push_back(instanceMatrix);
    }

    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-50.0f, 0.001f, 5.0f);
        glm::vec3 rotationDeg(0.0f, baseDomeRotationy, 0.0f);
        glm::vec3 scale(DomeScale, DomeScale, DomeScale);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        domeInstances.push_back(instanceMatrix);
    }

    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(-50.0f, 0.001f, -30.0f);
        glm::vec3 rotationDeg(0.0f, baseDomeRotationy - 25.0f , 0.0f);
        glm::vec3 scale(DomeScale, DomeScale, DomeScale);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        domeInstances.push_back(instanceMatrix);
    }

    //domos derecha
    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(23.0f, 0.001f, 45.0f);
        glm::vec3 rotationDeg(0.0f, baseDomeRotationy + 90.0f + 10.0f, 0.0f);
        glm::vec3 scale(DomeScale_right_00, DomeScale_right_00, DomeScale_right_00);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        domeInstances.push_back(instanceMatrix);
    }

    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(52.5f, 0.001f, 30.0f);
        glm::vec3 rotationDeg(0.0f, baseDomeRotationy + (180.0f) - 25.0f, 0.0f);
        glm::vec3 scale(DomeScale, DomeScale, DomeScale);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        domeInstances.push_back(instanceMatrix);
    }

    {
        glm::mat4 instanceMatrix(1.0f);
        glm::vec3 position(52.0f, 0.001f, -10.0f);
        glm::vec3 rotationDeg(0.0f, baseDomeRotationy + (180.0f) , 0.0f);
        glm::vec3 scale(DomeScale, DomeScale, DomeScale);
        instanceMatrix = glm::translate(instanceMatrix, position);
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        instanceMatrix = glm::rotate(instanceMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        instanceMatrix = glm::scale(instanceMatrix, scale);
        domeInstances.push_back(instanceMatrix);
    }


    ModelDome.SetInstanceData(domeInstances);

    //inicializa el espacio 3D
    space.Initialize();

    std::cout << "Starting render loop..." << std::endl;

    //variable to use with delta time
    float lastFrame = 0.0f;

    glEnable(GL_DEPTH_TEST);
    glClearDepth(1.0f); // asegura que el clear del depth lo deje en 1.0
    glViewport(0, 0, 1280, 720);

    // Loop principal
    while (!glfwWindowShouldClose(window)) {
        
        //calculate delta time
        float currentFrame = glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        //process input of the camera
        camera.ProcessInput(window, camera, deltaTime);

        // Limpiar buffers
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glDepthMask(GL_TRUE);
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Renderizar
        space.Render(camera);
        
        /*Seccion para mostrar todo lo que va dentro del espacio 3d - inicia*/
        drawCube(camera);

        BoundingWall_left.Render(camera);
        BoundingWall_right.Render(camera);
        BoundingWall_front.Render(camera);
        BoundingWall_back.Render(camera);
        EntranceWall_left.Render(camera);
        EntranceWall_Right.Render(camera);
        ScenaryWall_00.Render(camera);
        ScenaryWall_01.Render(camera);
        ScenaryWall_02.Render(camera);
        ScenaryWall_03.Render(camera);
        ScenaryWall_04.Render(camera);
        ScenaryWall_05.Render(camera);
        ScenaryWall_06.Render(camera);
        ScenaryWall_07.Render(camera);
        for( auto& wall : circleWalls )
        {
            wall.Render( camera );
        }

        //seccion para las instancias de los modelos - inicia
        glUseProgram(space.GetShaderProgram());  // Asegura que el programa esté activo
        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 projection = camera.GetProjectionMatrix(16.0f/9.0f);
        glUniformMatrix4fv(glGetUniformLocation(space.GetShaderProgram(), "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(space.GetShaderProgram(), "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        fenceModel.Draw( space.GetShaderProgram(), glm::mat4(1.0f) );     // La matriz de modelo no se usa en instancias
        parkBenchModel.Draw( space.GetShaderProgram(), glm::mat4(1.0f) ); // La matriz de modelo no se usa en instancias
        treeModel.Draw( space.GetShaderProgram(), glm::mat4(1.0f) );      // La matriz de modelo no se usa en instancias
        MacetaModel.Draw( space.GetShaderProgram(), glm::mat4(1.0f) );      // La matriz de modelo no se usa en instancias
        //ArbustoModel.Draw( space.GetShaderProgram(), glm::mat4(1.0f) );      // La matriz de modelo no se usa en instancias
        ModelDome.Draw( space.GetShaderProgram(), glm::mat4(1.0f) );      // La matriz de modelo no se usa en instancias
        //seccion para las instancias de los modelos - termina


        /*Seccion para mostrar todo lo que va dentro del espacio 3d - termina*/

        //draw reticle above everything else
        int windowWidth, windowHeight;
        glfwGetWindowSize(window, &windowWidth, &windowHeight);
        drawCrosshair(windowWidth, windowHeight);

        // Intercambiar buffers y procesar eventos
        glfwSwapBuffers(window);
        glfwPollEvents();

        // Salir con ESC
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }
    }

    // Limpiar recursos
    glfwTerminate();
    return 0;
}