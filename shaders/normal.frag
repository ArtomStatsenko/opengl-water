uniform sampler2D state, fineState;
uniform vec2 delta;
in vec2 coord;
float heightAt(vec2 p) { return texture(state,p).r + texture(fineState,p).r; }
void main() {
    vec4 info=texture(state,coord);
    info.r+=texture(fineState,coord).r;
    // Grid coordinates span two world units. Center the slope on this vertex.
    float slopeX = (heightAt(coord + vec2(delta.x, 0)) - heightAt(coord - vec2(delta.x, 0))) / (4.0 * delta.x);
    float slopeZ = (heightAt(coord + vec2(0, delta.y)) - heightAt(coord - vec2(0, delta.y))) / (4.0 * delta.y);
    info.ba = normalize(vec3(-slopeX, 1.0, -slopeZ)).xz;
    color = info;
}
