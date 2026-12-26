#version 330 core
out vec4 FragColor;

in vec2 texcoord;

uniform vec4 color;
uniform float radius;

void main() {
	float dist = distance(texcoord, vec2(0.5, 0.5));
	if (dist > 0.5) {
		discard;
	}
	float x = dist * 2.0 * radius;
	float alpha = clamp(radius - abs(x), 0.0, 1.0);
	vec4 col = vec4(color.rgb, color.a * alpha);

	FragColor = col;
}
