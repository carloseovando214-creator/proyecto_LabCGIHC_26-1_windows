
#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "../../../../utils/gameObject/gameObject.h"
#include "../../../../camera/camera.h"

class Wall : public GameObject {
public:

    //constructores
    Wall();
    Wall( const std::string& texturePath );
    Wall(
        const std::string& textureDir,
        const std::string& texturePrefix,
        const glm::vec3& position,
        float lengthMeters,
        float heightMeters,
        float thicknessMeters,
        float yawDegrees = 0.0f
    );
    
    //destructor
    ~Wall();

    // No copy (GL handles must not be bit-copied). Allow moves.
    Wall(const Wall&) = delete;
    Wall& operator=(const Wall&) = delete;
    Wall(Wall&&) noexcept = default;
    Wall& operator=(Wall&&) noexcept = default;

    // Agrega un segmento de muro entre a y b (en plano XZ), con altura y grosor (en metros)
    void AddSegment(const glm::vec3& a, const glm::vec3& b, float heightMeters, float thicknessMeters = 0.2f);

    // Opcional: tiling UV: número de repeticiones por metro (U: horizontal, V: vertical)
    void SetUVTiling(float uPerMeter, float vPerMeter);

    // Textura (usa esta o llama a LoadTexture)
    void SetTexture(GLuint textureId);
    bool LoadTexture(std::string texturePath);

    // GameObject
    void Update(float dt);
    void Render(Camera& camera);
    bool IsVisible() { return visible; }
    bool ShouldDestroy() { return destroyFlag; }

    // Transform manual (si tu GameObject ya tiene transform, puedes ignorar esto)
    void SetModelMatrix(const glm::mat4& m) { model = m; }

    // Limpia todos los segmentos
    void Clear();

    //carga de mapas pbr
    bool LoadPBRTextures(const std::string& baseDir, const std::string& baseName);

    glm::vec3 GetPosition() const override;
    void SetPosition(glm::vec3 position) override;
    bool IsVisible() const override { return visible; }
    bool ShouldDestroy() const override { return destroyFlag; }
    
    // Asegúrate de tener estos métodos override
    glm::vec3 GetScale() const override { return glm::vec3(1.0f); }
    void SetScale(glm::vec3 scale) override { /* implementación */ }
    void Render(Camera& camera, GLuint shaderProgram) override {}

private:
    void ensureGL();
    void upload();

    // Geometría acumulada: pos(3) + uv(2)
    std::vector<float> vertices;
    size_t vertexCount = 0;

    // GL
    GLuint vao = 0, vbo = 0;
    GLuint program = 0;
    GLuint textureID = 0;

    // Estado
    glm::mat4 model = glm::mat4(1.0f);
    bool visible = true;
    bool destroyFlag = false;
    bool dirty = false;

    // UV tiling
    float uPerMeter = 1.0f;
    float vPerMeter = 1.0f;
};