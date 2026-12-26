#ifndef VIEWPORT_HPP
#define VIEWPORT_HPP

#include <Eigen/Dense>
#include "battery/embed.hpp"
#include <imgui.h>

#include "math.hpp"
#include "shader.hpp"
#include "collider_workshop.hpp"

class Viewport {
public:
	Viewport();
	~Viewport();
	void initializeOpenGL();
	void render(int width, int height, ColliderWorkshop & cw, ImGuiIO & io, const Eigen::Vector2f & clipSpaceMouse, double scrollY);

	// visual settings
	float pointRadius = 4.f;
	float lineWidth = 3.f;
	float pointSelectRadius = 16.f;
	float lineSelectDistance = 10.f;
	float clearColor[4];
	float lineColor[4];

	int currentSprite = 0;
	int selectedPolygon = 0;

	// flag
	bool handCursor = false;
private:
	void renderLine(
		const Eigen::Vector2f& start,
		const Eigen::Vector2f& end,
		float width,
		float screenToWorldScale,
		const Eigen::Matrix4f& viewMatrix,
		float r, float g, float b, float a);
	void renderCircle(
		const Eigen::Vector2f& center,
		float radius,
		float screenToWorldScale,
		const Eigen::Matrix4f& viewMatrix,
		float r, float g, float b, float a);

	GLuint spriteProgram;
	GLuint lineProgram;
	GLuint circleProgram;
	GLuint VBO;
	GLuint EBO;
	GLuint VAO;

	Rect viewBounds{-5.f, -5.f, 5.f, 5.f};
	int draggingPoint = -1;
	Eigen::Vector2f draggingPointScreenOffsetFromMouse;
	Eigen::Vector2f polygonSplitStart;
	Eigen::Vector2f polygonSplitEnd;
	bool isDrawingSplitLine = false;
	float panStartWorldMouseX = 0.f;
	float panStartWorldMouseY = 0.f;
	bool isPanning = false;
};

#endif //VIEWPORT_HPP
