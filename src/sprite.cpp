#include "sprite.hpp"

Sprite::Sprite(
	std::vector<std::string> objectPaths_,
	std::string texturePath_,
	float pixelsPerUnit_,
	Rect rect_
) : objectPaths(std::move(objectPaths_)), texturePath(std::move(texturePath_)), pixelsPerUnit(pixelsPerUnit_), rect(rect_) {}

float Sprite::getWidth() const {
	return rect.getWidth() / pixelsPerUnit;
}
float Sprite::getHeight() const {
	return rect.getHeight() / pixelsPerUnit;
}
