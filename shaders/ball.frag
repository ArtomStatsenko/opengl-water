in vec3 position;
void main() {
  color = vec4(getSphereColor(position), 1.0);
  vec4 info = texture(water, position.xz * 0.5 + 0.5);
  if (position.y < info.r) {
    color.rgb *= underwaterColor * 1.2;
  }
}
