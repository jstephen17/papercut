
#include <papercut/renderer/Font.hpp>

#include <iostream>
#include <algorithm>
#include <vector>

bool Font::measureCharacterAspectRatio(
    const std::string& filepath,
    unsigned int fontSize,
    float& aspectRatio
) {
    aspectRatio = 0.0f;

    if (filepath.empty() || fontSize == 0) {
        return false;
    }

    FT_Library library = nullptr;
    FT_Face face = nullptr;

    if (FT_Init_FreeType(&library)) {
        return false;
    }

    bool success = false;

    if (!FT_New_Face(library, filepath.c_str(), 0, &face) &&
        !FT_Set_Pixel_Sizes(face, 0, fontSize) &&
        !FT_Load_Char(face, 'M', FT_LOAD_DEFAULT)) {

        const float advance =
            static_cast<float>(face->glyph->advance.x) / 64.0f;

        const float lineHeight =
            static_cast<float>(face->size->metrics.height) / 64.0f;

        if (advance > 0.0f && lineHeight > 0.0f) {
            aspectRatio = advance / lineHeight;
            success = true;
        }
    }

    if (face) {
        FT_Done_Face(face);
    }

    FT_Done_FreeType(library);

    return success;
}

Font::~Font() {
    terminate();
}

bool Font::loadFromFile(
    const std::string& filepath,
    unsigned int fontSize
) {
    terminate();

    if (filepath.empty() || fontSize == 0) {
        std::cerr << "Invalid font filepath or font size.\n";
        return false;
    }

    if (FT_Init_FreeType(&library)) {
        std::cerr << "Failed to initialize FreeType.\n";
        terminate();
        return false;
    }

    if (FT_New_Face(library, filepath.c_str(), 0, &face)) {
        std::cerr << "Failed to load font: " << filepath << '\n';
        terminate();
        return false;
    }

    if (FT_Set_Pixel_Sizes(face, 0, fontSize)) {
        std::cerr << "Failed to set font size.\n";
        terminate();
        return false;
    }

    GLint previousUnpackAlignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for (unsigned char character = 32; character <= 126; ++character) {

        if (FT_Load_Char(face, character, FT_LOAD_RENDER | FT_LOAD_TARGET_NORMAL)) {
            std::cerr << "Failed to rasterize character: "
                      << character << '\n';
            continue;
        }

        FT_GlyphSlot slot = face->glyph;
        FT_Bitmap& bitmap = slot->bitmap;
        
        lineHeight = static_cast<float>(face->size->metrics.height) / 64.0f;
        ascender = static_cast<float>(face->size->metrics.ascender) / 64.0f;

        Glyph glyph;

        glyph.width = static_cast<int>(bitmap.width);
        glyph.height = static_cast<int>(bitmap.rows);

        glyph.bearingX = slot->bitmap_left;
        glyph.bearingY = slot->bitmap_top;

        glyph.advance = static_cast<unsigned int>(slot->advance.x >> 6);

        

        // Spaces and other empty glyphs still have an advance.
        if (bitmap.width > 0 && bitmap.rows > 0) {

            if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) {
                std::cerr << "Unsupported glyph pixel mode for character: "
                          << character << '\n';
                continue;
            }

            // Copy bitmap rows into tightly packed memory.
            std::vector<unsigned char> pixels(
                bitmap.width * bitmap.rows
            );

            for (unsigned int row = 0; row < bitmap.rows; ++row) {

                const unsigned char* sourceRow;

                if (bitmap.pitch >= 0) {
                    sourceRow = bitmap.buffer + row * bitmap.pitch;
                } else {
                    sourceRow = bitmap.buffer
                        + (bitmap.rows - 1 - row) * (-bitmap.pitch);
                }

                unsigned char* destinationRow =
                    pixels.data() + row * bitmap.width;

                std::copy_n(
                    sourceRow,
                    bitmap.width,
                    destinationRow
                );
            }

            glGenTextures(1, &glyph.textureID);
            glBindTexture(GL_TEXTURE_2D, glyph.textureID);

            glTexImage2D(
                GL_TEXTURE_2D,
                0,
                GL_R8,
                glyph.width,
                glyph.height,
                0,
                GL_RED,
                GL_UNSIGNED_BYTE,
                pixels.data()
            );

            glTexParameteri(
                GL_TEXTURE_2D,
                GL_TEXTURE_WRAP_S,
                GL_CLAMP_TO_EDGE
            );

            glTexParameteri(
                GL_TEXTURE_2D,
                GL_TEXTURE_WRAP_T,
                GL_CLAMP_TO_EDGE
            );

            glTexParameteri(
                GL_TEXTURE_2D,
                GL_TEXTURE_MIN_FILTER,
                GL_LINEAR
            );

            glTexParameteri(
                GL_TEXTURE_2D,
                GL_TEXTURE_MAG_FILTER,
                GL_LINEAR
            );
        }

        glyphs.emplace(static_cast<char>(character), glyph);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);

    if (glyphs.empty()) {
        std::cerr << "No glyphs were loaded.\n";
        terminate();
        return false;
    }

    loaded = true;
    return true;
}

void Font::terminate() {

    for (auto& [character, glyph] : glyphs) {
        if (glyph.textureID != 0) {
            glDeleteTextures(1, &glyph.textureID);
            glyph.textureID = 0;
        }
    }

    glyphs.clear();

    if (face) {
        FT_Done_Face(face);
        face = nullptr;
    }

    if (library) {
        FT_Done_FreeType(library);
        library = nullptr;
    }

    lineHeight = 0.0f;
    ascender = 0.0f;

    loaded = false;
}

const Glyph* Font::getGlyph(char character) const {

    auto it = glyphs.find(character);

    if (it == glyphs.end()) {
        return nullptr;
    }

    return &it->second;
}

bool Font::isLoaded() const {
    return loaded;
}

float Font::getLineHeight() const {
    return lineHeight;
}

float Font::getAscender() const {
    return ascender;
}
