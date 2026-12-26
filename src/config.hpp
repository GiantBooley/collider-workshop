#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <fstream>
#include <unordered_map>

#include "collider_workshop.hpp"
#include "viewport.hpp"
#include "IImageData.hpp"

void saveConfigFile(std::ofstream& file, const ColliderWorkshop& cw, const Viewport& vp);
void loadConfigFile(std::ifstream& file, ColliderWorkshop& cw, Viewport& vp, std::unordered_map<std::string, std::shared_ptr<IImageData>> loadedImages);

#endif //CONFIG_HPP
