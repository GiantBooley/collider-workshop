#ifndef MATH_HPP
#define MATH_HPP

#include <cmath>
#include <Eigen/Dense>

int realMod(int a, int b);

float getAbsAngleFromThreePoints(const Eigen::Vector2f& p1, const Eigen::Vector2f& p2, const Eigen::Vector2f& p3);
float distanceFromPointToLine(const Eigen::Vector2f& point, const Eigen::Vector2f& l1, const Eigen::Vector2f& l2);
float getPointProgressAlongLine(const Eigen::Vector2f& point, const Eigen::Vector2f& l1, const Eigen::Vector2f& l2);
bool lineIntersection(
	const Eigen::Vector2f& p0,
	const Eigen::Vector2f& p1,
	const Eigen::Vector2f& p2,
	const Eigen::Vector2f& p3,
	Eigen::Vector2f& intersection
	);


class Rect {
public:
	float minX, minY, maxX, maxY;

	Rect(float minX_, float minY_, float maxX_, float maxY_);

	float getWidth() const;
	float getHeight() const;
};

class Vec2i {
public:
	int x, y;
	Vec2i();
	Vec2i(int x_, int y_);

	Vec2i operator+(const Vec2i& other) const;
	Vec2i operator-(const Vec2i& other) const;
	Vec2i operator+(const int& other) const;
	Vec2i operator-(const int& other) const;
};

// matrix
Eigen::Matrix4f createOrthographicProjectionMatrix(float xMin, float xMax, float yMin, float yMax, float zNear, float zFar);
// transforms point from [-1, 1] to [min, max]
Eigen::Matrix4f createOrthographicUnprojectionMatrix(float xMin, float xMax, float yMin, float yMax, float zNear, float zFar);

#endif
