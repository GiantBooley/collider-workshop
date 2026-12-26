#version 330 core
out vec4 FragColor;

in vec2 texcoord;

uniform vec4 color;
uniform float width;

void main() {
	float x = (texcoord.x - 0.5) * width;
	float alpha = clamp(width * 0.5 - abs(x), 0.0, 1.0);
	vec4 col = vec4(color.rgb, color.a * alpha);
	FragColor = col;
}
