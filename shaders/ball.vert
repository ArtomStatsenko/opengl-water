out vec3 position;
void main() {
  position = sphereCenter + vertex.xyz * sphereRadius;
  gl_Position = mvp * vec4(position, 1.0);
}
