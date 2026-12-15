#version 330 core
in vec2 vCoord;
out vec4 FragColor;

uniform vec2 u_offset;
uniform float u_scale;
uniform int u_iterations;
uniform float u_ratio;

void main() {
    vec2 worldPos = (vCoord - u_offset) / u_scale;
    vec2 p = worldPos + vec2(0.5);

    vec2 current = p;
    int removed_at = u_iterations;

    for (int i = 0; i < u_iterations; i++) {
        float left_bound = (1.0 - u_ratio) / 2.0;
        float right_bound = (1.0 + u_ratio) / 2.0;

        bool x_removed = (current.x > left_bound && current.x < right_bound);
        bool y_removed = (current.y > left_bound && current.y < right_bound);

        if (x_removed || y_removed) {
            removed_at = i;
            break;
        }

        if (current.x < 0.5) {
            current.x = current.x / left_bound;
        } else {
            current.x = (current.x - right_bound) / left_bound;
        }

        if (current.y < 0.5) {
            current.y = current.y / left_bound;
        } else {
            current.y = (current.y - right_bound) / left_bound;
        }
    }

    if (removed_at == u_iterations) {
        FragColor = vec4(0.1, 0.8, 0.9, 1.0);
    } else {
        float t = float(removed_at) / float(u_iterations);
        FragColor = vec4(t * 0.2, t * 0.1, t * 0.3, 1.0);
    }
}