out vec2 coord;
void main() {
  coord = vertex.xy * 0.5 + 0.5;
  gl_Position = vec4(vertex.xyz, 1.0);
}
