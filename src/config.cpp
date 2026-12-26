#include "config.hpp"

void saveConfigFile(std::ofstream& file, const ColliderWorkshop& cw, const Viewport& vp) {
	file << "---------- View ----------\n";
	file << "Background color: " << vp.clearColor[0] << "," << vp.clearColor[1] << "," << vp.clearColor[2] << "\n";
	file << "Line color: " << vp.lineColor[0] << "," << vp.lineColor[1] << "," << vp.lineColor[2] << ", " << vp.lineColor[3] << "\n";
	file << "-- units in pixels\n";
	file << "Point radius: " << vp.pointRadius << "\n";
	file << "Line width: " << vp.lineWidth << "\n";
	file << "Texture filtering: ";
	if (cw.linearFiltering) {
		file << "linear";
	} else {
		file << "nearest";
	}
	file << "\n";
	file << "\n---------- Select ----------\n";
	file << "-- units in pixels\n";
	file << "Point select radius: " << vp.pointSelectRadius << "\n";
	file << "Line select distance: " << vp.lineSelectDistance << "\n";
	file << "\n---------- Sound ----------\n";
	file << "Play hit sounds: " << cw.playHitSounds << "\n";
	file << "Only play hard hits: " << cw.onlyHardHits << "\n";
	file << "\n---------- Generation ----------\n";
	file << "Collider smooth steps: " << cw.colliderSmoothSteps << "\n";
	file << "Collider alpha threshold: " << cw.colliderAlphaThreshold << "\n";
	file << "Douglas-Peucker epsilon: " << cw.douglasPeuckerEpsilon << "\n";
	file << "Default physics material asset path: " << cw.defaultPhysicsMaterialAssetPath << "\n";
	file << "Default sound material index: " << static_cast<int>(cw.defaultSoundMaterial) << "\n";
	file << "Default is custom hit sound: " << cw.defaultIsCustomHitSound << "\n";
	file << "Default custom hit sound name: " << cw.defaultCustomHitSoundName << "\n";
	file << "Default is solid: " << cw.defaultIsSolid << "\n";
}
void loadConfigFile(std::ifstream& file, ColliderWorkshop& cw, Viewport& vp, std::unordered_map<std::string, std::shared_ptr<IImageData>> loadedImages) {
	std::string line;
	while (std::getline(file, line)) {
		// skip comments
		if (!line.empty() && line.at(0) == '-') {
			continue;
		}
		// get key and value
		size_t equalsIndex = line.find(": ");
		if (equalsIndex == std::string::npos) {
			continue;
		}
		std::string key = line.substr(0, equalsIndex);
		std::string value = line.substr(equalsIndex + 2);

		// check keys
		if (key == "Background color") {
			std::vector<float> numbers;
			bool failed = false;
			while (!value.empty()) {
				size_t commaIndex = value.find(',');
				std::string numberString;
				if (commaIndex == std::string::npos) {
					numberString = value;
					value = "";
				} else {
					numberString = value.substr(0, commaIndex);
					value = value.substr(commaIndex + 1);
				}
				float n;
				try {
					n = std::stof(numberString);
				} catch (const std::invalid_argument& ex) {
					failed = true;
					break;
				} catch (const std::out_of_range& ex) {
					failed = true;
					break;
				}
				numbers.push_back(n);
			}
			if (failed) {
				throw std::runtime_error("Failed to decode background color config: invalid numbers");
			}
			if (numbers.size() != 3) {
				throw std::runtime_error("Failed to decode background color config: must have 3 numbers");
			}
			vp.clearColor[0] = numbers[0];
			vp.clearColor[1] = numbers[1];
			vp.clearColor[2] = numbers[2];
		}
		if (key == "Line color") {
			std::vector<float> numbers;
			bool failed = false;
			while (!value.empty()) {
				size_t commaIndex = value.find(',');
				std::string numberString;
				if (commaIndex == std::string::npos) {
					numberString = value;
					value = "";
				} else {
					numberString = value.substr(0, commaIndex);
					value = value.substr(commaIndex + 1);
				}
				float n;
				try {
					n = std::stof(numberString);
				} catch (const std::invalid_argument& ex) {
					failed = true;
					break;
				} catch (const std::out_of_range& ex) {
					failed = true;
					break;
				}
				numbers.push_back(n);
			}
			if (failed) {
				throw std::runtime_error("Failed to decode line color config: invalid numbers");
			}
			if (numbers.size() != 4) {
				throw std::runtime_error("Failed to decode line color config: must have 4 numbers");
			}
			vp.lineColor[0] = numbers[0];
			vp.lineColor[1] = numbers[1];
			vp.lineColor[2] = numbers[2];
			vp.lineColor[3] = numbers[3];
		}
		if (key == "Point radius") {
			float n;
			try {
				n = std::stof(value);
			} catch (const std::invalid_argument& ex) {
				throw std::runtime_error("Failed to decode point radius");
			} catch (const std::out_of_range& ex) {
				throw std::runtime_error("Failed to decode point radius, out of range");
			}
			vp.pointRadius = n;
		}
		if (key == "Line width") {
			float n;
			try {
				n = std::stof(value);
			} catch (const std::invalid_argument& ex) {
				throw std::runtime_error("Failed to decode line width");
			} catch (const std::out_of_range& ex) {
				throw std::runtime_error("Failed to decode line width, out of range");
			}
			vp.lineWidth = n;
		}
		if (key == "Texture filtering") {
			if (value == "linear") {
				for (auto& it : loadedImages) {
					it.second->setTextureFilter(true);
					cw.linearFiltering = true;
				}
			} else if (value == "nearest") {
				for (auto& it : loadedImages) {
					it.second->setTextureFilter(false);
					cw.linearFiltering = false;
				}
			} else {
				throw std::runtime_error("Texture filtering isnt linear or nearest: " + value);
			}
		}
		if (key == "Point select radius") {
			float n;
			try {
				n = std::stof(value);
			} catch (const std::invalid_argument& ex) {
				throw std::runtime_error("Failed to decode point select radius");
			} catch (const std::out_of_range& ex) {
				throw std::runtime_error("Failed to decode point select radius, out of range");
			}
			vp.pointSelectRadius = n;
		}
		if (key == "Line select distance") {
			float n;
			try {
				n = std::stof(value);
			} catch (const std::invalid_argument& ex) {
				throw std::runtime_error("Config: Failed to decode line select distance");
			} catch (const std::out_of_range& ex) {
				throw std::runtime_error("Config: Failed to decode line select distance, out of range");
			}
			vp.lineSelectDistance = n;
		}
		if (key == "Play hit sounds") {
			if (value == "true") {
				cw.playHitSounds = true;
			} else if (value == "false") {
				cw.playHitSounds = false;
			}
		}
		if (key == "Only play hard hits") {
			if (value == "true") {
				cw.onlyHardHits = true;
			} else if (value == "false") {
				cw.onlyHardHits = false;
			}
		}
		if (key == "Collider smooth steps") {
			int n;
			try {
				n = std::stoi(value);
			} catch (const std::invalid_argument& ex) {
				throw std::runtime_error("Config: Failed to decode collider smooth steps");
			} catch (const std::out_of_range& ex) {
				throw std::runtime_error("Config: Failed to decode collider smooth steps, out of range");
			}
			cw.colliderSmoothSteps = n;
		}
		if (key == "Collider alpha threshold") {
			float n;
			try {
				n = std::stof(value);
			} catch (const std::invalid_argument& ex) {
				throw std::runtime_error("Failed to decode collider alpha threshold");
			} catch (const std::out_of_range& ex) {
				throw std::runtime_error("Failed to decode collider alpha threshold, out of range");
			}
			cw.colliderAlphaThreshold = n;
		}
		if (key == "Douglas-Peucker epsilon") {
			float n;
			try {
				n = std::stof(value);
			} catch (const std::invalid_argument& ex) {
				throw std::runtime_error("Failed to decode Douglas-Peucker epsilon");
			} catch (const std::out_of_range& ex) {
				throw std::runtime_error("Config: Failed to decode Douglas-Peucker epsilon, out of range");
			}
			cw.douglasPeuckerEpsilon = n;
		}
		if (key == "Default physics material asset path") {
			cw.defaultPhysicsMaterialAssetPath = value;
		}
		if (key == "Default sound material index") {
			int n;
			try {
				n = std::stoi(value);
			} catch (const std::invalid_argument& ex) {
				throw std::runtime_error("Config: Failed to decode default sound material index");
			} catch (const std::out_of_range& ex) {
				throw std::runtime_error("Config: Failed to decode default sound material index, out of range");
			}
			cw.defaultSoundMaterial = static_cast<SoundMaterial>(n);
		}
		if (key == "Default is custom hit sound") {
			if (value == "true") {
				cw.defaultIsCustomHitSound = true;
			} else if (value == "false") {
				cw.defaultIsCustomHitSound = false;
			}
		}
		if (key == "Default custom hit sound name") {
			cw.defaultCustomHitSoundName = value;
		}
		if (key == "Default is solid") {
			if (value == "true") {
				cw.defaultIsSolid = true;
			} else if (value == "false") {
				cw.defaultIsSolid = false;
			}
		}
	}
}