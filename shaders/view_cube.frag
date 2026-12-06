uniform mat4 rotation;
uniform sampler2D labels;
uniform vec3 hover;
in vec2 coord;

void main() {
    vec2 p = (coord-.5)*3.6;
    mat3 viewToWorld = transpose(mat3(rotation));
    vec3 base = viewToWorld*vec3(p,0.);
    vec3 toward = viewToWorld*vec3(0.,0.,1.);
    float depth = 10.;
    int face = 0;
    for (int axis=0; axis<3; ++axis) {
        if (abs(toward[axis]) < .00001) continue;
        float t = (sign(toward[axis])-base[axis])/toward[axis];
        if (t < depth) { depth=t; face=axis; }
    }
    vec3 hit = base + depth*toward;
    if (any(greaterThan(abs(hit),vec3(1.0001)))) discard;

    float side = sign(toward[face]);
    vec2 uv = face==0 ? vec2(-side*hit.z,hit.y) :
              face==1 ? vec2(hit.x,-side*hit.z) : vec2(side*hit.x,hit.y);
    float labelUp = face==1 ? -side*rotation[2].y : rotation[1].y;
    if (labelUp < 0.) uv = -uv;

    vec3 region = sign(hit)*step(vec3(.72001),abs(hit));
    bool hovered = any(notEqual(hover,vec3(0.)));
    vec3 fill = face==1 ? vec3(.46,.52,.55) :
                face==0 ? vec3(.28,.34,.38) : vec3(.35,.41,.45);
    if (hovered) {
        // Reveal the edge and corner targets as the pointer enters the cube.
        vec2 lines = 1.-smoothstep(vec2(0.), max(fwidth(uv),vec2(.012)), abs(abs(uv)-.72));
        fill *= 1.-.24*max(lines.x,lines.y);
        if (all(equal(region,hover))) fill = mix(fill,vec3(.36,.80,.86),.66);
    }
    float edge = max(abs(uv.x),abs(uv.y));
    fill = mix(fill,vec3(.72,.78,.81),.75*smoothstep(.969,1.,edge));
    vec2 textUV = uv/vec2(1.69,.71)+.5;
    if (all(greaterThan(textUV,vec2(0.))) && all(lessThan(textUV,vec2(1.)))) {
        int row = 2*face+(side<0.?1:0);
        vec2 atlas = vec2(textUV.x, (5.-float(row)+textUV.y)/6.);
        fill = mix(fill,vec3(.97,.99,1.),textureLod(labels,atlas,1.).r);
    }
    color = vec4(fill,hovered ? 1. : .90);
}
