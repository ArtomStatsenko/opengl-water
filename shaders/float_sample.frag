uniform sampler2D state, fineState;
uniform vec2 delta, centerXZ;
uniform float radius;

void main() {
  const vec2 rim[8] = vec2[8](vec2(1,0), vec2(.7071,.7071), vec2(0,1), vec2(-.7071,.7071),
                              vec2(-1,0), vec2(-.7071,-.7071), vec2(0,-1), vec2(.7071,-.7071));
  vec3 sum = vec3(0);
  for (int i=0; i<8; ++i) {
    // Sample the surrounding water, just outside the sphere's obstruction.
    vec2 p = .5*(centerXZ + 1. + radius*rim[i]) + rim[i]*delta;
    float height = texture(state,p).r + texture(fineState,p).r;
    float vx = texture(state,p - vec2(.5*delta.x,0)).g;
    float vz = texture(state,p - vec2(0,.5*delta.y)).b;
    sum += vec3(vx,height,vz);
  }
  color = vec4(sum/8., 0);
}
