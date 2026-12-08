uniform sampler2D state, fineState;
uniform vec2 delta;
uniform vec3 sphereCenter;
uniform float sphereRadius;
in vec2 coord;
float gridHeight(vec2 p) { return texture(state,p).r + texture(fineState,p).r; }
float heightAt(vec2 p) {
    float h = gridHeight(p);
    vec2 center = sphereCenter.xz*.5+.5;
    vec2 d = p-center;
    float r = sphereRadius*.5;
    float chordSquared = r*r-dot(d,d);
    if (chordSquared <= 0.) return h;

    // The wave grid also runs through the solid. Reconstruct the contact surface
    // from the water at both ends of the X and Z chords through this point.
    vec2 span = sqrt(max(vec2(r*r)-d.yx*d.yx,vec2(1e-10)));
    vec2 weight = .5+.5*d/span;
    float alongX = mix(gridHeight(vec2(center.x-span.x,p.y)),
                       gridHeight(vec2(center.x+span.x,p.y)),weight.x);
    float alongZ = mix(gridHeight(vec2(p.x,center.y-span.y)),
                       gridHeight(vec2(p.x,center.y+span.y)),weight.y);
    float exterior = .5*(alongX+alongZ);
    float halfHeight = 2.*sqrt(chordSquared);
    float overlap = min(max(h,exterior)-(sphereCenter.y-halfHeight),
                        (sphereCenter.y+halfHeight)-min(h,exterior));
    return mix(h,exterior,smoothstep(0.,4.*delta.x,overlap));
}
void main() {
    vec4 info=texture(state,coord);
    info.r=heightAt(coord);
    // Grid coordinates span two world units. Center the slope on this vertex.
    float slopeX = (heightAt(coord + vec2(delta.x, 0)) - heightAt(coord - vec2(delta.x, 0))) / (4.0 * delta.x);
    float slopeZ = (heightAt(coord + vec2(0, delta.y)) - heightAt(coord - vec2(0, delta.y))) / (4.0 * delta.y);
    info.ba = normalize(vec3(-slopeX, 1.0, -slopeZ)).xz;
    color = info;
}
