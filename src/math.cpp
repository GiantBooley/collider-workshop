
#include "math.hpp"

int realMod(int a, int b) {
	if (a >= 0) return a % b; else return (b >= 0 ? b : -b) - 1 + (a + 1) % b;
}


float getAbsAngleFromThreePoints(const Eigen::Vector2f& p1, const Eigen::Vector2f& p2, const Eigen::Vector2f& p3) {// p1 is vertex
	return std::abs(std::atan((p3.y() - p1.y()) / (p3.x() - p1.x())) - std::atan((p2.y() - p1.y()) / (p2.x() - p1.x())));
}
float distanceFromPointToLine(const Eigen::Vector2f& point, const Eigen::Vector2f& l1, const Eigen::Vector2f& l2) {
	if (l1.x() == l2.x()) {
		return std::abs(point.x() - l1.x()); // vertical line case
	}
	float slope = (l2.y() - l1.y()) / (l2.x() - l1.x());
	return std::abs(slope * (point.x() - l1.x()) - point.y() + l1.y()) / std::sqrt(slope * slope + 1.f);
}
float getPointProgressAlongLine(const Eigen::Vector2f& point, const Eigen::Vector2f& l1, const Eigen::Vector2f& l2) {
	if (l1.x() == l2.x()) {
		return (point.y() - l1.y()) / (l2.y() - l1.y()); // vertical line case
	}
	float slope = (l2.y() - l1.y()) / (l2.x() - l1.x());
	return ((point.x() + slope * (point.y() - l1.y() + slope * l1.x())) / (slope * slope + 1.f) - l1.x()) / (l2.x() - l1.x());
}
bool lineIntersection(
	const Eigen::Vector2f& p0,
	const Eigen::Vector2f& p1,
	const Eigen::Vector2f& p2,
	const Eigen::Vector2f& p3,
	Eigen::Vector2f& intersection
) {
	Eigen::Vector2f s1, s2;
	s1.x() = p1.x() - p0.x();
	s1.y() = p1.y() - p0.y();
	s2.x() = p3.x() - p2.x();
	s2.y() = p3.y() - p2.y();

	float denom = -s2.x() * s1.y() + s1.x() * s2.y();
	float s = (-s1.y() * (p0.x() - p2.x()) + s1.x() * (p0.y() - p2.y())) / denom;
	float t = (s2.x() * (p0.y() - p2.y()) - s2.y() * (p0.x() - p2.x())) / denom;

	if (s >= 0.f && s <= 1.f && t >= 0.f && t <= 1.f) {
		intersection.x() = p0.x() + t * s1.x();
		intersection.y() = p0.y() + t * s1.y();
		return true;
	}
	return false;
}

// Rect
Rect::Rect(float minX_, float minY_, float maxX_, float maxY_) : minX(minX_), minY(minY_), maxX(maxX_), maxY(maxY_) {}

float Rect::getWidth() const {
	return maxX - minX;
}
float Rect::getHeight() const {
	return maxY - minY;
}

// Vec2i
Vec2i::Vec2i() : x(0), y(0) {}
Vec2i::Vec2i(int x_, int y_) : x(x_), y(y_) {}
Vec2i Vec2i::operator+(const Vec2i& other) const {
	return Vec2i(x + other.x, y + other.y);
}
Vec2i Vec2i::operator-(const Vec2i& other) const {
	return Vec2i(x - other.x, y - other.y);
}
Vec2i Vec2i::operator+(const int& other) const {
	return Vec2i(x + other, y + other);
}
Vec2i Vec2i::operator-(const int& other) const {
	return Vec2i(x - other, y - other);
}

Eigen::Matrix4f createOrthographicProjectionMatrix(float xMin, float xMax, float yMin, float yMax, float zNear, float zFar) {
	// https://en.wikipedia.org/wiki/Orthographic_projection
	Eigen::Matrix4f result = Eigen::Matrix4f::Identity();
	result(0, 0) = 2.f / (xMax - xMin);
	result(0, 3) = -(xMax + xMin) / (xMax - xMin);
	result(1, 1) = 2.f / (yMax - yMin);
	result(1, 3) = -(yMax + yMin) / (yMax - yMin);
	result(2, 2) = -2.f / (zFar - zNear);
	result(2, 3) = -(zFar + zNear) / (zFar - zNear);
	return result;
}
// transforms point from [-1, 1] to [min, max]
Eigen::Matrix4f createOrthographicUnprojectionMatrix(float xMin, float xMax, float yMin, float yMax, float zNear, float zFar) {
	// https://en.wikipedia.org/wiki/Orthographic_projection
	Eigen::Matrix4f result = Eigen::Matrix4f::Identity();
	result(0, 0) = (xMax - xMin) / 2.f;
	result(0, 3) = (xMin + xMax) / 2.f;
	result(1, 1) = (yMax - yMin) / 2.f;
	result(1, 3) = (yMax + yMin) / 2.f;
	result(2, 2) = (zFar - zNear) / -2.f;
	result(2, 3) = -(zFar + zNear) / 2.f;
	return result;
}
