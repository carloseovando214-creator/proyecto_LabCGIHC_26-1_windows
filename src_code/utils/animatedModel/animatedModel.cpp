
#include "animatedModel.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <cstring>
#include <stb_image.h>

#include <glfw3.h>

#include "../src_code/camera/camera.h"

#define MAX_BONES 100
#define STB_IMAGE_IMPLEMENTATION

// Simple shader sources (vertex skinning + basic fragment)
static const char* skinnedVertexSrc = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTex;
layout(location = 3) in ivec4 aBoneIDs;
layout(location = 4) in vec4 aWeights;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 u_Bones[100];

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

void main()
{
    mat4 skinMat = aWeights.x * u_Bones[aBoneIDs.x]
                 + aWeights.y * u_Bones[aBoneIDs.y]
                 + aWeights.z * u_Bones[aBoneIDs.z]
                 + aWeights.w * u_Bones[aBoneIDs.w];

    vec4 skinnedPos = skinMat * vec4(aPos, 1.0);
    vec4 skinnedNormal = skinMat * vec4(aNormal, 0.0);

    FragPos = vec3(model * skinnedPos);
    Normal = mat3(transpose(inverse(model))) * normalize(skinnedNormal.xyz);
    TexCoord = aTex;

    gl_Position = projection * view * model * skinnedPos;
}
)";

static const char* skinnedFragmentSrc = R"(
    #version 330 core
    
    out vec4 FragColor;
    in vec3 FragPos;
    in vec3 Normal;
    in vec2 TexCoord;
    
    uniform vec3 objectColor;
    uniform sampler2D diffuseTex;
    uniform bool u_hasDiffuse;

    void main() {

        vec3 baseColor = objectColor;
        if (u_hasDiffuse) {
            baseColor = texture(diffuseTex, TexCoord).rgb;
        }

        vec3 light = vec3(0.6,0.6,0.6);
        vec3 ambient = 0.3 * baseColor;
        vec3 norm = normalize(Normal);
        float diff = max(dot(norm, normalize(-light)), 0.0);
        vec3 diffuse = diff * baseColor;
        FragColor = vec4(ambient + diffuse, 1.0);
    }
)";

// Utilities
static GLuint CompileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[1024];
        glGetShaderInfoLog(s, 1024, NULL, buf);
        std::cerr << "Shader compile error: " << buf << std::endl;
    }
    return s;
}

void AnimatedModel::SetPosition(const glm::vec3& position){
    this->position = position;  
}

void AnimatedModel::SetRotation(const glm::vec3& rotation){
    this->rotation = rotation;
}

void AnimatedModel::SetScale(const glm::vec3& scale){
    this->scale = scale;
}

AnimatedModel::AnimatedModel() {
    // compile shader
    GLuint vs = CompileShader(GL_VERTEX_SHADER, skinnedVertexSrc);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, skinnedFragmentSrc);
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vs);
    glAttachShader(shaderProgram, fs);
    glLinkProgram(shaderProgram);
    glDeleteShader(vs);
    glDeleteShader(fs);

    importer = new Assimp::Importer();
}

AnimatedModel::AnimatedModel(
    const std::string& modelPath,
    const glm::vec3& position,
    const glm::vec3& rotation,
    const glm::vec3& scale
) {
    // compile shader
    GLuint vs = CompileShader(GL_VERTEX_SHADER, skinnedVertexSrc);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, skinnedFragmentSrc);
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vs);
    glAttachShader(shaderProgram, fs);
    glLinkProgram(shaderProgram);
    glDeleteShader(vs);
    glDeleteShader(fs);

    importer = new Assimp::Importer();

    LoadFromFile(modelPath);

    SetPosition(position);
    SetRotation(rotation);
    SetScale(scale);
}

AnimatedModel::~AnimatedModel() {
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (EBO) glDeleteBuffers(1, &EBO);
    if (shaderProgram) glDeleteProgram(shaderProgram);
    delete importer;
}

glm::mat4 AnimatedModel::AiToGlm(const aiMatrix4x4& m) {
    glm::mat4 out;
    out[0][0] = (float)m.a1; out[1][0] = (float)m.a2; out[2][0] = (float)m.a3; out[3][0] = (float)m.a4;
    out[0][1] = (float)m.b1; out[1][1] = (float)m.b2; out[2][1] = (float)m.b3; out[3][1] = (float)m.b4;
    out[0][2] = (float)m.c1; out[1][2] = (float)m.c2; out[2][2] = (float)m.c3; out[3][2] = (float)m.c4;
    out[0][3] = (float)m.d1; out[1][3] = (float)m.d2; out[2][3] = (float)m.d3; out[3][3] = (float)m.d4;
    return out;
}

glm::mat4 AnimatedModel::AiToGlm(const aiMatrix3x3& m) {
    glm::mat4 out(1.0f);
    out[0][0] = m.a1; out[1][0] = m.a2; out[2][0] = m.a3;
    out[0][1] = m.b1; out[1][1] = m.b2; out[2][1] = m.b3;
    out[0][2] = m.c1; out[1][2] = m.c2; out[2][2] = m.c3;
    return out;
}

// helpers de carga de textura
GLuint AnimatedModel::CreateGLTextureFromPixels(unsigned char* data, int width, int height, int channels) {
    if (!data) return 0;
    GLenum format = GL_RGB;
    if (channels == 1) format = GL_RED;
    else if (channels == 3) format = GL_RGB;
    else if (channels == 4) format = GL_RGBA;

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    // ensure correct row alignment for arbitrary widths
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

bool AnimatedModel::LoadFromFile(const std::string& path) {
    
    
    unsigned int flags =
        aiProcess_Triangulate |
        aiProcess_GenSmoothNormals |
        //aiProcess_FlipUVs |  // Prueba comentando esta línea si las texturas siguen mal mapeadas
        aiProcess_LimitBoneWeights |
        aiProcess_JoinIdenticalVertices;

    scene = importer->ReadFile(path, flags);
    if (!scene) {
        std::cerr << "Assimp load failure: " << importer->GetErrorString() << std::endl;
        return false;
    }

    // guardar directorio para rutas relativas de texturas
    size_t pos = path.find_last_of("/\\");
    directory = (pos == std::string::npos) ? std::string(".") : path.substr(0, pos);

    globalInverseTransform = glm::inverse(AiToGlm(scene->mRootNode->mTransformation));

    vertices.clear();
    indices.clear();
    subMeshes.clear();
    boneMapping.clear();
    boneInfo.clear();
    numBones = 0;

    for (unsigned m = 0; m < scene->mNumMeshes; ++m) {
        const aiMesh* mesh = scene->mMeshes[m];

        unsigned int baseVertex = (unsigned int)vertices.size();
        unsigned int indexStart = (unsigned int)indices.size(); // start index in global indices

        // Agrega debug para UVs
        if (!mesh->HasTextureCoords(0)) {
            std::cout << "Warning: Mesh " << m << " has no texture coordinates (UVs). Texture won't map properly." << std::endl;
        }

        // copy vertices
        for (unsigned i = 0; i < mesh->mNumVertices; ++i) {
            Vertex v;
            v.Position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
            if (mesh->HasNormals()) v.Normal = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
            if (mesh->HasTextureCoords(0)) v.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            vertices.push_back(v);
        }

        // copy indices
        unsigned int addedIndices = 0;
        for (unsigned f = 0; f < mesh->mNumFaces; ++f) {
            const aiFace& face = mesh->mFaces[f];
            for (unsigned k = 0; k < face.mNumIndices; ++k) {
                indices.push_back(baseVertex + face.mIndices[k]);
                ++addedIndices;
            }
        }

        // bones (existente)...
        if (mesh->HasBones()) {
            for (unsigned b = 0; b < mesh->mNumBones; ++b) {
                aiBone* bone = mesh->mBones[b];
                std::string boneName(bone->mName.C_Str());
                unsigned int boneIndex = 0;
                if (boneMapping.find(boneName) == boneMapping.end()) {
                    boneIndex = numBones++;
                    BoneInfo bi; bi.OffsetMatrix = AiToGlm(bone->mOffsetMatrix); bi.FinalTransformation = glm::mat4(1.0f);
                    boneInfo.push_back(bi);
                    boneMapping[boneName] = boneIndex;
                } else boneIndex = boneMapping[boneName];

                for (unsigned w = 0; w < bone->mNumWeights; ++w) {
                    unsigned int vertexID = baseVertex + bone->mWeights[w].mVertexId;
                    float weight = bone->mWeights[w].mWeight;
                    AddBoneData(vertexID, boneName, weight);
                }
            }
        }

        // push submesh record (material index por mesh)
        unsigned int matIndex = mesh->mMaterialIndex;
        SubMesh sm;
        sm.indexStart = indexStart;
        sm.indexCount = addedIndices;
        sm.materialIndex = matIndex;
        subMeshes.push_back(sm);
    }
    // cap bones
    if (numBones > MAX_BONES) {
        std::cerr << "Warning: mesh uses " << numBones << " bones, exceeds MAX_BONES (" << MAX_BONES << "). Some bones will be ignored." << std::endl;
        numBones = MAX_BONES;
    }

    // create OpenGL buffers
    SetupMesh();

   // cargar texturas por material
    materialTextures.clear();
    materialTextures.resize(scene->mNumMaterials, 0);

    for (unsigned m = 0; m < scene->mNumMaterials; ++m) {
        aiMaterial* material = scene->mMaterials[m];
        aiString texPath;
        if (material->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
            std::string texStr = texPath.C_Str();
            GLuint texID = 0;

            if (!texStr.empty() && texStr[0] == '*') {
                // textura embebida
            } else {
                // ruta externa relativa o absoluta
                std::string fullpath = texStr;
                if (texStr.find(":") == std::string::npos && texStr.find("/") == std::string::npos && texStr.find("\\") == std::string::npos) {
                    // hay casos en que Assimp devuelve solo el nombre relativo
                    fullpath = directory + "/" + texStr;
                } else if (texStr[0] != '/' && texStr[1] != ':') {
                    // ruta relativa
                    fullpath = directory + "/" + texStr;
                }
                // Fuerza volteo vertical para texturas externas (corrige inversión de stb_image)
                int w,h,channels;
                unsigned char* data = stbi_load(fullpath.c_str(), &w, &h, &channels, 0);
                if (data) {
                    texID = CreateGLTextureFromPixels(data, w, h, channels);
                    stbi_image_free(data);
                    std::cout << "Loaded external texture: " << fullpath << " (" << w << "x" << h << ")" << std::endl;
                } else {
                    std::cerr << "Failed to load texture file: " << fullpath << " (assimp returned: " << texStr << ")" << std::endl;
                }
            }

            materialTextures[m] = texID;
        } else {
            materialTextures[m] = 0; // no texture
        }
    }

    // animation info
    if (scene->mNumAnimations > 0) {
        aiAnimation* anim = scene->mAnimations[0];
        animationDuration = (float)anim->mDuration;
        ticksPerSecond = (float)((anim->mTicksPerSecond != 0.0) ? anim->mTicksPerSecond : 25.0f);
    }

     // debug
    std::cout << "Loaded model: materials=" << scene->mNumMaterials
              << " textures_loaded=" << std::count_if(materialTextures.begin(), materialTextures.end(), [](GLuint t){ return t != 0; })
              << " animations=" << scene->mNumAnimations << " bones=" << boneMapping.size() << std::endl;

    return true;
}

void AnimatedModel::AddBoneData(unsigned int vertexID, const std::string& boneName, float weight) {
    unsigned int boneIndex = boneMapping[boneName];
    Vertex& v = vertices[vertexID];
    for (int i = 0; i < 4; ++i) {
        if (v.Weights[i] == 0.0f) {
            v.BoneIDs[i] = (int)boneIndex;
            v.Weights[i] = weight;
            return;
        }
    }
    // if we reach here, more than 4 bone influences -> ignore smallest (simple solution)
    // find smallest weight slot
    int minIdx = 0;
    for (int i = 1; i < 4; ++i) {
        if (v.Weights[i] < v.Weights[minIdx]) minIdx = i;
    }
    if (weight > v.Weights[minIdx]) {
        v.BoneIDs[minIdx] = (int)boneIndex;
        v.Weights[minIdx] = weight;
    }
}

void AnimatedModel::SetupMesh() {
    if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
    if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
    if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // attributes
    // 0 pos
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
    // 1 normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
    // 2 texcoord
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
    // 3 bone ids (integer)
    glEnableVertexAttribArray(3);
    glVertexAttribIPointer(3, 4, GL_INT, sizeof(Vertex), (void*)offsetof(Vertex, BoneIDs));
    // 4 weights
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Weights));

    glBindVertexArray(0);
}

void AnimatedModel::UpdateAnimation(float timeSeconds) {
    if (!scene || scene->mNumAnimations == 0) return;
    float ticks = timeSeconds * ticksPerSecond;
    float animationTime = fmod(ticks, animationDuration);

    ReadNodeHeirarchy(animationTime, scene->mRootNode, glm::mat4(1.0f));

    // after ReadNodeHeirarchy, boneInfo[].FinalTransformation should be updated
}

const aiNodeAnim* AnimatedModel::FindNodeAnim(const aiAnimation* animation, const std::string& nodeName) {
    for (unsigned i = 0; i < animation->mNumChannels; ++i) {
        if (std::string(animation->mChannels[i]->mNodeName.C_Str()) == nodeName)
            return animation->mChannels[i];
    }
    return nullptr;
}

void AnimatedModel::CalcInterpolatedScaling(aiVector3D& out, float animationTime, const aiNodeAnim* nodeAnim) {
    if (nodeAnim->mNumScalingKeys == 1) {
        out = nodeAnim->mScalingKeys[0].mValue;
        return;
    }
    unsigned int index = 0;
    for (unsigned i = 0; i < nodeAnim->mNumScalingKeys - 1; ++i) {
        if (animationTime < (float)nodeAnim->mScalingKeys[i + 1].mTime) {
            index = i;
            break;
        }
    }
    unsigned int nextIndex = index + 1;
    float deltaTime = (float)(nodeAnim->mScalingKeys[nextIndex].mTime - nodeAnim->mScalingKeys[index].mTime);
    float factor = (animationTime - (float)nodeAnim->mScalingKeys[index].mTime) / deltaTime;
    const aiVector3D& start = nodeAnim->mScalingKeys[index].mValue;
    const aiVector3D& end = nodeAnim->mScalingKeys[nextIndex].mValue;
    out = start + factor * (end - start);
}

void AnimatedModel::CalcInterpolatedPosition(aiVector3D& out, float animationTime, const aiNodeAnim* nodeAnim) {
    if (nodeAnim->mNumPositionKeys == 1) {
        out = nodeAnim->mPositionKeys[0].mValue;
        return;
    }
    unsigned int index = 0;
    for (unsigned i = 0; i < nodeAnim->mNumPositionKeys - 1; ++i) {
        if (animationTime < (float)nodeAnim->mPositionKeys[i + 1].mTime) {
            index = i;
            break;
        }
    }
    unsigned int nextIndex = index + 1;
    float deltaTime = (float)(nodeAnim->mPositionKeys[nextIndex].mTime - nodeAnim->mPositionKeys[index].mTime);
    float factor = (animationTime - (float)nodeAnim->mPositionKeys[index].mTime) / deltaTime;
    const aiVector3D& start = nodeAnim->mPositionKeys[index].mValue;
    const aiVector3D& end = nodeAnim->mPositionKeys[nextIndex].mValue;
    out = start + factor * (end - start);
}

void AnimatedModel::CalcInterpolatedRotation(aiQuaternion& out, float animationTime, const aiNodeAnim* nodeAnim) {
    if (nodeAnim->mNumRotationKeys == 1) {
        out = nodeAnim->mRotationKeys[0].mValue;
        return;
    }
    unsigned int index = 0;
    for (unsigned i = 0; i < nodeAnim->mNumRotationKeys - 1; ++i) {
        if (animationTime < (float)nodeAnim->mRotationKeys[i + 1].mTime) {
            index = i;
            break;
        }
    }
    unsigned int nextIndex = index + 1;
    const aiQuaternion& startQuat = nodeAnim->mRotationKeys[index].mValue;
    const aiQuaternion& endQuat = nodeAnim->mRotationKeys[nextIndex].mValue;
    float deltaTime = (float)(nodeAnim->mRotationKeys[nextIndex].mTime - nodeAnim->mRotationKeys[index].mTime);
    float factor = (animationTime - (float)nodeAnim->mRotationKeys[index].mTime) / deltaTime;
    aiQuaternion::Interpolate(out, startQuat, endQuat, factor);
    out = out.Normalize();
}

void AnimatedModel::ReadNodeHeirarchy(float animationTime, const aiNode* node, const glm::mat4& parentTransform) {
    std::string nodeName(node->mName.C_Str());
    glm::mat4 nodeTransform = AiToGlm(node->mTransformation);

    const aiAnimation* animation = scene->mAnimations[0];
    const aiNodeAnim* nodeAnim = FindNodeAnim(animation, nodeName);
    if (nodeAnim) {
        // interpolate scaling, rotation, position
        aiVector3D scaling;
        aiVector3D position;
        aiQuaternion rotation;
        CalcInterpolatedScaling(scaling, animationTime, nodeAnim);
        CalcInterpolatedPosition(position, animationTime, nodeAnim);
        CalcInterpolatedRotation(rotation, animationTime, nodeAnim);

        glm::mat4 T = glm::translate(glm::mat4(1.0f), glm::vec3(position.x, position.y, position.z));
        glm::quat q(rotation.w, rotation.x, rotation.y, rotation.z);
        glm::mat4 R = glm::mat4_cast(q);
        glm::mat4 S = glm::scale(glm::mat4(1.0f), glm::vec3(scaling.x, scaling.y, scaling.z));
        nodeTransform = T * R * S;
    }

    glm::mat4 globalTransform = parentTransform * nodeTransform;

    if (boneMapping.find(nodeName) != boneMapping.end()) {
        unsigned int boneIndex = boneMapping[nodeName];
        boneInfo[boneIndex].FinalTransformation = globalInverseTransform * globalTransform * boneInfo[boneIndex].OffsetMatrix;
    }

    for (unsigned i = 0; i < node->mNumChildren; ++i) {
        ReadNodeHeirarchy(animationTime, node->mChildren[i], globalTransform);
    }
}

void AnimatedModel::Draw(Camera& camera, const glm::mat4& model) {
    
    if (!scene) return;

     // Guardar estado GL que vamos a tocar
    GLint prevVAO = 0, prevProgram = 0, prevArrayBuffer = 0, prevElementArrayBuffer = 0, prevActiveTex = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVAO);
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProgram);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevArrayBuffer);
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &prevElementArrayBuffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActiveTex);

    // Actualizar animación (usar tiempo global)
    UpdateAnimation((float)glfwGetTime()); // si da error, añade #include <GLFW/glfw3.h> arriba

    // Computa la matriz modelo local basada en position, rotation, scale
    glm::mat4 localModel = glm::translate(glm::mat4(1.0f), position);
    localModel = glm::rotate(localModel, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    localModel = glm::rotate(localModel, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    localModel = glm::rotate(localModel, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    localModel = glm::scale(localModel, scale);

    glm::mat4 finalModel = model * localModel;

    // Calcular view/projection desde la cámara
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(16.0f/9.0f);

    // Bind shader y VAO propios
    glUseProgram(shaderProgram);
    glBindVertexArray(VAO);

     GLint locModel = glGetUniformLocation(shaderProgram, "model");
    GLint locView  = glGetUniformLocation(shaderProgram, "view");
    GLint locProj  = glGetUniformLocation(shaderProgram, "projection");
    if (locModel >= 0) glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(finalModel));
    if (locView  >= 0) glUniformMatrix4fv(locView,  1, GL_FALSE, glm::value_ptr(view));
    if (locProj  >= 0) glUniformMatrix4fv(locProj,  1, GL_FALSE, glm::value_ptr(projection));

    // upload bones en bloque
    GLint loc0 = glGetUniformLocation(shaderProgram, "u_Bones[0]");
    if (loc0 >= 0 && !boneInfo.empty()) {
        std::vector<glm::mat4> boneMats(boneInfo.size());
        for (size_t i = 0; i < boneInfo.size(); ++i) boneMats[i] = boneInfo[i].FinalTransformation;
        glUniformMatrix4fv(loc0, (GLsizei)boneMats.size(), GL_FALSE, glm::value_ptr(boneMats[0]));
    }

    // uniforms comunes
    GLint locDiffuse = glGetUniformLocation(shaderProgram, "diffuseTex");
    GLint locHas = glGetUniformLocation(shaderProgram, "u_hasDiffuse");
    GLint locObjColor = glGetUniformLocation(shaderProgram, "objectColor");
    // default object colour (will be overridden by texture when u_hasDiffuse = true)
    if (locObjColor >= 0) glUniform3f(locObjColor, 1.0f, 1.0f, 1.0f);

    // bind VAO y dibujar por submesh
    glBindVertexArray(VAO);
    for (const SubMesh& sm : subMeshes) {
        // bind texture del material si existe
        GLuint tex = 0;
        if (sm.materialIndex < materialTextures.size()) tex = materialTextures[sm.materialIndex];
        if (tex != 0) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, tex);
            if (locDiffuse >= 0) glUniform1i(locDiffuse, 0);
            if (locHas >= 0) glUniform1i(locHas, 1);
        } else {
            // si no hay textura, asegurar que no quede bind y avisar al shader
            glBindTexture(GL_TEXTURE_2D, 0);
            if (locHas >= 0) glUniform1i(locHas, 0);
        }

        // offset en bytes dentro del EBO
        const void* offset = (const void*)( (size_t)sm.indexStart * sizeof(unsigned int) );
        glDrawElements(GL_TRIANGLES, (GLsizei)sm.indexCount, GL_UNSIGNED_INT, offset);
    }
    // Unbind VAO propio
    glBindVertexArray(0);

    // Restaurar estado GL previo
    glBindVertexArray((GLuint)prevVAO);
    glUseProgram((GLuint)prevProgram);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)prevArrayBuffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)prevElementArrayBuffer);
    glActiveTexture((GLenum)prevActiveTex);
}