#include <string>
#include <vector>
#include <unordered_map>

#include <glew.h>
#include <glm/glm.hpp>

#include <assimp/scene.h>
#include <assimp/Importer.hpp>

#include "../src_code/camera/camera.h"

class AnimatedModel {
public:
    
    AnimatedModel();
    AnimatedModel(
        const std::string& modelPath,
        const glm::vec3& position,
        const glm::vec3& rotation,
        const glm::vec3& scale
    );

    ~AnimatedModel();

    bool LoadFromFile(const std::string& path); // carga mesh + bones + animaciones
    void UpdateAnimation(float timeSeconds);    // actualizar huesos según tiempo
    void Draw(Camera& camera, const glm::mat4& model);
    GLuint CreateGLTextureFromPixels(unsigned char* data, int width, int height, int channels);

    void SetPosition(const glm::vec3& position);
    void SetRotation(const glm::vec3& rotation);
    void SetScale(const glm::vec3& scale);

private:

    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 rotation = glm::vec3(0.0f); // en grados
    glm::vec3 scale = glm::vec3(1.0f);

    struct Vertex {
        glm::vec3 Position;
        glm::vec3 Normal;
        glm::vec2 TexCoords;
        int BoneIDs[4];
        float Weights[4];
        Vertex() {
            for (int i = 0; i < 4; ++i) { BoneIDs[i] = 0; Weights[i] = 0.0f; }
        }
    };

    struct BoneInfo {
        glm::mat4 OffsetMatrix;
        glm::mat4 FinalTransformation;
    };

     // Submesh info: índice inicial en el EBO, número de índices y material index
    struct SubMesh { 
        unsigned int indexStart; 
        unsigned int indexCount; 
        unsigned int materialIndex;
    };

    std::vector<SubMesh> subMeshes;

    // OpenGL
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint EBO = 0;
    GLuint shaderProgram = 0;

    // Assimp
    const aiScene* scene = nullptr;
    class Assimp::Importer* importer = nullptr;

    // CPU-side mesh
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    //almacenamineto de texturas
    std::vector<GLuint> materialTextures;
    std::string directory;

    // Bones / animation
    std::unordered_map<std::string, unsigned int> boneMapping; // name -> index
    std::vector<BoneInfo> boneInfo;
    unsigned int numBones = 0;

    // Animation timing
    float ticksPerSecond = 25.0f;
    float animationDuration = 0.0f;
    glm::mat4 globalInverseTransform = glm::mat4(1.0f);

    // Helpers
    void SetupMesh();
    void ReadBones(const aiMesh* mesh);
    void AddBoneData(unsigned int vertexID, const std::string& boneName, float weight);

    // Animation helpers
    void ReadNodeHeirarchy(float animationTime, const aiNode* node, const glm::mat4& parentTransform);
    const aiNodeAnim* FindNodeAnim(const aiAnimation* animation, const std::string& nodeName);
    void CalcInterpolatedScaling(aiVector3D& out, float animationTime, const aiNodeAnim* nodeAnim);
    void CalcInterpolatedPosition(aiVector3D& out, float animationTime, const aiNodeAnim* nodeAnim);
    void CalcInterpolatedRotation(aiQuaternion& out, float animationTime, const aiNodeAnim* nodeAnim);
    glm::mat4 AiToGlm(const aiMatrix4x4& m);
    glm::mat4 AiToGlm(const aiMatrix3x3& m);
};