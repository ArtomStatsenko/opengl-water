out vec3 position;
void main() {
  position = vertex.xyz;
  position.y = ((1.0 - position.y) * (7.0 / 12.0) - 1.0) * poolHeight;
  gl_Position = mvp * vec4(position, 1.0);
}
