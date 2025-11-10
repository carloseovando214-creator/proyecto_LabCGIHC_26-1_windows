
#include <glew.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

#include "wall.h"

// Si ya tienes stb_image en otro TU con IMPLEMENTATION, solo incluye el header:
#include <stb_image.h>

static const char* kWallVS = R"(
#version 330 core
layout (location=0) in vec3 aPos;
layout (location=1) in vec2 aUV;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec2 vUV;
void main(){
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vUV = aUV;
}
)";

static const char* kWallFS = R"(
#version 330 core
in vec2 vUV;
// Necesitas más entradas (normal, posición) para el PBR completo
// in vec3 vNormal; 
// in vec3 vPos;

out vec4 FragColor;

// NUEVOS UNIFORMS:
uniform sampler2D albedoMap; 
uniform sampler2D normalMap;
uniform sampler2D roughnessMap;

// Variables para una luz direccional simple (ejemplo)
uniform vec3 lightDir;
uniform vec3 camPos;

void main(){
    // 1. Obtener los valores de los mapas
    vec3 albedo = texture(albedoMap, vUV).rgb;
    vec3 normal = texture(normalMap, vUV).rgb;
    float roughness = texture(roughnessMap, vUV).r; 

    // *********
    // Aquí iría el cálculo de la iluminación PBR (Cook-Torrance BRDF)
    // Usando: albedo, normal (transformada), roughness y las posiciones/vectores de luz/cámara
    // *********
    
    // Ejemplo MÍNIMO y NO PBR para ver la textura Normal funcionando:
    // (Simplemente colorea basado en la normal para debug)
    vec3 normal_tangent = normal * 2.0 - 1.0; // Descomprimir la normal
    
    // Reemplaza con un cálculo de iluminación real:
    // float light = max(dot(normalize(vNormal), lightDir), 0.1); 
    // FragColor = vec4(albedo * light, 1.0); 

    // Sustituto temporal: solo Albedo para debug.
    FragColor = vec4(albedo, 1.0); 
}
)";

glm::vec3 Wall::GetPosition() const {
    return glm::vec3(model[3]); // Extrae la posición de la matriz de modelo
}

void Wall::SetPosition(glm::vec3 position) {
    model[3] = glm::vec4(position, 1.0f); // Establece la posición en la matriz de modelo
}

static GLuint compileShader(GLenum type, const char* src){
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok=0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if(!ok){ char log[512]; glGetShaderInfoLog(s,512,nullptr,log); std::cout<<"Wall shader error: "<<log<<std::endl; }
    return s;
}

static GLuint linkProgram(GLuint vs, GLuint fs){
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok=0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if(!ok){ char log[512]; glGetProgramInfoLog(p,512,nullptr,log); std::cout<<"Wall program link error: "<<log<<std::endl; }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return p;
}

Wall::Wall() {
    // Shaders
    GLuint vs = compileShader(GL_VERTEX_SHADER, kWallVS);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kWallFS);
    program = linkProgram(vs, fs);

    // GL objects
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

Wall::Wall(const std::string& texturePath) {
    // Shaders
    GLuint vs = compileShader(GL_VERTEX_SHADER, kWallVS);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kWallFS);
    program = linkProgram(vs, fs);

    // GL objects
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    this->LoadTexture(texturePath);
}

Wall::Wall(
    const std::string& textureDir,
    const std::string& texturePrefix,
    const glm::vec3& position,
    float lengthMeters,
    float heightMeters,
    float thicknessMeters,
    float yawDegrees
) {
    // Shaders
    GLuint vs = compileShader(GL_VERTEX_SHADER, kWallVS);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kWallFS);
    program = linkProgram(vs, fs);

    // GL objects
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    this->LoadPBRTextures(textureDir, texturePrefix);

    //geometria centada en el origen, eje X positivo
    float halflen = lengthMeters * 0.5f;
    AddSegment(
        glm::vec3(-halflen, 0.0f, 0.0f),
        glm::vec3(halflen, 0.0f, 0.0f),
        heightMeters,
        thicknessMeters
    );

    // Model = T(position) * R_y(yaw)
    glm::mat4 m(1.0f);
    m = glm::translate(m, position);
    m = glm::rotate(m, glm::radians(yawDegrees), glm::vec3(0,1,0));
    model = m;
}

Wall::~Wall(){
    if (vao) glDeleteVertexArrays(1, &vao);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (program) glDeleteProgram(program);
    if (textureID) {
        // Si la textura es compartida, no la borres aquí. Ajusta según tu gestión de recursos.
        // glDeleteTextures(1, &textureID);
    }
}

void Wall::SetUVTiling(float uPM, float vPM){
    uPerMeter = uPM;
    vPerMeter = vPM;
}

bool Wall::LoadTexture(std::string texturePath){
    GLuint tex=0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int w,h,ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(texturePath.c_str(), &w,&h,&ch, 0);
    if(!data){
        std::cout << "InteriorWalls: no se pudo cargar textura: " << texturePath << std::endl;
        glBindTexture(GL_TEXTURE_2D, 0);
        return false;
    }
    GLenum fmt = (ch==4)?GL_RGBA:GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, fmt, w,h, 0, fmt, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(data);
    glBindTexture(GL_TEXTURE_2D, 0);

    GameObject::textureID = tex;
    return true;
}

void Wall::SetTexture(GLuint texId){
    GameObject::textureID = texId;
}

void Wall::AddSegment(const glm::vec3& a, const glm::vec3& b, float heightMeters, float thicknessMeters){
   if (heightMeters <= 0.f || thicknessMeters <= 0.f) return;

    // Direcciones en XZ
    glm::vec2 A(a.x, a.z);
    glm::vec2 B(b.x, b.z);
    glm::vec2 dir = B - A;
    float len = glm::length(dir);
    if (len <= 1e-5f) return;
    glm::vec2 nDir = dir / len;
    glm::vec2 perp = glm::normalize(glm::vec2(-nDir.y, nDir.x)) * (thicknessMeters * 0.5f);

    // Esquinas inferiores (XZ) y superiores
    glm::vec3 A_L(a.x + perp.x, 0.f, a.z + perp.y);
    glm::vec3 A_R(a.x - perp.x, 0.f, a.z - perp.y);
    glm::vec3 B_L(b.x + perp.x, 0.f, b.z + perp.y);
    glm::vec3 B_R(b.x - perp.x, 0.f, b.z - perp.y);

    glm::vec3 A_L_T = A_L; A_L_T.y = heightMeters;
    glm::vec3 A_R_T = A_R; A_R_T.y = heightMeters;
    glm::vec3 B_L_T = B_L; B_L_T.y = heightMeters;
    glm::vec3 B_R_T = B_R; B_R_T.y = heightMeters;

    auto push = [&](const glm::vec3& p, float u, float v){
        vertices.insert(vertices.end(), { p.x, p.y, p.z, u, v });
    };

    float uLen = len * uPerMeter;
    float vLen = heightMeters * vPerMeter;
    float uThk = thicknessMeters * uPerMeter;

    // Cara 1 (lado +perp): A_L -> B_L -> B_L_T / A_L -> B_L_T -> A_L_T
    push(A_L, 0.f,   0.f);  push(B_L, uLen, 0.f);  push(B_L_T, uLen, vLen);
    push(A_L, 0.f,   0.f);  push(B_L_T, uLen, vLen);  push(A_L_T, 0.f, vLen);

    // Cara 2 (lado -perp): A_R -> B_R -> B_R_T / A_R -> B_R_T -> A_R_T
    push(A_R, 0.f,   0.f);  push(B_R, uLen, 0.f);  push(B_R_T, uLen, vLen);
    push(A_R, 0.f,   0.f);  push(B_R_T, uLen, vLen);  push(A_R_T, 0.f, vLen);

    // Tapas delgadas (grosor): A_L->A_R y B_R->B_L
    // Tapa A (u = grosor)
    push(A_L, 0.f,   0.f);  push(A_R, uThk, 0.f);  push(A_R_T, uThk, vLen);
    push(A_L, 0.f,   0.f);  push(A_R_T, uThk, vLen);  push(A_L_T, 0.f, vLen);

    // Tapa B
    push(B_R, 0.f,   0.f);  push(B_L, uThk, 0.f);  push(B_L_T, uThk, vLen);
    push(B_R, 0.f,   0.f);  push(B_L_T, uThk, vLen);  push(B_R_T, 0.f, vLen);

    // parte superior e inferior (top & bottom) ---
    // Top face (superior): A_L_T -> B_L_T -> B_R_T / A_L_T -> B_R_T -> A_R_T
    // UV: U a lo largo de la longitud (uLen), V a lo ancho del grosor (uThk)
    push(A_L_T, 0.f,     0.f);    push(B_L_T, uLen,  0.f);    push(B_R_T, uLen,  uThk);
    push(A_L_T, 0.f,     0.f);    push(B_R_T, uLen,  uThk);    push(A_R_T, 0.f,   uThk);

    // Bottom face (inferior): A_R -> B_R -> B_L / A_R -> B_L -> A_L
    // UV similar al top para consistencia
    push(A_R,    0.f,    0.f);    push(B_R,    uLen,  0.f);    push(B_L,    uLen,  uThk);
    push(A_R,    0.f,    0.f);    push(B_L,    uLen,  uThk);    push(A_L,    0.f,   uThk);

    vertexCount = vertices.size() / 5;
    dirty = true;
}

void Wall::upload(){
    if (!dirty) return;
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size()*sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    dirty = false;
}

void Wall::Update(float){
    // No-op por ahora
}

void Wall::Render(Camera& camera){
    
    if (vertexCount == 0 || program == 0) return;

    if (dirty) upload();

    glUseProgram(program);

    // 1. ALBEDO (Color Base) -> Unidad 0
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, GameObject::textureID); // Asumiendo que textureID ahora es el Albedo
    glUniform1i(glGetUniformLocation(program, "albedoMap"), 0);

    // 2. NORMAL -> Unidad 1
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, GameObject::normalID);
    glUniform1i(glGetUniformLocation(program, "normalMap"), 1);

    // 3. ROUGHNESS -> Unidad 2
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, GameObject::roughnessID);
    glUniform1i(glGetUniformLocation(program, "roughnessMap"), 2);

    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 proj = camera.GetProjectionMatrix(16.0f/9.0f);

    GLint uModel = glGetUniformLocation(program, "model");
    GLint uView  = glGetUniformLocation(program, "view");
    GLint uProj  = glGetUniformLocation(program, "projection");
    glUniformMatrix4fv(uModel, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(uView,  1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(uProj,  1, GL_FALSE, glm::value_ptr(proj));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, GameObject::textureID);
    glUniform1i(glGetUniformLocation(program, "textureWall"), 0);

    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertexCount));
    glBindVertexArray(0);
}

void Wall::Clear(){
    vertices.clear();
    vertexCount = 0;
    dirty = true;
}

bool Wall::LoadPBRTextures(const std::string& baseDir, const std::string& baseName) {
    return GameObject::LoadPBRTextures(baseDir, baseName);
}