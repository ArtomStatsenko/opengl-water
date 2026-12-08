// R is elevation. G and B store velocities at the right and far faces of the cell.
uniform sampler2D state;
uniform vec2 delta;
uniform vec2 acceleration; // Effective gravity in the pool's local x/y plane.
uniform vec3 oldCenter, newCenter;
uniform float radius, dt;
in vec2 coord;

float normalSlip(vec2 offset, vec2 relative, float centerY, float radius, float spacing, float dt, int axis, vec3 bow) {
  // The sphere constrains relative normal motion; tangential motion remains free.
  float distanceSquared = dot(offset, offset);
  vec2 n = offset * inversesqrt(max(distanceSquared, .000001));
  float fraction = obstruction(offset, centerY, radius, spacing) * surfaceCoupling(offset, bow);
  float side = min(1., distanceSquared/(radius*radius));
  return n[axis] * dot(relative, n) * (1.-exp(-28.*dt*fraction*side));
}

void main() {
  vec4 cell = texture(state, coord);
  float spacing = 2.*delta.x;
  vec2 grad = vec2(texture(state, coord + vec2(delta.x,0)).r,
                   texture(state, coord + vec2(0,delta.y)).r) - cell.r;
  // Backtrace each component from its own staggered face.
  vec2 xFace = vec2(cell.g, texture(state, coord + vec2(.5,-.5)*delta).b);
  vec2 zFace = vec2(texture(state, coord + vec2(-.5,.5)*delta).g, cell.b);
  vec2 velocity = vec2(texture(state, coord - .5*dt*xFace).g,
                       texture(state, coord - .5*dt*zFace).b);
  velocity = velocity * exp(-.55*dt) + (acceleration.y*dt/spacing)*grad;
  velocity.x += acceleration.x * dt;

  vec2 p = 2.*coord-1.;
  vec3 center = .5*(oldCenter + newCenter);
  vec2 offset = p-center.xz;
  vec2 body = transportVelocity(oldCenter,newCenter,dt,radius);
  vec3 bow = bowDirection(body,radius);
  velocity.x += normalSlip(offset + vec2(.5*spacing,0), body-vec2(velocity.x,xFace.y),
                           center.y,radius,spacing,dt,0,bow);
  velocity.y += normalSlip(offset + vec2(0,.5*spacing), body-vec2(zFace.x,velocity.y),
                           center.y,radius,spacing,dt,1,bow);
  if(coord.x>1.-delta.x)velocity.x=0.;
  if(coord.y>1.-delta.y)velocity.y=0.;

  float verticalDisplacement = layerDepth * (obstruction(offset,newCenter.y,radius,spacing)
                                           - obstruction(offset,oldCenter.y,radius,spacing));
  color = vec4(cell.r + verticalDisplacement, velocity, 0.);
}
