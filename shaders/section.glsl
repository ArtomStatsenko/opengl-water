// Effective fraction of a water column blocked by the submerged chord.
// The active layer has the same effective depth as the surface-wave solver.
const float layerDepth = .18;
float obstruction(vec2 offset, float centerY, float radius, float spacing) {
    float gap = radius*radius - dot(offset, offset);
    float halfChord = sqrt(max(0., gap)) * smoothstep(0., 2.*radius*spacing, gap);
    float top = min(0., centerY + halfChord);
    float bottom = max(-1., centerY - halfChord);
    if (top <= bottom) return 0.;
    return (exp(top/layerDepth) - exp(bottom/layerDepth)) / (1. - exp(-1./layerDepth));
}
// A slow horizontal tow disturbs the surface only weakly (KAUST, Fig. 3a).
float wakeStrength(vec2 velocity, float radius) {
    float froudeSquared = dot(velocity, velocity) / (7.0 * radius);
    return mix(0.22, 1.0, smoothstep(0.12, 1.0, froudeSquared));
}
vec2 transportVelocity(vec3 previous, vec3 next, float dt, float radius) {
    vec2 v = (next.xz - previous.xz) / dt;
    v *= min(1., 2.6/max(length(v), .00001));
    return v * wakeStrength(v, radius);
}

// During a fast tow more of the flow at the nose passes under the sphere.
// The shoulders still drive the surface, leaving two waves trailing the waterline.
vec3 bowDirection(vec2 velocity, float radius) {
    float speed2 = dot(velocity, velocity);
    return vec3(velocity * inversesqrt(max(speed2, .000001)) / radius,
                smoothstep(.08, .60, speed2 / (7. * radius)));
}
float surfaceCoupling(vec2 offset, vec3 bow) {
    float along = dot(offset, bow.xy);
    float across = abs(dot(offset, vec2(-bow.y, bow.x)));
    float front = mix(.72, .92, smoothstep(-.65, .45, along));
    float nose = 1. - .80 * smoothstep(.38, .87, across);
    return 1. - bow.z * front * nose;
}
