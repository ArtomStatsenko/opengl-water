uniform sampler2D state;
uniform vec2 delta;
in vec2 coord;
void main() {
  /* get vertex info */
  vec4 info = texture(state, coord);

  /* update the normal */
  vec3 dx = vec3(delta.x, texture(state, vec2(coord.x + delta.x, coord.y)).r - info.r, 0.0);
  vec3 dy = vec3(0.0, texture(state, vec2(coord.x, coord.y + delta.y)).r - info.r, delta.y);
  info.ba = normalize(cross(dy, dx)).xz;

  color = info;
}
