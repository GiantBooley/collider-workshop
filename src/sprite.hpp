#ifndef SPRITE_HPP
#define SPRITE_HPP

#include <cstdint>
#include <filesystem>
#include <memory>

#include "collider.hpp"
#include "ImageData.hpp"

class Sprite {
public:
    std::vector<std::string> objectPaths;

    // texture
    std::filesystem::path texturePath;
    std::shared_ptr<IImageData> image;
    float pixelsPerUnit;
    Rect rect;

    std::vector<Collider> colliders;

    Sprite(
        std::vector<std::string> objectPaths_,
        std::string texturePath_,
        float pixelsPerUnit_,
        Rect rect_
    );

    float getWidth() const;
    float getHeight() const;
};

#endif
