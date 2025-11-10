
#include "3d_space.h"
#include <iostream>
#include <algorithm>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp> //this library is essential for using glm::value_ptr

#include <array>
#include <string>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h> // Asegúrate de tener stb_image.h en tu proyecto

// Add setup for general shaderProgram (e.g., for models)
// Example: Compile a basic vertex/fragment shader for models
const char* modelVertexShaderSource = R"(
    #version 330 core
    
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aNormal;
    layout (location = 2) in vec2 aTexCoord;
    
    //se tiene que declarar las 4 columnas de la matriz de instancia
    //en las ubicaciones 3,4,5,6
    layout (location = 3) in vec4 instanceMatrixCol1;
    layout (location = 4) in vec4 instanceMatrixCol2;
    layout (location = 5) in vec4 instanceMatrixCol3;
    layout (location = 6) in vec4 instanceMatrixCol4;

    uniform mat4 view;
    uniform mat4 projection;
    uniform mat4 model;
    uniform bool isInstanced; // Indica si se está usando instanciado
    
    out vec3 FragPos;
    out vec3 Normal;
    out vec2 TexCoord;

    void main() {

        mat4 modelMatrix;

        if(isInstanced){
            //se debe de reconstruir la matriz de instancia 4x4 a partir de las columnas
            mat4 instanceModelMatrix = mat4(
                instanceMatrixCol1,
                instanceMatrixCol2,
                instanceMatrixCol3,
                instanceMatrixCol4
            );
            modelMatrix = instanceModelMatrix;
        }else{
            modelMatrix = model;
        }

        vec4 worldPos = modelMatrix * vec4(aPos, 1.0);
        FragPos = vec3(worldPos);
        Normal = mat3(transpose(inverse(modelMatrix))) * aNormal;
        TexCoord = aTexCoord;
        
        gl_Position = projection * view * worldPos;
    }
)";

const char* modelFragmentShaderSource = R"(
    #version 330 core
    
    struct Material {
        vec3 diffuse;
        vec3 specular;
        vec3 emissive;
        float shininess;
        float opacity;
    };
    
    uniform Material material;
    uniform sampler2D diffuseTexture;
    uniform bool useTexture;
    
    in vec2 TexCoord;
    out vec4 FragColor;
    
    void main() {
        vec4 texColor;
        
        if (useTexture) {
            texColor = texture(diffuseTexture, TexCoord);
            // Si la textura tiene canal alpha y es muy transparente, descartar
            if (texColor.a < 0.1) {
                discard;
            }
        } else {
            // Usar color difuso del material cuando no hay textura
            texColor = vec4(material.diffuse, material.opacity);
        }
        
        // Combina color de textura con color del material
        vec3 result = texColor.rgb * material.diffuse;
        
        // Añade componente emisiva
        result += material.emissive;
        
        FragColor = vec4(result, texColor.a * material.opacity);
    }
)";

// Shaders para el skybox (evita z-fighting forzando profundidad a 1.0)
static const char* kSkyboxVS = R"(
#version 330 core
layout(location=0) in vec3 aPosition;
out vec3 vDir;
uniform mat4 uView;
uniform mat4 uProj;
void main(){
    vDir = aPosition;
    mat4 viewNoTranslation = mat4(mat3(uView));
    vec4 clip = uProj * viewNoTranslation * vec4(aPosition, 1.0);
    gl_Position = vec4(clip.xy, clip.w, clip.w);
}
)";

static const char* kSkyboxFS = R"(
#version 330 core
in vec3 vDir;
out vec4 FragColor;
uniform samplerCube uSkyTex;
void main(){
    FragColor = texture(uSkyTex, normalize(vDir));
}
)";

/*shaders for the background - begin*/
const char* backgroundVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;
out vec2 TexCoord;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    TexCoord = aTexCoord;
}
)";

const char* backgroundFragmentShaderSource = R"(
#version 330 core
in vec2 TexCoord;
out vec4 FragColor;
uniform sampler2D backgroundTexture;
void main() {
    FragColor = texture(backgroundTexture, TexCoord);
}
)";
/*shaders for the background - end*/

/*shaders for the floor - begin*/
const char* floorVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTextCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec2 TextCoord;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    TextCoord = aTextCoord;
}
)";

const char* floorFragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;

in vec2 TextCoord;
uniform sampler2D textureFloor;

void main() {
    FragColor = texture(textureFloor, TextCoord);
}
)";
/*shaders for the floor - end*/

/*shaders for the bounding box - begin*/
const char* boundingBoxVertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTextCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec2 TextCoord;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    TextCoord = aTextCoord;
}
)";

const char* boundingBoxFragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;

in vec2 TextCoord;
uniform sampler2D textureWall;

void main() {
    FragColor = texture(textureWall, TextCoord);
}
)";
/*shaders for the bounding box - end*/

/*constructors*/
Space3D::Space3D(float size) : size(size) {
    Initialize();
}

/*destructors*/
Space3D::~Space3D() {
    Cleanup();
}

//initialize the space
void Space3D::Initialize() {
    setupShaders();
    initializeTextures();
    setupFloor();
    setupBoundingBox();
    SetupMeterGrid();
    setupSkyBox();

    glEnable(GL_DEPTH_TEST); //activa la prueba de profundidad

    // Habilitar blending globalmente (puede hacerse también en main)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}


//full process to setup shaders, floor and bounding box
void Space3D::setupShaders() {

    //compile floor shader
    GLuint floorVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(floorVertexShader, 1, &floorVertexShaderSource, NULL);
    glCompileShader(floorVertexShader);
    
    //checks for shader compile errors
    int success;
    char infoLog[512];
    glGetShaderiv(floorVertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(floorVertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FLOOR_VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    
    GLuint floorFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(floorFragmentShader, 1, &floorFragmentShaderSource, NULL);
    glCompileShader(floorFragmentShader);
    
    glGetShaderiv(floorFragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(floorFragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FLOOR_FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    
    floorShaderProgram = glCreateProgram();
    glAttachShader(floorShaderProgram, floorVertexShader);
    glAttachShader(floorShaderProgram, floorFragmentShader);
    glLinkProgram(floorShaderProgram);
    
    glGetProgramiv(floorShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(floorShaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FLOOR_PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    
    glDeleteShader(floorVertexShader);
    glDeleteShader(floorFragmentShader);
    
    //compiles bounding box shader
    GLuint boundingBoxVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(boundingBoxVertexShader, 1, &boundingBoxVertexShaderSource, NULL);
    glCompileShader(boundingBoxVertexShader);
    
    glGetShaderiv(boundingBoxVertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(boundingBoxVertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::BOUNDING_BOX_VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    
    GLuint boundingBoxFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(boundingBoxFragmentShader, 1, &boundingBoxFragmentShaderSource, NULL);
    glCompileShader(boundingBoxFragmentShader);
    
    glGetShaderiv(boundingBoxFragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(boundingBoxFragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::BOUNDING_BOX_FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    
    boundingBoxShaderProgram = glCreateProgram();
    glAttachShader(boundingBoxShaderProgram, boundingBoxVertexShader);
    glAttachShader(boundingBoxShaderProgram, boundingBoxFragmentShader);
    glLinkProgram(boundingBoxShaderProgram);
    
    glGetProgramiv(boundingBoxShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(boundingBoxShaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::BOUNDING_BOX_PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    
    glDeleteShader(boundingBoxVertexShader);
    glDeleteShader(boundingBoxFragmentShader);

    // Compilar shader general para modelos
    GLuint modelVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(modelVertexShader, 1, &modelVertexShaderSource, NULL);
    glCompileShader(modelVertexShader);

    glGetShaderiv(modelVertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(modelVertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::MODEL_VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    GLuint modelFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(modelFragmentShader, 1, &modelFragmentShaderSource, NULL);
    glCompileShader(modelFragmentShader);

    glGetShaderiv(modelFragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(modelFragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::MODEL_FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, modelVertexShader);
    glAttachShader(shaderProgram, modelFragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::MODEL_PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(modelVertexShader);
    glDeleteShader(modelFragmentShader);
}

// Inicializa las texturas del espacio
void Space3D::initializeTextures() {
    // Carga texturas placeholder - reemplaza con tus rutas de imagen
    floorTextureID = createTextureFromFile("resources/placeholders/floor_placeholder.png");
    wallTextureID = createTextureFromFile("resources/placeholders/floor_placeholder.png");
}

// Carga una textura desde archivo
GLuint Space3D::createTextureFromFile(const char* imagePath) {
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    // Configuración de parámetros de textura
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    // Cargar imagen real
    int width, height, nrChannels;
    unsigned char *data = stbi_load(imagePath, &width, &height, &nrChannels, 0);
    
    if (data) {
        GLenum format;
        if (nrChannels == 1)
            format = GL_RED;
        else if (nrChannels == 3)
            format = GL_RGB;
        else if (nrChannels == 4)
            format = GL_RGBA;

        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        
        std::cout << "Textura cargada: " << imagePath << " (" << width << "x" << height << ")" << std::endl;
    } else {
        std::cout << "Error al cargar textura: " << imagePath << std::endl;
        // Fallback a textura gris
        unsigned char placeholderData[] = {128, 128, 128, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, placeholderData);
    }
    
    stbi_image_free(data);
    return textureID;
}

//creates the floor geometry and buffers
void Space3D::setupFloor() {
    
    float halfSizeX = 70.0f;   // 140m / 2
    float halfSizeZ = 62.5f;   // 125m / 2
    
    // Vertices con posiciones y coordenadas de textura
    floorVertices = {
        // Posiciones                    // Coordenadas de textura
        -halfSizeX, 0.0f, -halfSizeZ,    0.0f, 0.0f,
         halfSizeX, 0.0f, -halfSizeZ,    1.0f, 0.0f,
         halfSizeX, 0.0f,  halfSizeZ,    1.0f, 1.0f,
        
         halfSizeX, 0.0f,  halfSizeZ,    1.0f, 1.0f,
        -halfSizeX, 0.0f,  halfSizeZ,    0.0f, 1.0f,
        -halfSizeX, 0.0f, -halfSizeZ,    0.0f, 0.0f
    };
    
    glGenVertexArrays(1, &floorVAO);
    glGenBuffers(1, &floorVBO);
    
    glBindVertexArray(floorVAO);
    glBindBuffer(GL_ARRAY_BUFFER, floorVBO);
    glBufferData(GL_ARRAY_BUFFER, floorVertices.size() * sizeof(float), 
                 floorVertices.data(), GL_STATIC_DRAW);
    
    // Atributos de posición
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Atributos de coordenadas de textura
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

//creates the bounding box geometry and buffers
void Space3D::setupBoundingBox() {
    
    float halfSizeX = 70.0f;   // 140m / 2
    float halfSizeZ = 62.5f;   // 125m / 2
    float height = 25.0f;      // Altura de las paredes
    
    boundingBoxVertices = {
        // Pared frontal (Z = +halfSizeZ)
        -halfSizeX, 0.0f, halfSizeZ,  0.0f, 1.0f,        
         halfSizeX, 0.0f, halfSizeZ,  1.0f, 1.0f,        
         halfSizeX, height, halfSizeZ,  1.0f, 0.0f,    
         
         halfSizeX, height, halfSizeZ,  1.0f, 0.0f,    
        -halfSizeX, height, halfSizeZ,  0.0f, 0.0f,    
        -halfSizeX, 0.0f, halfSizeZ,  0.0f, 1.0f,        
        
        // Pared trasera (Z = -halfSizeZ)
         halfSizeX, 0.0f, -halfSizeZ,  0.0f, 1.0f,       
        -halfSizeX, 0.0f, -halfSizeZ,  1.0f, 1.0f,       
        -halfSizeX, height, -halfSizeZ,  1.0f, 0.0f,   
        
        -halfSizeX, height, -halfSizeZ,  1.0f, 0.0f,   
         halfSizeX, height, -halfSizeZ,  0.0f, 0.0f,   
         halfSizeX, 0.0f, -halfSizeZ,  0.0f, 1.0f,       
        
        // Pared izquierda (X = -halfSizeX)
        -halfSizeX, 0.0f, -halfSizeZ,  0.0f, 1.0f,       
        -halfSizeX, 0.0f,  halfSizeZ,  1.0f, 1.0f,       
        -halfSizeX, height,  halfSizeZ,  1.0f, 0.0f,   
        
        -halfSizeX, height,  halfSizeZ,  1.0f, 0.0f,   
        -halfSizeX, height, -halfSizeZ,  0.0f, 0.0f,   
        -halfSizeX, 0.0f, -halfSizeZ,  0.0f, 1.0f,       
        
        // Pared derecha (X = +halfSizeX)
         halfSizeX, 0.0f,  halfSizeZ,  0.0f, 1.0f,       
         halfSizeX, 0.0f, -halfSizeZ,  1.0f, 1.0f,       
         halfSizeX, height, -halfSizeZ,  1.0f, 0.0f,   
        
         halfSizeX, height, -halfSizeZ,  1.0f, 0.0f,   
         halfSizeX, height,  halfSizeZ,  0.0f, 0.0f,   
         halfSizeX, 0.0f,  halfSizeZ,  0.0f, 1.0f        
    };
    
    glGenVertexArrays(1, &boundingBoxVAO);
    glGenBuffers(1, &boundingBoxVBO);
    
    glBindVertexArray(boundingBoxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, boundingBoxVBO);
    glBufferData(GL_ARRAY_BUFFER, boundingBoxVertices.size() * sizeof(float), 
                 boundingBoxVertices.data(), GL_STATIC_DRAW);
    
    // Atributos de posición
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Atributos de coordenadas de textura
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

//renders the entire 3D space including static elements and game objects
void Space3D::Render(Camera& camera) {

    //render the static space elements
    renderFloor(camera);
    //renderBoundingBox(camera);
    DrawMeterGrid(camera);

    // Render all GameObjects in the space
    for (auto& obj : objects) {
        if (obj && obj->IsVisible()) {
            obj->Render(camera);
        }
    }

    renderSkyBox(camera);
}

//updates all game objects in the space
void Space3D::Update(float deltaTime) {
    
    // Update all GameObjects in the space
    for (auto& obj : objects) {
        if (obj) {
            obj->Update(deltaTime);
        }
    }
    
    // Remove objects that should be destroyed
    objects.erase(
        std::remove_if(objects.begin(), objects.end(),
            [](const std::unique_ptr<GameObject>& obj) {
                return obj == nullptr || obj->ShouldDestroy();
            }),
        objects.end()
    );
}

//renders the floor
void Space3D::renderFloor(Camera& camera) {
   glUseProgram(floorShaderProgram);
    
    // Activa la textura
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, floorTextureID);
    glUniform1i(glGetUniformLocation(floorShaderProgram, "textureFloor"), 0);
    
    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(16.0f/9.0f);
    
    GLint modelLoc = glGetUniformLocation(floorShaderProgram, "model");
    GLint viewLoc = glGetUniformLocation(floorShaderProgram, "view");
    GLint projectionLoc = glGetUniformLocation(floorShaderProgram, "projection");
    
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, &projection[0][0]);
    
    glBindVertexArray(floorVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

//renders the bounding box
void Space3D::renderBoundingBox(Camera& camera) {
   glUseProgram(boundingBoxShaderProgram);
    
    // Activa la textura de las paredes
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, wallTextureID);
    glUniform1i(glGetUniformLocation(boundingBoxShaderProgram, "textureWall"), 0);
    
    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(16.0f/9.0f);
    
    GLint modelLoc = glGetUniformLocation(boundingBoxShaderProgram, "model");
    GLint viewLoc = glGetUniformLocation(boundingBoxShaderProgram, "view");
    GLint projectionLoc = glGetUniformLocation(boundingBoxShaderProgram, "projection");
    
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, &projection[0][0]);
    
    glBindVertexArray(boundingBoxVAO);
    glDrawArrays(GL_TRIANGLES, 0, 24); // 4 paredes * 6 vértices cada una
    glBindVertexArray(0);
}

/*
    This method draws a grid on the floor of the 3D space.
    The grid is composed of lines every meter, creating a 1x1 meter square grid.
    This grid helps to give a better sense of 3D space to the user and can also be used for AI purposes.
*/
void Space3D::DrawMeterGrid(Camera& camera) {
    glUseProgram(gridShaderProgram);
    
    // Configurar matrices
    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(16.0f/9.0f);
    
    // Enviar matrices al shader
    int modelLoc = glGetUniformLocation(gridShaderProgram, "model");
    int viewLoc = glGetUniformLocation(gridShaderProgram, "view");
    int projLoc = glGetUniformLocation(gridShaderProgram, "projection");
    int colorLoc = glGetUniformLocation(gridShaderProgram, "lineColor");
    
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
    
    // Color gris claro para las líneas
    glUniform3f(colorLoc, 0.5f, 0.5f, 0.5f);
    
    // Dibujar las líneas
    glBindVertexArray(gridVAO);
    glDrawArrays(GL_LINES, 0, gridVertexCount);
    glBindVertexArray(0);
}

/*
    This method draws the coordinate axes (X, Y, Z) in the 3D space.
    Each axis is represented by a line of 10 meters in length.
    The X axis is colored red, the Y axis is green, and the Z axis is blue.
*/
void Space3D::DrawCoordinateAxes(Camera& camera) {
    glUseProgram(gridShaderProgram);
    
    // Vertices para los ejes principales
    float axesVertices[] = {
        // Eje X (rojo) - 10 metros
        0.0f, 0.0f, 0.0f,   10.0f, 0.0f, 0.0f,
        // Eje Y (verde) - 10 metros  
        0.0f, 0.0f, 0.0f,   0.0f, 10.0f, 0.0f,
        // Eje Z (azul) - 10 metros
        0.0f, 0.0f, 0.0f,   0.0f, 0.0f, 10.0f
    };
    
    unsigned int axesVAO, axesVBO;
    glGenVertexArrays(1, &axesVAO);
    glGenBuffers(1, &axesVBO);
    
    glBindVertexArray(axesVAO);
    glBindBuffer(GL_ARRAY_BUFFER, axesVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(axesVertices), axesVertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Configurar matrices (igual que en DrawMeterGrid)
    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), 
                                          1280.0f / 720.0f, 0.1f, 1000.0f);
    
    int modelLoc = glGetUniformLocation(gridShaderProgram, "model");
    int viewLoc = glGetUniformLocation(gridShaderProgram, "view");
    int projLoc = glGetUniformLocation(gridShaderProgram, "projection");
    int colorLoc = glGetUniformLocation(gridShaderProgram, "lineColor");
    
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
    
    glLineWidth(3.0f);
    
    // Eje X - Rojo
    glUniform3f(colorLoc, 1.0f, 0.0f, 0.0f);
    glDrawArrays(GL_LINES, 0, 2);
    
    // Eje Y - Verde
    glUniform3f(colorLoc, 0.0f, 1.0f, 0.0f);
    glDrawArrays(GL_LINES, 2, 2);
    
    // Eje Z - Azul
    glUniform3f(colorLoc, 0.0f, 0.0f, 1.0f);
    glDrawArrays(GL_LINES, 4, 2);
    
    glLineWidth(1.0f);
    glBindVertexArray(0);
    
    glDeleteVertexArrays(1, &axesVAO);
    glDeleteBuffers(1, &axesVBO);
}

/*
    This method sets up the meter grid by configuring the shader and drawing the grid lines.
    It uses the camera's view and projection matrices to ensure the grid is rendered correctly in 3D space.
*/
void Space3D::SetupMeterGrid(){
   // Shader para la grilla
    const char* gridVertexShader = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    void main() {
        gl_Position = projection * view * model * vec4(aPos, 1.0);
    }
    )";

    const char* gridFragmentShader = R"(
    #version 330 core
    out vec4 FragColor;
    uniform vec3 lineColor;
    void main() {
        FragColor = vec4(lineColor, 1.0);
    }
    )";

    // Compilar shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &gridVertexShader, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &gridFragmentShader, NULL);
    glCompileShader(fragmentShader);

    gridShaderProgram = glCreateProgram();
    glAttachShader(gridShaderProgram, vertexShader);
    glAttachShader(gridShaderProgram, fragmentShader);
    glLinkProgram(gridShaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // USAR LA VARIABLE SIZE (no hardcodear)
    std::vector<float> gridVertices;
    const float halfSizeX = 70.0f;  // 140m / 2 = 70m 
    const float halfSizeZ = 62.5f;  // 125m / 2 = 62.5m
    const float y = 0.01f;        // Pequeña elevación para evitar z-fighting
    const float step = 1.0f;      // Paso de 1 metro
    
   // Líneas paralelas a Z (cada 1 m en X)
    for (float x = -halfSizeX; x <= halfSizeX + 1e-4f; x += step) {
        gridVertices.insert(gridVertices.end(), { x, y, -halfSizeZ,  x, y,  halfSizeZ });
    }

    // Líneas paralelas a X (cada 1 m en Z)
    for (float z = -halfSizeZ; z <= halfSizeZ + 1e-4f; z += step) {
        gridVertices.insert(gridVertices.end(), { -halfSizeX, y, z,   halfSizeX, y, z });
    }


    gridVertexCount = gridVertices.size() / 3;

    glGenVertexArrays(1, &gridVAO);
    glGenBuffers(1, &gridVBO);
    
    glBindVertexArray(gridVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glBufferData(GL_ARRAY_BUFFER, gridVertices.size() * sizeof(float), 
                 gridVertices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
    
    std::cout << "Grid setup complete: " << gridVertexCount << " vertices for 140x125m area" << std::endl;
}

// Configura el quad de fondo y carga la textura
void Space3D::setupBackground() {
    // Compilar shaders de fondo
    GLuint v = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(v, 1, &backgroundVertexShaderSource, nullptr);
    glCompileShader(v);
    GLint ok = 0; glGetShaderiv(v, GL_COMPILE_STATUS, &ok);
    if(!ok){ char log[512]; glGetShaderInfoLog(v,512,nullptr,log); std::cout<<"BG VS error: "<<log<<std::endl; }

    GLuint f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(f, 1, &backgroundFragmentShaderSource, nullptr);
    glCompileShader(f);
    glGetShaderiv(f, GL_COMPILE_STATUS, &ok);
    if(!ok){ char log[512]; glGetShaderInfoLog(f,512,nullptr,log); std::cout<<"BG FS error: "<<log<<std::endl; }

    bgShaderProgram = glCreateProgram();
    glAttachShader(bgShaderProgram, v);
    glAttachShader(bgShaderProgram, f);
    glLinkProgram(bgShaderProgram);
    glGetProgramiv(bgShaderProgram, GL_LINK_STATUS, &ok);
    if(!ok){ char log[512]; glGetProgramInfoLog(bgShaderProgram,512,nullptr,log); std::cout<<"BG link error: "<<log<<std::endl; }
    glDeleteShader(v);
    glDeleteShader(f);

    // Quad a pantalla completa (NDC) con texcoords
    float quad[] = {
        //  pos      // tex
        -1.f, -1.f,  0.f, 0.f,
         1.f, -1.f,  1.f, 0.f,
         1.f,  1.f,  1.f, 1.f,

        -1.f, -1.f,  0.f, 0.f,
         1.f,  1.f,  1.f, 1.f,
        -1.f,  1.f,  0.f, 1.f
    };

    glGenVertexArrays(1, &bgVAO);
    glGenBuffers(1, &bgVBO);
    glBindVertexArray(bgVAO);
    glBindBuffer(GL_ARRAY_BUFFER, bgVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // Cargar la textura del fondo (cambia la ruta a tu imagen)
    // Coloca tu imagen en: resources/placeholders/background.png
    bgTextureID = createTextureFromFile("resources/placeholders/sky_placeholder.png");
}

// Renderiza el fondo (antes de todo lo demás)
void Space3D::renderBackground() {
    // Deshabilitar test/escritura de profundidad para no afectar la escena 3D
    GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    glUseProgram(bgShaderProgram);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, bgTextureID);
    glUniform1i(glGetUniformLocation(bgShaderProgram, "backgroundTexture"), 0);

    glBindVertexArray(bgVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    // Restaurar estado
    glDepthMask(GL_TRUE);
    if (depthTestWasEnabled) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
    if (blendWasEnabled) glEnable(GL_BLEND);
}

// Crea un cubemap a partir de 6 archivos (+X, -X, +Y, -Y, +Z, -Z)
GLuint Space3D::createCubemapTexture(const std::array<std::string, 6>& faces) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);

    stbi_set_flip_vertically_on_load(false);

    int w=0, h=0, ch=0;
    for (GLuint i = 0; i < faces.size(); ++i) {
        unsigned char* data = stbi_load(faces[i].c_str(), &w, &h, &ch, 0);
        if (!data) {
            std::cout << "Cubemap cara fallida: " << faces[i] << std::endl;
            continue;
        }
        GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    return id;
}

void Space3D::setupSkyBox() {
    // Compilar programa
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &kSkyboxVS, nullptr);
    glCompileShader(vs);
    GLint ok = GL_FALSE; glGetShaderiv(vs, GL_COMPILE_STATUS, &ok);
    if(!ok){ char log[512]; glGetShaderInfoLog(vs,512,nullptr,log); std::cout<<"SKY VS: "<<log<<std::endl; }

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &kSkyboxFS, nullptr);
    glCompileShader(fs);
    glGetShaderiv(fs, GL_COMPILE_STATUS, &ok);
    if(!ok){ char log[512]; glGetShaderInfoLog(fs,512,nullptr,log); std::cout<<"SKY FS: "<<log<<std::endl; }

    skyboxShaderProgram = glCreateProgram();
    glAttachShader(skyboxShaderProgram, vs);
    glAttachShader(skyboxShaderProgram, fs);
    glLinkProgram(skyboxShaderProgram);
    glGetProgramiv(skyboxShaderProgram, GL_LINK_STATUS, &ok);
    if(!ok){ char log[512]; glGetProgramInfoLog(skyboxShaderProgram,512,nullptr,log); std::cout<<"SKY LINK: "<<log<<std::endl; }
    glDeleteShader(vs);
    glDeleteShader(fs);

    // Geometría del cubo (8 vértices + EBO)
    const float verts[] = {
        -1,-1,-1,  1,-1,-1,  1, 1,-1, -1, 1,-1, // z-
        -1,-1, 1,  1,-1, 1,  1, 1, 1, -1, 1, 1  // z+
    };
    const unsigned short idx[] = {
        // z+
        4,5,6,  4,6,7,
        // z-
        0,2,1,  0,3,2,
        // x+
        1,2,6,  1,6,5,
        // x-
        0,7,3,  0,4,7,
        // y+
        3,7,6,  3,6,2,
        // y-
        0,1,5,  0,5,4
    };

    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glGenBuffers(1, &skyboxEBO);

    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, skyboxEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3*sizeof(float), (void*)0);
    glBindVertexArray(0);

    // Cargar las 6 caras (ajusta rutas/formatos)
    // Orden esperado: +X, -X, +Y, -Y, +Z, -Z
    skyboxTextureID = createCubemapTexture({
        "resources/skybox/sky_texture_top.png",
        "resources/skybox/sky_texture_top.png",
        "resources/skybox/sky_texture_top.png",
        "resources/skybox/sky_texture_top.png",
        "resources/skybox/sky_texture_top.png",
        "resources/skybox/sky_texture_top.png"
    });

    // Suaviza costuras si tu driver lo soporta
    // Importante: mipmaps + trilineal + seamless
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTextureID);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void Space3D::renderSkyBox(Camera& camera) {
    if (!skyboxShaderProgram || !skyboxVAO || !skyboxTextureID) return;

    glDepthFunc(GL_LEQUAL); // permite que el skybox pase cuando z == 1
    glUseProgram(skyboxShaderProgram);

    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 proj = camera.GetProjectionMatrix(16.0f/9.0f);

    GLint uView = glGetUniformLocation(skyboxShaderProgram, "uView");
    GLint uProj = glGetUniformLocation(skyboxShaderProgram, "uProj");
    glUniformMatrix4fv(uView, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(uProj, 1, GL_FALSE, glm::value_ptr(proj));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTextureID);
    glUniform1i(glGetUniformLocation(skyboxShaderProgram, "uSkyTex"), 0);

    glBindVertexArray(skyboxVAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, nullptr);
    glBindVertexArray(0);

    glDepthFunc(GL_LESS);
}

/*
    This method adds a GameObject to the space.
    It takes a unique_ptr to ensure proper memory management.
    If the object is valid (not null), it is moved into the objects vector.
    This method allows dynamic addition of objects to the 3D space during runtime.
*/
void Space3D::AddObject(std::unique_ptr<GameObject> object) {
    if (object) {
        objects.push_back(std::move(object));
    }
}

/*
    This method removes a GameObject from the space.
    It takes a raw pointer to the object to be removed.
    The method searches through the objects vector and removes the object
    that matches the provided pointer.
    This allows for dynamic removal of objects from the 3D space during runtime.
*/
void Space3D::RemoveObject(GameObject* objectToRemove) {
    if (!objectToRemove) return;
    
    objects.erase(
        std::remove_if(objects.begin(), objects.end(),
            [objectToRemove](const std::unique_ptr<GameObject>& obj) {
                return obj.get() == objectToRemove;
            }),
        objects.end()
    );
}

//general method to clear all objects from the space
void Space3D::ClearObjects() {
    objects.clear();
}

//general method to destroy and cleanup the space
void Space3D::Cleanup() {
    // Clean up static space resources
    glDeleteVertexArrays(1, &floorVAO);
    glDeleteBuffers(1, &floorVBO);
    glDeleteVertexArrays(1, &boundingBoxVAO);
    glDeleteBuffers(1, &boundingBoxVBO);
    glDeleteProgram(floorShaderProgram);
    glDeleteProgram(boundingBoxShaderProgram);
    
    // Liberar texturas
    glDeleteTextures(1, &floorTextureID);
    glDeleteTextures(1, &wallTextureID);
    
    // Liberar fondo
    if (bgVAO) glDeleteVertexArrays(1, &bgVAO);
    if (bgVBO) glDeleteBuffers(1, &bgVBO);
    if (bgShaderProgram) glDeleteProgram(bgShaderProgram);
    if (bgTextureID) glDeleteTextures(1, &bgTextureID);

    // Liberar skybox
    if (skyboxVAO) glDeleteVertexArrays(1, &skyboxVAO);
    if (skyboxVBO) glDeleteBuffers(1, &skyboxVBO);
    if (skyboxEBO) glDeleteBuffers(1, &skyboxEBO);
    if (skyboxShaderProgram) glDeleteProgram(skyboxShaderProgram);
    if (skyboxTextureID) glDeleteTextures(1, &skyboxTextureID);

    // Clear all GameObjects
    ClearObjects();
}