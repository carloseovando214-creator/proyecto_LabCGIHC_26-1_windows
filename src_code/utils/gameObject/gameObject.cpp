// ...existing code...
#include "gameObject.h"
#include <stb_image.h>
#include <iostream>

// helper que carga y devuelve el GLuint (0 en fallo)
static GLuint loadTextureGL(const std::string& path, bool srgb) {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int w, h, ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &ch, 0);
    if (!data) {
        std::cerr << "GameObject: No se pudo cargar la textura: " << path << std::endl;
        glDeleteTextures(1, &tex);
        return 0;
    }

    // Log para depuración
    std::cout << "Cargando imagen: " << path << " (" << w << "x" << h << "), canales=" << ch << std::endl;

    // Evitar problemas de alineación de filas
    GLint prevAlignment = 0;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    GLenum fmt = GL_RGB;
    GLenum internalFmt = GL_RGB8;

    if (ch == 1) {
        fmt = GL_RED; internalFmt = GL_R8;
    }
    else if (ch == 3) {
        fmt = GL_RGB; internalFmt = GL_RGB8;
    }
    else if (ch == 4) {
        fmt = GL_RGBA; internalFmt = GL_RGBA8;
    }
    else {
        // fallback seguro
        fmt = GL_RGB; internalFmt = GL_RGB8;
    }

    if (srgb) {
        if (fmt == GL_RGBA) internalFmt = GL_SRGB8_ALPHA8;
        else if (fmt == GL_RGB) internalFmt = GL_SRGB8;
    }

    // Si la imagen es 1 canal, mapear el canal rojo a RGB para compatibilidad con shaders
    if (ch == 1) {
        GLint swizzleMask[] = { GL_RED, GL_RED, GL_RED, GL_ONE };
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
    }

    glTexImage2D(GL_TEXTURE_2D, 0, internalFmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(data);

    // Restaurar alineación previa
    glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlignment);

    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

bool GameObject::LoadTexture(const std::string& path, bool srgb) {
    GLuint tex = loadTextureGL(path, srgb);
    if (!tex) return false;
    textureID = tex;
    return true;
}

bool GameObject::LoadPBRTextures(const std::string& baseDir, const std::string& baseName) {
    // Albedo (almacena en textureID usando LoadTexture)
    if (!LoadTexture(baseDir + baseName + "Color.jpg", true)) {
        std::cerr << "GameObject::LoadPBRTextures failed albedo: " << baseDir + baseName + "Color.jpg" << std::endl;
        return false;
    }
    std::cout << "Loaded texture: " << baseDir + baseName + "Color.jpg" << std::endl;

    // Normal -> devuelve GLuint y lo asignamos a normalID
    normalID = loadTextureGL(baseDir + baseName + "NormalGL.jpg", false);
    if (!normalID) {
        std::cerr << "GameObject::LoadPBRTextures failed normal: " << baseDir + baseName + "NormalGL.jpg" << std::endl;
        return false;
    }
    std::cout << "Loaded texture: " << baseDir + baseName + "NormalGL.jpg" << std::endl;

    // Roughness
    roughnessID = loadTextureGL(baseDir + baseName + "Roughness.jpg", false);
    if (!roughnessID) {
        std::cerr << "GameObject::LoadPBRTextures failed roughness: " << baseDir + baseName + "Roughness.jpg" << std::endl;
        return false;
    }
    std::cout << "Loaded texture: " << baseDir + baseName + "Roughness.jpg" << std::endl;

    return true;
}

bool GameObject::HasTransparency() const {
    // If you track opacity:
    if (opacity < 1.0f) return true;
    // Or use an explicit flag:
    if (transparentFlag) return true;
    // Or check material if present:
    // return material.opacity < 1.0f;

    return false;
}