const float PI = 3.141592653589793;
uniform sampler2D state;
uniform vec2 center;
uniform float radius;
uniform float strength;
in vec2 coord;
void main() {
  /* get vertex info */
  vec4 info = texture(state, coord);

  /* add the drop to the height */
  float drop = max(0.0, 1.0 - length(center * 0.5 + 0.5 - coord) / radius);
  drop = 0.5 - cos(drop * PI) * 0.5;
  info.r += drop * strength;

  color = info;
}
