#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <stdexcept>
#include <random>

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <nlohmann/json.hpp>
#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>
#include <miniaudio.h>

#include "math.hpp"
#include "sprite.hpp"
#include "IImageData.hpp"
#include "ImageData.hpp"
#include "rendering_framebuffer.hpp"
#include "viewport.hpp"
#include "config.hpp"

using json = nlohmann::json;

std::string filePathToName(std::string path) {
	int forwardslash = path.find_last_of('/');
	int backslash = path.find_last_of('\\');
	int slash = std::max(forwardslash, backslash);
	int dot = path.find_last_of('.');
	if (dot == std::string::npos || slash == std::string::npos) return path;
	return path.substr(slash + 1, dot - (slash + 1));
}

int frameWidth = 640;
int frameHeight = 480;
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
	glViewport(0, 0, width, height);
	frameWidth = width;
	frameHeight = height;
}
double scrollY = 0.;
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
	ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
	scrollY = yoffset;
}

class CustomHitSound {
public:
	std::string name;
	std::vector<ma_sound*> hardHits;
	std::vector<ma_sound*> hits;
	std::vector<ma_sound*> scrapes;

	CustomHitSound(std::string name_) : name(std::move(name_)) {}
};
class SoundWithDecoder {
public:
	ma_decoder* decoder;
	ma_sound* sound;

	SoundWithDecoder() : decoder(nullptr), sound(nullptr) {}
	SoundWithDecoder(ma_decoder* decoder_, ma_sound* sound_) : decoder(decoder_), sound(sound_) {}
};
class HitSound {
public:
	std::vector<SoundWithDecoder> hardHits;
	std::vector<SoundWithDecoder> hits;
	std::vector<SoundWithDecoder> scrapes;
};

SoundWithDecoder loadSoundFromData(ma_engine* engine, const char* data, size_t size) {
	ma_decoder* decoder = new ma_decoder;
	ma_sound* sound = new ma_sound;
	ma_result result = ma_decoder_init_memory(data, size, nullptr, decoder);
	if (result != MA_SUCCESS) {
		delete sound;
		throw std::runtime_error("Failed to init sound decoder");
	}
	result = ma_sound_init_from_data_source(engine, &decoder->ds, 0, nullptr, sound);
	if (result != MA_SUCCESS) {
		ma_decoder_uninit(decoder);
		delete sound;
		throw std::runtime_error("Failed to init sound from data source");
	}
	return {decoder, sound};
}
enum class HitType {
	hardHit,
	hit,
	scrape
};
template <b::embed_string_literal filename>
void addSoundToList(HitSound& hitSound, ma_engine* engine, HitType type) {
	b::EmbedInternal::EmbeddedFile embed = b::embed<filename>();
	const char* data = embed.data();
	size_t size = embed.size();
	SoundWithDecoder sound;
	try {
		sound = loadSoundFromData(engine, data, size);
	} catch (const std::runtime_error& ex) {
		std::cerr << "Error loading embedded sound" << std::endl;
		return;
	}
	switch (type) {
	case HitType::hardHit:
		hitSound.hardHits.push_back(sound);
		break;
	case HitType::hit:
		hitSound.hits.push_back(sound);
		break;
	case HitType::scrape:
		hitSound.scrapes.push_back(sound);
		break;
	}
}
void saveToFile(const std::filesystem::path& projectAssetsPath, const ColliderWorkshop& cw) {
	json j;
	j["projectAssetsPath"] = projectAssetsPath.string();
	j["sprites"] = json::array();
	for (const Sprite& sprite : cw.sprites) {
		json spriteObject;
		spriteObject["objectPaths"] = json::array();
		for (const std::string& objectPath : sprite.objectPaths) {
			spriteObject["objectPaths"].push_back(objectPath);
		}
		spriteObject["texturePath"] = sprite.texturePath;
		spriteObject["rectMinX"] = sprite.rect.minX;
		spriteObject["rectMinY"] = sprite.rect.minY;
		spriteObject["rectMaxX"] = sprite.rect.maxX;
		spriteObject["rectMaxY"] = sprite.rect.maxY;
		spriteObject["pixelsPerUnit"] = sprite.pixelsPerUnit;
		spriteObject["colliders"] = json::array();
		for (const Collider& collider : sprite.colliders) {
			json colliderObject;
			colliderObject["xPositions"] = json::array();
			colliderObject["yPositions"] = json::array();
			for (const Eigen::Vector2f& point : collider.points) {
				colliderObject["xPositions"].push_back(point.x());
				colliderObject["yPositions"].push_back(point.y());
			}
			colliderObject["physicsMaterialAssetPath"] = collider.physicsMaterialAssetPath;
			colliderObject["soundMaterial"] = collider.soundMaterial;
			colliderObject["isCustomHitSound"] = collider.isCustomHitSound;
			colliderObject["customHitSoundName"] = collider.customHitSoundName;
			colliderObject["r"] = collider.r;
			colliderObject["g"] = collider.g;
			colliderObject["b"] = collider.b;

			spriteObject["colliders"].push_back(colliderObject);
		}

		j["sprites"].push_back(spriteObject);
	}
	std::string serializedJson = j.dump();

	std::ofstream jsonFile;
	jsonFile.open(projectAssetsPath / "ColliderWorkshop" / "colliderworkshop_unity.json");
	jsonFile << serializedJson;
	jsonFile.close();
}

int main(int argc, char** argv) {
	//init glfw ==========
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);

	GLFWwindow* window = glfwCreateWindow(frameWidth, frameHeight, "Collider Workshop V4", nullptr, nullptr);
	if (window == nullptr) {
		std::cout << "[ERROR] Failed to create GLFW window" << std::endl;
		glfwTerminate();
        return 1;
	}
	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);

	// init glad ==========
    int version = gladLoadGL(glfwGetProcAddress);
    if (version == 0) {
		std::cout << "[ERROR] Failed to initialize glad" << std::endl;
        return 1;
	}

	// init imgui ==========
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	// enabled docking
	ImGuiIO & io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
	io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigWindowsMoveFromTitleBarOnly = true;

	char* font_data = const_cast<char*>(b::embed<"resources/Farro-Regular.ttf">().data());
	int font_data_size = static_cast<int>(b::embed<"resources/Farro-Regular.ttf">().size());
	io.Fonts->AddFontFromMemoryTTF(static_cast<void*>(font_data), font_data_size);

	// set style
	ImGuiStyle& style = ImGui::GetStyle();
	style.FontSizeBase = 14.0f;
	style.Alpha = 1.0;
	style.ChildRounding = 3;
	style.WindowRounding = 3;
	style.GrabRounding = 1;
	style.GrabMinSize = 20;
	style.FrameRounding = 3;


	style.Colors[ImGuiCol_Text]                 = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_TextDisabled]         = ImVec4(0.00f, 0.40f, 0.41f, 1.00f);
	style.Colors[ImGuiCol_WindowBg]             = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
	style.Colors[ImGuiCol_ChildBg]              = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	style.Colors[ImGuiCol_Border]               = ImVec4(0.00f, 1.00f, 1.00f, 0.65f);
	style.Colors[ImGuiCol_BorderShadow]         = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
	style.Colors[ImGuiCol_FrameBg]              = ImVec4(0.44f, 0.80f, 0.80f, 0.18f);
	style.Colors[ImGuiCol_FrameBgHovered]       = ImVec4(0.44f, 0.80f, 0.80f, 0.27f);
	style.Colors[ImGuiCol_FrameBgActive]        = ImVec4(0.44f, 0.81f, 0.86f, 0.66f);
	style.Colors[ImGuiCol_TitleBg]              = ImVec4(0.14f, 0.18f, 0.21f, 0.73f);
	style.Colors[ImGuiCol_TitleBgCollapsed]     = ImVec4(0.00f, 0.00f, 0.00f, 0.54f);
	style.Colors[ImGuiCol_TitleBgActive]        = ImVec4(0.00f, 1.00f, 1.00f, 0.27f);
	style.Colors[ImGuiCol_MenuBarBg]            = ImVec4(0.00f, 0.00f, 0.00f, 0.20f);
	style.Colors[ImGuiCol_ScrollbarBg]          = ImVec4(0.22f, 0.29f, 0.30f, 0.71f);
	style.Colors[ImGuiCol_ScrollbarGrab]        = ImVec4(0.00f, 1.00f, 1.00f, 0.44f);
	style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.00f, 1.00f, 1.00f, 0.74f);
	style.Colors[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_CheckMark]            = ImVec4(0.00f, 1.00f, 1.00f, 0.68f);
	style.Colors[ImGuiCol_SliderGrab]           = ImVec4(0.00f, 1.00f, 1.00f, 0.36f);
	style.Colors[ImGuiCol_SliderGrabActive]     = ImVec4(0.00f, 1.00f, 1.00f, 0.76f);
	style.Colors[ImGuiCol_Button]               = ImVec4(0.00f, 0.65f, 0.65f, 0.46f);
	style.Colors[ImGuiCol_ButtonHovered]        = ImVec4(0.01f, 1.00f, 1.00f, 0.43f);
	style.Colors[ImGuiCol_ButtonActive]         = ImVec4(0.00f, 1.00f, 1.00f, 0.62f);
	style.Colors[ImGuiCol_Header]               = ImVec4(0.00f, 1.00f, 1.00f, 0.33f);
	style.Colors[ImGuiCol_HeaderHovered]        = ImVec4(0.00f, 1.00f, 1.00f, 0.42f);
	style.Colors[ImGuiCol_HeaderActive]         = ImVec4(0.00f, 1.00f, 1.00f, 0.54f);
	style.Colors[ImGuiCol_ResizeGrip]           = ImVec4(0.00f, 1.00f, 1.00f, 0.54f);
	style.Colors[ImGuiCol_ResizeGripHovered]    = ImVec4(0.00f, 1.00f, 1.00f, 0.74f);
	style.Colors[ImGuiCol_ResizeGripActive]     = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_PlotLines]            = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_PlotLinesHovered]     = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_PlotHistogram]        = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.00f, 1.00f, 1.00f, 1.00f);
	style.Colors[ImGuiCol_TextSelectedBg]       = ImVec4(0.00f, 1.00f, 1.00f, 0.22f);

	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330 core");

	// set glfw callbacks ==========
	glfwSetScrollCallback         (window, scroll_callback);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	// create cursors ===========
	GLFWcursor* arrowCursor = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
	GLFWcursor* handCursor  = glfwCreateStandardCursor(GLFW_HAND_CURSOR );

	glViewport(0, 0, frameWidth, frameHeight);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


	// init audio
	ma_engine engine;
	ma_engine_config engineConfig;
	engineConfig = ma_engine_config_init();
	if (ma_engine_init(&engineConfig, &engine) != MA_SUCCESS) {
		std::cerr << "Failed to initialize audio engine" << std::endl;
		return 1;
	}

	// load json from stdin
	std::string text = "";
	std::string line;
	while (std::getline(std::cin, line)) {
		text += line;
	}
	if (std::cin.bad()) {
		std::cerr << "STDIN bad" << std::endl;
		return 1;
	}

	json colliderFileJson = json::parse(text);

	std::filesystem::path projectAssetsPath = colliderFileJson.at("projectAssetsPath").get<std::string>();

	// create objects
	ColliderWorkshop colliderWorkshop;
	colliderWorkshop.sprites.reserve(colliderFileJson.at("sprites").size());
	for (const auto& el : colliderFileJson.at("sprites")) {
		colliderWorkshop.sprites.emplace_back(
			std::vector<std::string>(),
			el.at("texturePath").get<std::string>(),
			el.at("pixelsPerUnit").get<float>(),
			Rect(
				el.at("rectMinX").get<float>(),
				el.at("rectMinY").get<float>(),
				el.at("rectMaxX").get<float>(),
				el.at("rectMaxY").get<float>()
			)
		);
		Sprite& sprite = colliderWorkshop.sprites.back();
		for (const auto& el2 : el.at("objectPaths")) {
			sprite.objectPaths.push_back(el2.get<std::string>());
		}
	}

	// load images for sprites ==========
	std::unordered_map<std::string, std::shared_ptr<IImageData>> loadedImages;

	int textureLoadIndex = 0;
	for (Sprite& sprite : colliderWorkshop.sprites) {
		std::string imagePath = (projectAssetsPath / sprite.texturePath).string();

		if (loadedImages.contains(imagePath)) {
			sprite.image = loadedImages.at(imagePath);
			std::cout << "Loaded sprite image " << (textureLoadIndex + 1) << "/" << colliderWorkshop.sprites.size() << " from dictionary: " << sprite.texturePath << std::endl;
		} else {
			std::shared_ptr<ImageData<uint8_t>> imageData = std::make_shared<ImageData<uint8_t>>(imagePath.c_str(), 255);
			imageData->loadTexture();
			std::shared_ptr<IImageData> image = std::static_pointer_cast<IImageData>(imageData);
			sprite.image = image;
			loadedImages.insert_or_assign(imagePath, image);

			std::cout << "Loaded sprite image " << (textureLoadIndex + 1) << "/" << colliderWorkshop.sprites.size() << ": " << sprite.texturePath << ", " << imageData->getWidth() << "x" << imageData->getHeight() << ", (" << sprite.rect.minX << ", " << sprite.rect.minY << ") to (" << sprite.rect.maxX << ", " << sprite.rect.maxY << ")" << std::endl;
		}

		textureLoadIndex++;
	}

	// load physics materials
	std::unordered_map<std::string, PhysicsMaterial2D> physicsMaterials;
	for (const auto& el : colliderFileJson.at("physicsMaterials")) {
		std::string assetPath = el.at("assetPath").get<std::string>();
		physicsMaterials.insert_or_assign(assetPath, PhysicsMaterial2D(el.at("friction").get<float>(), el.at("bounciness").get<float>(), assetPath));
	}

	// load regular hit sounds
	std::vector<HitSound> hitSounds;
	// same order as SoundMaterial enum
	hitSounds.push_back({});
	HitSound& rock = hitSounds.back();
	addSoundToList<"resources/hitsounds/stoneb/hardhit_stoneb_1.ogg">(rock, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/stoneb/hardhit_stoneb_2.ogg">(rock, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/stoneb/hardhit_stoneb_3.ogg">(rock, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/stoneb/hardhit_stoneb_4.ogg">(rock, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/stoneb/hardhit_stoneb_5.ogg">(rock, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/stoneb/hardhit_stoneb_6.ogg">(rock, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/stoneb/hit_stoneb_1.ogg"    >(rock, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/stoneb/hit_stoneb_2.ogg"    >(rock, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/stoneb/hit_stoneb_3.ogg"    >(rock, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/stoneb/hit_stoneb_4.ogg"    >(rock, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/stoneb/hit_stoneb_5.ogg"    >(rock, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/stoneb/hit_stoneb_6.ogg"    >(rock, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/stoneb/hit_stoneb_7.ogg"    >(rock, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/stoneb/scrape_stoneb_1.ogg" >(rock, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/stoneb/scrape_stoneb_2.ogg" >(rock, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/stoneb/scrape_stoneb_3.ogg" >(rock, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/stoneb/scrape_stoneb_4.ogg" >(rock, &engine, HitType::scrape);
	hitSounds.push_back({});
	HitSound& wood = hitSounds.back();
	addSoundToList<"resources/hitsounds/woodb/hardhit_woodb_1.ogg">(wood, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/woodb/hardhit_woodb_2.ogg">(wood, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/woodb/hardhit_woodb_3.ogg">(wood, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/woodb/hardhit_woodb_4.ogg">(wood, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/woodb/hit_woodb_1.ogg"    >(wood, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/woodb/hit_woodb_2.ogg"    >(wood, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/woodb/hit_woodb_3.ogg"    >(wood, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/woodb/hit_woodb_4.ogg"    >(wood, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/woodb/hit_woodb_5.ogg"    >(wood, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/woodb/hit_woodb_6.ogg"    >(wood, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/woodb/hit_woodb_7.ogg"    >(wood, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/woodb/scrape_woodb_1.ogg" >(wood, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/woodb/scrape_woodb_2.ogg" >(wood, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/woodb/scrape_woodb_3.ogg" >(wood, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/woodb/scrape_woodb_4.ogg" >(wood, &engine, HitType::scrape);
	hitSounds.push_back({});
	HitSound& metal = hitSounds.back();
	addSoundToList<"resources/hitsounds/metal/hardhit_metal_1.ogg">(metal, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/metal/hardhit_metal_2.ogg">(metal, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/metal/hardhit_metal_3.ogg">(metal, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/metal/hit_metal_1.ogg"    >(metal, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/metal/hit_metal_2.ogg"    >(metal, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/metal/hit_metal_3.ogg"    >(metal, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/metal/hit_metal_4.ogg"    >(metal, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/metal/scrape_metal_1.ogg" >(metal, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/metal/scrape_metal_2.ogg" >(metal, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/metal/scrape_metal_3.ogg" >(metal, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/metal/scrape_metal_4.ogg" >(metal, &engine, HitType::scrape);
	hitSounds.push_back({});
	HitSound& plastic = hitSounds.back();
	addSoundToList<"resources/hitsounds/plastic/hardhit_plastic_1.ogg">(plastic, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/plastic/hardhit_plastic_2.ogg">(plastic, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/plastic/hardhit_plastic_3.ogg">(plastic, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/plastic/hit_plastic_1.ogg"    >(plastic, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/plastic/hit_plastic_2.ogg"    >(plastic, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/plastic/hit_plastic_3.ogg"    >(plastic, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/plastic/hit_plastic_4.ogg"    >(plastic, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/plastic/scrape_plastic_1.ogg" >(plastic, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/plastic/scrape_plastic_2.ogg" >(plastic, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/plastic/scrapes_plastic_3.ogg">(plastic, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/plastic/scrapes_plastic_4.ogg">(plastic, &engine, HitType::scrape);
	hitSounds.push_back({});
	HitSound& furniture = hitSounds.back();
	addSoundToList<"resources/hitsounds/fabricb/hardhit_fabricb_1.ogg">(furniture, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/fabricb/hardhit_fabricb_2.ogg">(furniture, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/fabricb/hardhit_fabricb_4.ogg">(furniture, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/fabricb/hardhit_fabricb_5.ogg">(furniture, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/fabricb/hit_fabricb_1.ogg"    >(furniture, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/fabricb/hit_fabricb_2.ogg"    >(furniture, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/fabricb/hit_fabricb_3.ogg"    >(furniture, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/fabricb/hit_fabricb_4.ogg"    >(furniture, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/fabricb/hit_fabricb_5.ogg"    >(furniture, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/fabricb/scrape_fabricb_1.ogg" >(furniture, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/fabricb/scrape_fabricb_2.ogg" >(furniture, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/fabricb/scrape_fabricb_3.ogg" >(furniture, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/fabricb/scrape_fabricb_4.ogg" >(furniture, &engine, HitType::scrape);
	hitSounds.push_back({});
	HitSound& snow = hitSounds.back();
	addSoundToList<"resources/hitsounds/snow/Ice,Impact,Throw,Snowball,Step,Snow,Stalactite,Various12.M.ogg">(snow, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/snow/Snow_Impact_Fienup_001_FREE SFX 3.ogg">(snow, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/snow/Snow_Impact_Fienup_003_FREE SFX 3.ogg">(snow, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/snow/Snow_Impact_Fienup_015_FREE SFX 3.ogg">(snow, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/snow/Snow_Impact_Fienup_019_FREE SFX 3.ogg">(snow, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/snow/scrape_snow_1.ogg"                    >(snow, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/snow/scrape_snow_2.ogg"                    >(snow, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/snow/scrape_snow_3.ogg"                    >(snow, &engine, HitType::scrape);
	hitSounds.push_back({});
	HitSound& cardboard = hitSounds.back();
	addSoundToList<"resources/hitsounds/cardboardb/hardhit_cardboardb_1.ogg">(cardboard, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/cardboardb/hardhit_cardboardb_2.ogg">(cardboard, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/cardboardb/hardhit_cardboardb_3.ogg">(cardboard, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/cardboardb/hardhit_cardboardb_4.ogg">(cardboard, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/cardboardb/hit_cardboardb_1.ogg"    >(cardboard, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/cardboardb/hit_cardboardb_2.ogg"    >(cardboard, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/cardboardb/hit_cardboardb_3.ogg"    >(cardboard, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/cardboardb/hit_cardboardb_4.ogg"    >(cardboard, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/cardboardb/hit_cardboardb_5.ogg"    >(cardboard, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/cardboardb/scrape_cardboardb_1.ogg" >(cardboard, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/cardboardb/scrape_cardboardb_2.ogg" >(cardboard, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/cardboardb/scrape_cardboardb_3.ogg" >(cardboard, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/cardboardb/scrape_cardboardb_4.ogg" >(cardboard, &engine, HitType::scrape);
	hitSounds.push_back({}); // none
	hitSounds.push_back({});
	HitSound& snake = hitSounds.back();
	addSoundToList<"resources/hitsounds/snake/hiss.ogg"   >(snake, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/snake/hiss.ogg"   >(snake, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/snake/rattle1.ogg">(snake, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/snake/rattle2.ogg">(snake, &engine, HitType::scrape);
	hitSounds.push_back({});
	HitSound& solidMetal = hitSounds.back();
	addSoundToList<"resources/hitsounds/solidmetal/hardhits_solidmetal_1.ogg">(solidMetal, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/solidmetal/hardhits_solidmetal_2.ogg">(solidMetal, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/solidmetal/hardhits_solidmetal_3.ogg">(solidMetal, &engine, HitType::hardHit);
	addSoundToList<"resources/hitsounds/solidmetal/hits_solidmetal_1.ogg"    >(solidMetal, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/solidmetal/hits_solidmetal_2.ogg"    >(solidMetal, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/solidmetal/hits_solidmetal_3.ogg"    >(solidMetal, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/solidmetal/hits_solidmetal_4.ogg"    >(solidMetal, &engine, HitType::hit);
	addSoundToList<"resources/hitsounds/solidmetal/scrapes_solidmetal_1.ogg" >(solidMetal, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/solidmetal/scrapes_solidmetal_2.ogg" >(solidMetal, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/solidmetal/scrapes_solidmetal_3.ogg" >(solidMetal, &engine, HitType::scrape);
	addSoundToList<"resources/hitsounds/solidmetal/scrapes_solidmetal_4.ogg" >(solidMetal, &engine, HitType::scrape);

	// load custom hit sounds
	std::vector<CustomHitSound> customHitSounds;
	for (const auto& el : colliderFileJson.at("customHitSounds")) {
		customHitSounds.emplace_back(el.at("name").get<std::string>());
		CustomHitSound& hitSound = customHitSounds.back();
		// load sound files
		for (const auto& hardHitPath : el.at("hardHits")) {
			std::string filePath = hardHitPath.get<std::string>();
			std::filesystem::path fullPath = projectAssetsPath / filePath;
			ma_sound* sound = new ma_sound;
			ma_result result = ma_sound_init_from_file(&engine, fullPath.string().c_str(), 0, nullptr, nullptr, sound);
			if (result != MA_SUCCESS) {
				std::cerr << "Loading audio file failed (" << result << ": " << fullPath << std::endl;
				continue;
			}
			hitSound.hardHits.push_back(sound);
		}
		for (const auto& hitPath : el.at("hits")) {
			std::string filePath = hitPath.get<std::string>();
			std::filesystem::path fullPath = projectAssetsPath / filePath;
			ma_sound* sound = new ma_sound;
			ma_result result = ma_sound_init_from_file(&engine, fullPath.string().c_str(), 0, nullptr, nullptr, sound);
			if (result != MA_SUCCESS) {
				std::cerr << "Loading audio file failed (" << result << ": " << fullPath << std::endl;
				continue;
			}
			hitSound.hits.push_back(sound);
		}
		for (const auto& scrapePath : el.at("scrapes")) {
			std::string filePath = scrapePath.get<std::string>();
			std::filesystem::path fullPath = projectAssetsPath / filePath;
			ma_sound* sound = new ma_sound;
			ma_result result = ma_sound_init_from_file(&engine, fullPath.string().c_str(), 0, nullptr, nullptr, sound);
			if (result != MA_SUCCESS) {
				std::cerr << "Loading audio file failed (" << result << ": " << fullPath << std::endl;
				continue;
			}
			hitSound.scrapes.push_back(sound);
		}
	}

	RenderingFramebuffer viewportFramebuffer{16, 16};
	Viewport viewport;
	try {
		viewport.initializeOpenGL();
	} catch (const std::runtime_error& ex) {
		std::cerr << "Error initializing OpenGL: " << ex.what() << std::endl;
		return 1;
	}

	// load config
	std::filesystem::path configPath = projectAssetsPath / "ColliderWorkshop" / "config.txt";
	if (std::filesystem::exists(configPath)) {
		// load config
		std::ifstream file(configPath);
		if (!file.is_open()) {
			std::cerr << "Failed to read config file (" << configPath << ")" << std::endl;
			return 1;
		}
		try {
			loadConfigFile(file, colliderWorkshop, viewport, loadedImages);
		} catch (const std::runtime_error& ex) {
			std::cerr << "Failed to load config file: " << ex.what() << std::endl;
			return 1;
		}
	} else {
		// save default config
		std::ofstream file(configPath);

		if (!file.is_open()) {
			std::cerr << "Failed to open config file for writing (" << configPath << ")" << std::endl;
			return 1;
		}
		try {
			saveConfigFile(file, colliderWorkshop, viewport);
		} catch (const std::runtime_error& ex) {
			std::cerr << "Failed to save config file: " << ex.what() << std::endl;
			return 1;
		}
	}
	// messages
	const float messageFadeTime = 0.3f;
	std::string saveConfigMessage;
	double saveConfigMessageTime = 0.0;
	bool hasSaveConfigMessage = false;

	double savedMessageTime = 0.0;
	bool hasSaved = false;

	// init random
	std::random_device rngDev;
	std::mt19937 rng(rngDev());

	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
		ImGui::DockSpaceOverViewport();

		ImGuiIO& io = ImGui::GetIO();

		// ====== save json ==============
		if (ImGui::IsKeyPressed(ImGuiKey_S) && ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
			saveToFile(projectAssetsPath, colliderWorkshop);
			savedMessageTime = glfwGetTime();
			hasSaved = true;
		}

		if (ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollWithMouse)) {
			ImVec2 availableRegion = ImGui::GetContentRegionAvail();
			int w = static_cast<int>(availableRegion.x);
			int h = static_cast<int>(availableRegion.y);
			viewportFramebuffer.resize(w, h);

			ImVec2 mousePos = ImGui::GetMousePos();
			ImVec2 pos = ImGui::GetCursorScreenPos();
			Eigen::Vector2f clipSpaceMouse{
				(mousePos.x - pos.x) / availableRegion.x * 2.f - 1.f,
				(1.f - (mousePos.y - pos.y) / availableRegion.y) * 2.f - 1.f
			};

			if (ImGui::BeginChild("image", ImVec2(0, 0), 0)) { // 0, 0 is max size
				ImGui::Image(
					static_cast<ImTextureID>(viewportFramebuffer.getTexture()),
					availableRegion,
					ImVec2(0.f, 1.f),
					ImVec2(1.f, 0.f)
					);


				// render to framebuffer
				viewportFramebuffer.bind();
				viewport.render(w, h, colliderWorkshop, io, clipSpaceMouse, scrollY);
				if (ImGui::IsWindowHovered()) {
					if (viewport.handCursor) {
						glfwSetCursor(window, handCursor);
					} else {
						glfwSetCursor(window, arrowCursor);
					}
				}
				scrollY = 0.0;
				viewportFramebuffer.unbind();
			} ImGui::EndChild();
		} ImGui::End();

		// render ImGui
		if (ImGui::Begin("Settings")) {
			ImGui::PushItemFlag(ImGuiItemFlags_NoTabStop, true);
			if (ImGui::Button("Save changes for Unity")) {
				saveToFile(projectAssetsPath, colliderWorkshop);
				savedMessageTime = glfwGetTime();
				hasSaved = true;
			}
			double timeSinceSave = glfwGetTime() - savedMessageTime;
			if (hasSaved && timeSinceSave < 1.5) {
				ImGui::SameLine();
				ImGui::TextColored(
					ImVec4(1.f, 1.f, 1.f, std::min(1.f, (1.5f - static_cast<float>(timeSinceSave)) / messageFadeTime)),
					"Saved");
			}
			ImGui::SeparatorText("Settings");
			if (ImGui::Button("Save settings")) {
				std::ofstream configFile(configPath);

				saveConfigMessage = "Settings saved";

				if (!configFile.is_open()) {
					saveConfigMessage = "Failed to open config file for writing (" + configPath.string() + ")";
				} else {
					try {
						saveConfigFile(configFile, colliderWorkshop, viewport);
					} catch (const std::runtime_error& ex) {
						saveConfigMessage = "Failed to save config file: " + std::string(ex.what());
					}
				}
				saveConfigMessageTime = glfwGetTime();
				hasSaveConfigMessage = true;
			}
			double timeSinceSaveConfigMessage = glfwGetTime() - saveConfigMessageTime;
			if (hasSaveConfigMessage && timeSinceSaveConfigMessage < 1.5) {
				ImGui::SameLine();
				ImGui::TextColored(
					ImVec4(1.f, 1.f, 1.f, std::min(1.f, (1.5f - static_cast<float>(timeSinceSaveConfigMessage)) / messageFadeTime)),
					"%s", saveConfigMessage.c_str());
			}
			if (ImGui::CollapsingHeader("UI settings")) {
				ImGui::ColorEdit3("Background color", viewport.clearColor);
				ImGui::ColorEdit4("Line color", viewport.lineColor);
				ImGui::SliderFloat("Line width", &viewport.lineWidth, 0.f, 5.f);
				ImGui::SliderFloat("Point radius", &viewport.pointRadius, 0.f, 10.f);
				ImGui::SliderFloat("Line select distance", &viewport.lineSelectDistance, 0.f, 30.f);
				ImGui::SliderFloat("Point select radius", &viewport.pointSelectRadius, 0.f, 30.f);
				if (ImGui::Checkbox("Texture linear filtering", &colliderWorkshop.linearFiltering)) {
					for (auto& it : loadedImages) {
						it.second->setTextureFilter(colliderWorkshop.linearFiltering);
					}
				}
				ImGui::Separator();
			}
			if (ImGui::CollapsingHeader("Sound settings")) {
				ImGui::Checkbox("Play hit sounds", &colliderWorkshop.playHitSounds);
				ImGui::Checkbox("Only play hard hits", &colliderWorkshop.onlyHardHits);
			}
			ImGui::SeparatorText("Generation algorithm");
			ImGui::SliderFloat("Alpha threshold", &colliderWorkshop.colliderAlphaThreshold, 0.f, 1.f);
			ImGui::SliderInt("Smooth steps", &colliderWorkshop.colliderSmoothSteps, 0, 5);
			ImGui::SliderFloat("Epsilon", &colliderWorkshop.douglasPeuckerEpsilon, 0.f, 15.f);
			if (ImGui::Button("Generate for every sprite (overwrites)")) {
				for (Sprite& sprite : colliderWorkshop.sprites) {
					std::vector<std::vector<Eigen::Vector2f>> paths = Collider::generateCollidersFromImage(sprite.image, sprite.rect, colliderWorkshop.colliderAlphaThreshold);

					for (std::vector<Eigen::Vector2f>& path : paths) {
						Collider::simplifyPath(path, colliderWorkshop.douglasPeuckerEpsilon, colliderWorkshop.colliderSmoothSteps);
					}

					// add collider for every generated path
					sprite.colliders.clear();

					// get average color
					uint8_t avgR = 127, avgG = 127, avgB = 127;
					if (!paths.empty()) {
						float weight = 0.f;
						float averageR = 0.f;
						float averageG = 0.f;
						float averageB = 0.f;
						for (int y = static_cast<int>(sprite.rect.minY); y < static_cast<int>(sprite.rect.maxY); y += 5) {
							for (int x = static_cast<int>(sprite.rect.minX); x < static_cast<int>(sprite.rect.maxX); x += 5) {
								float r, g, b, a;
								sprite.image->getNormalizedPixelRGBA(x, y, &r, &g, &b, &a);
								averageR += r * a;
								averageG += g * a;
								averageB += b * a;
								weight += a;
							}
						}
						if (weight < 0.00001f) {
							weight = 1.f;
						}
						avgR = static_cast<uint8_t>(averageR / weight * 255.f);
						avgG = static_cast<uint8_t>(averageG / weight * 255.f);
						avgB = static_cast<uint8_t>(averageB / weight * 255.f);
					}
					for (std::vector<Eigen::Vector2f>& path : paths) {
						sprite.colliders.emplace_back(
							path,
							colliderWorkshop.defaultPhysicsMaterialAssetPath,
							colliderWorkshop.defaultSoundMaterial,
							colliderWorkshop.defaultIsCustomHitSound,
							colliderWorkshop.defaultCustomHitSoundName,
							colliderWorkshop.defaultIsSolid,
							128, 128, 128
							);
						Collider& coll = sprite.colliders.back();

						// transform correctly
						float invPixelsPerUnit = 1.f / sprite.pixelsPerUnit;
						float halfWidth = sprite.getWidth() / 2.f;
						float halfHeight = sprite.getHeight() / 2.f;
						std::ranges::for_each(coll.points, [&](Eigen::Vector2f& point){
							point.x() =  point.x() * invPixelsPerUnit - halfWidth;
							point.y() = -point.y() * invPixelsPerUnit + halfHeight;
						});

						// set hit color
						coll.r = avgR;
						coll.g = avgG;
						coll.b = avgB;
					}
				}
			}

			ImGui::SeparatorText("Generated collider settings");

			std::string physicsMaterialPreview;
			if (physicsMaterials.contains(colliderWorkshop.defaultPhysicsMaterialAssetPath)) {
				PhysicsMaterial2D& mat = physicsMaterials.at(colliderWorkshop.defaultPhysicsMaterialAssetPath);
				physicsMaterialPreview = std::format("{} [F:{:.2f}, B:{:.2f}]", mat.name, mat.friction, mat.bounciness);
			} else {
				physicsMaterialPreview = colliderWorkshop.defaultPhysicsMaterialAssetPath;
			}

			if (ImGui::BeginCombo("Physics material##default", physicsMaterialPreview.c_str())) {
				int n = 0;
				for (const auto& it : physicsMaterials) {
					bool is_selected = it.first == colliderWorkshop.defaultPhysicsMaterialAssetPath;

					ImGui::PushID(std::to_string(n).c_str());
					std::string label = std::format("{} [F:{:.2f}, B:{:.2f}]", it.second.name, it.second.friction, it.second.bounciness);
					if (ImGui::Selectable(label.c_str(), is_selected)) {
						colliderWorkshop.defaultPhysicsMaterialAssetPath = it.first;
					}
					ImGui::PopID();
					if (is_selected) {
						ImGui::SetItemDefaultFocus();
					}
					n++;
				}
				ImGui::EndCombo();
			}

			// hit sound select
			ImGui::Checkbox("Custom hit sound##default", &colliderWorkshop.defaultIsCustomHitSound);
			if (colliderWorkshop.defaultIsCustomHitSound) {
				ImGui::Checkbox("Is solid", &colliderWorkshop.defaultIsSolid);
				if (ImGui::BeginCombo("Custom hit sound##defaultcombo", colliderWorkshop.defaultCustomHitSoundName.c_str())) {
					int n = 0;
					for (const CustomHitSound& customHitSound : customHitSounds) {
						bool is_selected = customHitSound.name == colliderWorkshop.defaultCustomHitSoundName;
						if (ImGui::Selectable((customHitSound.name + "##" + std::to_string(n)).c_str(), is_selected)) {
							colliderWorkshop.defaultCustomHitSoundName = customHitSound.name;
						}
						if (is_selected) {
							ImGui::SetItemDefaultFocus();
						}
						n++;
					}
					ImGui::EndCombo();
				}
			} else {
				if (ImGui::BeginCombo("Hit sound##default", soundMaterialNames[static_cast<int>(colliderWorkshop.defaultSoundMaterial)].c_str())) {
					for (int n = 0; n < 10; n++) {
						bool is_selected = static_cast<int>(colliderWorkshop.defaultSoundMaterial) == n;
						if (ImGui::Selectable(soundMaterialNames[n].c_str(), is_selected)) {
							colliderWorkshop.defaultSoundMaterial = static_cast<SoundMaterial>(n);
						}
						if (is_selected) {
							ImGui::SetItemDefaultFocus();
						}
					}
					ImGui::EndCombo();
				}
			}

			ImGui::PopItemFlag();
		}
		ImGui::End();
		if (ImGui::Begin("Inspector")) {
			ImGui::PushItemFlag(ImGuiItemFlags_NoTabStop, true);
			if (!colliderWorkshop.sprites.empty() && viewport.currentSprite >= 0 && viewport.currentSprite < static_cast<int>(colliderWorkshop.sprites.size())) {
				Sprite& sprite = colliderWorkshop.sprites[viewport.currentSprite];

				int objectCount = static_cast<int>(sprite.objectPaths.size());
				std::string plural = "s";
				if (objectCount == 1) {
					plural = "";
				}
				ImGui::Text(
					"Sprite %d/%d: %d object%s (%s)",
					viewport.currentSprite + 1,
					static_cast<int>(colliderWorkshop.sprites.size()),
					objectCount,
					plural.c_str(),
					sprite.texturePath.string().c_str());

				if (ImGui::Button("Remove colliders")) {
					sprite.colliders.clear();
				}
				ImGui::SameLine();
				if (ImGui::Button("Remove current collider")) {
					if (viewport.selectedPolygon >= 0 && viewport.selectedPolygon < static_cast<int>(sprite.colliders.size())) {
						sprite.colliders.erase(sprite.colliders.begin() + viewport.selectedPolygon);
						if (viewport.selectedPolygon > 0 || sprite.colliders.empty()) {
							viewport.selectedPolygon--;
						}
					}
				}
				if (!sprite.colliders.empty()) {
					Collider& collider = sprite.colliders[viewport.selectedPolygon];
					ImGui::Text(
						"Collider %d/%d: %d points",
						viewport.selectedPolygon + 1,
						static_cast<int>(sprite.colliders.size()),
						static_cast<int>(collider.points.size()));

					ImGui::SeparatorText("Physics Material");
					if (ImGui::BeginTable("PhysicsMaterialsTable", 3, ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg)) {
						ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoHide);
						ImGui::TableSetupColumn("Friction", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoHide);
						ImGui::TableSetupColumn("Bounciness", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoHide);

						ImGui::TableHeadersRow();

						int n = 0;
						for (const auto& it : physicsMaterials) {
							const PhysicsMaterial2D& mat = it.second;
							ImGui::TableNextRow();

							ImGui::PushID(std::to_string(n).c_str());

							ImGui::TableSetColumnIndex(0);
							bool is_selected = it.first == collider.physicsMaterialAssetPath;
							if (ImGui::Selectable(mat.name.c_str(), is_selected, ImGuiSelectableFlags_SpanAllColumns)) {
								collider.physicsMaterialAssetPath = it.first;

							}
							if (is_selected) {
								ImGui::SetItemDefaultFocus();
							}

							ImGui::TableSetColumnIndex(1);
							std::string frictionString = std::format("{:.2f}", mat.friction);
							ImGui::Text("%s", frictionString.c_str());

							ImGui::TableSetColumnIndex(2);
							std::string bouncinessString = std::format("{:.2f}", mat.bounciness);
							ImGui::Text("%s", bouncinessString.c_str());

							ImGui::PopID();
							n++;
						}
					}
					ImGui::EndTable();

					ImGui::SeparatorText("Hit Sound");

					ImVec2 availableRegion = ImGui::GetContentRegionAvail();
					// hit sound select
					ImGui::BeginChild("RegularHitSound", ImVec2(availableRegion.x / 2.f - 5.f, 400.f), ImGuiChildFlags_Borders);
					for (int n = 0; n < 10; n++) {
						bool is_selected = !collider.isCustomHitSound && static_cast<int>(collider.soundMaterial) == n;
						if (ImGui::Selectable(soundMaterialNames[n].c_str(), is_selected)) {
							collider.soundMaterial = static_cast<SoundMaterial>(n);
							collider.isCustomHitSound = false;

							// check if hit sounds array is too small, it should always be 10
							if (n < static_cast<int>(hitSounds.size()) && colliderWorkshop.playHitSounds) {
								HitSound& hs = hitSounds[n];
								std::uniform_int_distribution<std::mt19937::result_type> hitTypeDist(0, 2);
								std::uniform_int_distribution<std::mt19937::result_type> hardHitDist(0, hs.hardHits.size() - 1);
								std::uniform_int_distribution<std::mt19937::result_type> hitDist    (0, hs.hits.size() - 1);
								std::uniform_int_distribution<std::mt19937::result_type> scrapeDist (0, hs.scrapes.size() - 1);
								HitType choice = colliderWorkshop.onlyHardHits ? HitType::hardHit : static_cast<HitType>(hitTypeDist(rng));
								if (choice == HitType::hardHit && !hs.hardHits.empty()) {
									ma_sound_start(hs.hardHits[hardHitDist(rng)].sound);
								}
								if (choice == HitType::hit && !hs.hits.empty()) {
									ma_sound_start(hs.hits[hitDist(rng)].sound);
								}
								if (choice == HitType::scrape && !hs.scrapes.empty()) {
									ma_sound_start(hs.scrapes[scrapeDist(rng)].sound);
								}
							}
						}
						if (is_selected) {
							ImGui::SetItemDefaultFocus();
						}
					}
					ImGui::EndChild();
					ImGui::SameLine();
					ImGui::BeginChild("CustomHitSound", ImVec2(availableRegion.x / 2.f - 5.f, 400.f), ImGuiChildFlags_Borders);
					ImGui::Checkbox("Is solid", &collider.isSolid);
					int n = 0;
					for (const CustomHitSound& customHitSound : customHitSounds) {
						bool is_selected = collider.isCustomHitSound && customHitSound.name == collider.customHitSoundName;
						if (ImGui::Selectable((customHitSound.name + "##" + std::to_string(n)).c_str(), is_selected)) {
							collider.customHitSoundName = customHitSound.name;
							collider.isCustomHitSound = true;
							if (colliderWorkshop.playHitSounds) {
								std::uniform_int_distribution<std::mt19937::result_type> hitTypeDist(0,2);
								std::uniform_int_distribution<std::mt19937::result_type> hardHitDist(0, customHitSound.hardHits.size() - 1);
								std::uniform_int_distribution<std::mt19937::result_type> hitDist    (0,customHitSound.hits.size() - 1);
								std::uniform_int_distribution<std::mt19937::result_type> scrapeDist (0,customHitSound.scrapes.size() - 1);
								HitType choice = colliderWorkshop.onlyHardHits ? HitType::hardHit : static_cast<HitType>(hitTypeDist(rng));
								if (choice == HitType::hardHit && !customHitSound.hardHits.empty()) {
									ma_sound_start(customHitSound.hardHits[hardHitDist(rng)]);
								}
								if (choice == HitType::hit && !customHitSound.hits.empty()) {
									ma_sound_start(customHitSound.hits[hitDist(rng)]);
								}
								if (choice == HitType::scrape && !customHitSound.scrapes.empty()) {
									ma_sound_start(customHitSound.scrapes[scrapeDist(rng)]);
								}
							}
						}
						if (is_selected) {
							ImGui::SetItemDefaultFocus();
						}
						n++;
					}
					ImGui::EndChild();

					ImGui::SeparatorText("Hit Color");
					float hitColor[3] = {static_cast<float>(collider.r) / 255.f, static_cast<float>(collider.g) / 255.f, static_cast<float>(collider.b) / 255.f};
					ImGui::ColorEdit3("", hitColor);
					collider.r = static_cast<uint8_t>(hitColor[0] * 255.f);
					collider.g = static_cast<uint8_t>(hitColor[1] * 255.f);
					collider.b = static_cast<uint8_t>(hitColor[2] * 255.f);
				}
			}
			ImGui::PopItemFlag();
		}
		ImGui::End();
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		// deselect imgui window
		if ((ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1) || ImGui::IsMouseClicked(2)) && !ImGui::IsAnyItemHovered() && !ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow)) {
			ImGui::SetWindowFocus(nullptr);
		}

		// final stuff
		glfwSwapBuffers(window);
	}

	for (CustomHitSound& chs : customHitSounds) {
		for (ma_sound* sound : chs.hardHits) {
			ma_sound_uninit(sound);
		}
		for (ma_sound* sound : chs.hits) {
			ma_sound_uninit(sound);
		}
		for (ma_sound* sound : chs.scrapes) {
			ma_sound_uninit(sound);
		}
	}
	for (HitSound& hs : hitSounds) {
		for (SoundWithDecoder& sound : hs.hardHits) {
			ma_sound_uninit(sound.sound);
			ma_decoder_uninit(sound.decoder);
		}
		for (SoundWithDecoder& sound : hs.hits) {
			ma_sound_uninit(sound.sound);
			ma_decoder_uninit(sound.decoder);
		}
		for (SoundWithDecoder& sound : hs.scrapes) {
			ma_sound_uninit(sound.sound);
			ma_decoder_uninit(sound.decoder);
		}
	}
	ma_engine_uninit(&engine);

	// destroy cursors
	glfwDestroyCursor(arrowCursor);
	glfwDestroyCursor(handCursor);

	glfwTerminate();

	return 0;
}
