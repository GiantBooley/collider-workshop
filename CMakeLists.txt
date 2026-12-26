cmake_minimum_required(VERSION 3.21)
project(ColliderWorkshop)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# embedding files
set(B_PRODUCTION_MODE ON)
include(FetchContent)
FetchContent_Declare(
	battery-embed
	GIT_REPOSITORY https://github.com/batterycenter/embed.git
	GIT_TAG        v1.2.19
)
FetchContent_MakeAvailable(battery-embed)

# =================== libraries ==================

# find OpenGL and GLAD
set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)

add_library(glad STATIC lib/glad/src/gl.c)

# glfw
find_package(glfw3 REQUIRED)

#imgui
add_library(imgui STATIC
	lib/imgui/src/imgui.cpp
	lib/imgui/src/imgui_draw.cpp
	lib/imgui/src/imgui_impl_glfw.cpp
	lib/imgui/src/imgui_impl_opengl3.cpp
	lib/imgui/src/imgui_tables.cpp
	lib/imgui/src/imgui_widgets.cpp
)

# stb
add_library(stb STATIC
	lib/stb/src/stb.cpp
)


# find Eigen3
find_package(Eigen3 REQUIRED NO_MODULE)

# include
include_directories(
	include
	lib/glad/include
	lib/imgui/include
	lib/stb/include
	lib/miniaudio/include
)

# create executable
add_executable(ColliderWorkshop
	src/collider.cpp
	src/collider.hpp
	src/IImageData.hpp
	src/ImageData.hpp
	src/ImageData.tpp
	src/main.cpp
	src/math.cpp
	src/math.hpp
	src/sprite.cpp
	src/sprite.hpp
	src/viewport.hpp
	src/collider_workshop.hpp
	src/shader.cpp
	src/shader.hpp
	src/viewport.cpp
	src/viewport.hpp
	src/rendering_framebuffer.cpp
	src/rendering_framebuffer.hpp
	src/config.cpp
	src/config.hpp
	src/audio.cpp
)
target_include_directories(ColliderWorkshop PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_directories(ColliderWorkshop PRIVATE ${CMAKE_SOURCE_DIR}/windowslib)


target_link_libraries(ColliderWorkshop
	Eigen3::Eigen
	glad
	OpenGL::GL
	imgui
	stb
	pthread
	m
)
if (WIN32)
	target_link_libraries(ColliderWorkshop
		glfw3
		opengl32
		gdi32
		user32
		kernel32
		onecore
	)
else()
	target_link_libraries(ColliderWorkshop
		glfw
		dl
	)
endif()

# ===================== file embeds ===================

# shaders
b_embed(ColliderWorkshop resources/circle.glsl)
b_embed(ColliderWorkshop resources/fragment.glsl)
b_embed(ColliderWorkshop resources/line.glsl)
b_embed(ColliderWorkshop resources/vertex.glsl)
# font
b_embed(ColliderWorkshop resources/Farro-Regular.ttf)
# hit sounds
# cardboard
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hardhit_cardboardb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hardhit_cardboardb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hardhit_cardboardb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hardhit_cardboardb_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hit_cardboardb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hit_cardboardb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hit_cardboardb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hit_cardboardb_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/hit_cardboardb_5.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/scrape_cardboardb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/scrape_cardboardb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/scrape_cardboardb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/cardboardb/scrape_cardboardb_4.ogg)
# furniture
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hardhit_fabricb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hardhit_fabricb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hardhit_fabricb_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hardhit_fabricb_5.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hit_fabricb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hit_fabricb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hit_fabricb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hit_fabricb_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/hit_fabricb_5.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/scrape_fabricb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/scrape_fabricb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/scrape_fabricb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/fabricb/scrape_fabricb_4.ogg)
# metal
b_embed(ColliderWorkshop resources/hitsounds/metal/hardhit_metal_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/hardhit_metal_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/hardhit_metal_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/hit_metal_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/hit_metal_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/hit_metal_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/hit_metal_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/scrape_metal_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/scrape_metal_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/scrape_metal_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/metal/scrape_metal_4.ogg)
# plastic
b_embed(ColliderWorkshop resources/hitsounds/plastic/hardhit_plastic_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/hardhit_plastic_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/hardhit_plastic_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/hit_plastic_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/hit_plastic_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/hit_plastic_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/hit_plastic_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/scrape_plastic_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/scrape_plastic_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/scrapes_plastic_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/plastic/scrapes_plastic_4.ogg)
# snake
b_embed(ColliderWorkshop resources/hitsounds/snake/hiss.ogg)
b_embed(ColliderWorkshop resources/hitsounds/snake/rattle1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/snake/rattle2.ogg)
# snow
b_embed(ColliderWorkshop resources/hitsounds/snow/Ice,Impact,Throw,Snowball,Step,Snow,Stalactite,Various12.M.ogg)
b_embed(ColliderWorkshop resources/hitsounds/snow/scrape_snow_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/snow/scrape_snow_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/snow/scrape_snow_3.ogg)
b_embed(ColliderWorkshop "resources/hitsounds/snow/Snow_Impact_Fienup_001_FREE SFX 3.ogg")
b_embed(ColliderWorkshop "resources/hitsounds/snow/Snow_Impact_Fienup_003_FREE SFX 3.ogg")
b_embed(ColliderWorkshop "resources/hitsounds/snow/Snow_Impact_Fienup_015_FREE SFX 3.ogg")
b_embed(ColliderWorkshop "resources/hitsounds/snow/Snow_Impact_Fienup_019_FREE SFX 3.ogg")
# solid metal
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/hardhits_solidmetal_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/hardhits_solidmetal_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/hardhits_solidmetal_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/hits_solidmetal_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/hits_solidmetal_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/hits_solidmetal_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/hits_solidmetal_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/scrapes_solidmetal_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/scrapes_solidmetal_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/scrapes_solidmetal_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/solidmetal/scrapes_solidmetal_4.ogg)
# rock
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hardhit_stoneb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hardhit_stoneb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hardhit_stoneb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hardhit_stoneb_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hardhit_stoneb_5.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hardhit_stoneb_6.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hit_stoneb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hit_stoneb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hit_stoneb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hit_stoneb_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hit_stoneb_5.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hit_stoneb_6.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/hit_stoneb_7.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/scrape_stoneb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/scrape_stoneb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/scrape_stoneb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/stoneb/scrape_stoneb_4.ogg)
# wood
b_embed(ColliderWorkshop resources/hitsounds/woodb/hardhit_woodb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hardhit_woodb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hardhit_woodb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hardhit_woodb_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hit_woodb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hit_woodb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hit_woodb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hit_woodb_4.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hit_woodb_5.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hit_woodb_6.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/hit_woodb_7.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/scrape_woodb_1.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/scrape_woodb_2.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/scrape_woodb_3.ogg)
b_embed(ColliderWorkshop resources/hitsounds/woodb/scrape_woodb_4.ogg)


if (MINGW)
	target_link_options(ColliderWorkshop PRIVATE
		-static-libgcc
		-static-libstdc++
		-static
	)
endif()
