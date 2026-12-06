uniform sampler2D state;
uniform vec2 delta;
uniform float dt, radius;
uniform vec3 oldCenter, newCenter;
in vec2 coord;

void main() {
  vec2 dx=vec2(delta.x,0.), dz=vec2(0.,delta.y);
  vec4 cell=texture(state,coord), left=texture(state,coord-dx), nearCell=texture(state,coord-dz);
  vec3 center=.5*(oldCenter+newCenter);
  vec2 p=2.*coord-1.-center.xz, body=transportVelocity(oldCenter,newCenter,dt,radius);
  float spacing=2.*delta.x;
  vec3 bow=bowDirection(body,radius);
  // Moving-solid volume flux and free water flux share the same face for adjacent cells.
  float right=mix(cell.g,body.x,obstruction(p+dx,center.y,radius,spacing)*surfaceCoupling(p+dx,bow));
  float leftFlux=mix(left.g,body.x,obstruction(p-dx,center.y,radius,spacing)*surfaceCoupling(p-dx,bow));
  float farFlux=mix(cell.b,body.y,obstruction(p+dz,center.y,radius,spacing)*surfaceCoupling(p+dz,bow));
  float nearFlux=mix(nearCell.b,body.y,obstruction(p-dz,center.y,radius,spacing)*surfaceCoupling(p-dz,bow));
  if(coord.x<delta.x) leftFlux=0.;
  if(coord.y<delta.y) nearFlux=0.;
  if(coord.x>1.-delta.x) right=0.;
  if(coord.y>1.-delta.y) farFlux=0.;
  float divergence=(right-leftFlux+farFlux-nearFlux)/spacing;
  vec4 differences=vec4(left.r,nearCell.r,texture(state,coord+dx).r,texture(state,coord+dz).r)-cell.r;
  // Redistribute only excess slope, equally and oppositely across each shared edge.
  vec4 excess=sign(differences)*max(abs(differences)-1.1*(2.*delta.x),0.);
  float elevation=cell.r - dt*layerDepth*divergence + min(.05,9.*dt)*dot(excess,vec4(1.));
  color=vec4(elevation,cell.gb,0.);
}
