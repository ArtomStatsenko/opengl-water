uniform sampler2D water;
out vec3 position;
void main() {
  vec4 info = texture(water, vertex.xy * 0.5 + 0.5);
  position = vertex.xzy;
  position.y += info.r;
  gl_Position = mvp * vec4(position, 1.0);
}
