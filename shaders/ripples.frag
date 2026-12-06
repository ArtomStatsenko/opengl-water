// Linear gravity-wave detail on a reflecting square. R = elevation; G = vertical velocity.
uniform sampler2D fineState;
uniform vec2 delta;
uniform vec3 oldCenter, newCenter;
uniform float radius, dt, wakePulse;
in vec2 coord;

float level(vec2 p) { return texture(fineState, p).r; }

float laplacian(float h, float cells) {
    vec2 x=vec2(cells*delta.x,0), z=vec2(0,cells*delta.y);
    float axes=level(coord+x)+level(coord-x)+level(coord+z)+level(coord-z)-4.*h;
    float corners=level(coord+x+z)+level(coord+x-z)+level(coord-x+z)+level(coord-x-z)-4.*h;
    float distance=2.*x.x;
    return ((2./3.)*axes+corners/6.)/(distance*distance);
}

vec2 rimFlux(vec2 offset, vec3 motion, float contactRadius, vec2 heading, vec3 bow) {
    float distance=length(offset);
    vec2 normal=offset/max(distance,.00001);
    float width=2.7*(2.*delta.x);
    float t=(distance-contactRadius)/width;
    float drive=dot(motion.xz,normal)*surfaceCoupling(offset,bow)-.55*motion.y;
    float load=max(drive,0.) + .28*min(drive,0.);
    float aft = max(0., -dot(normal, heading));
    float flank = dot(normal, vec2(-heading.y, heading.x));
    load += wakePulse * aft * flank * dot(motion.xz, heading);
    return .20*load*normal*exp(-t*t)*smoothstep(width,3.*width,contactRadius);
}

void main() {
    vec2 w=texture(fineState,coord).rg;
    // Positive stencil weights fitted to omega^2 = 7 k tanh(.18 k) in scene units.
    float a=.08190254*laplacian(w.x,3.) + .04434086*laplacian(w.x,6.)
           +.13722822*laplacian(w.x,12.) + .27936892*laplacian(w.x,24.)
           +.31380704*laplacian(w.x,40.) + .38466536*laplacian(w.x,64.);
    vec3 center=.5*(oldCenter+newCenter);
    vec3 motion=(newCenter-oldCenter)/dt;
    motion*=min(1.,2.6/max(length(motion),.00001));
    motion.xz *= wakeStrength(motion.xz, radius);
    if(abs(center.y)<radius && dot(motion,motion)>0.){
        vec2 heading = motion.xz / max(length(motion.xz), .00001);
        vec3 bow = bowDirection(motion.xz,radius);
        float contactRadius=sqrt(max(0.,radius*radius-center.y*center.y));
        vec2 p=2.*coord-1.-center.xz;
        float right=rimFlux(p+vec2(delta.x,0),motion,contactRadius,heading,bow).x;
        float left=rimFlux(p-vec2(delta.x,0),motion,contactRadius,heading,bow).x;
        float farZ=rimFlux(p+vec2(0,delta.y),motion,contactRadius,heading,bow).y;
        float nearZ=rimFlux(p-vec2(0,delta.y),motion,contactRadius,heading,bow).y;
        if(coord.x<delta.x)left=0.;
        if(coord.x>1.-delta.x)right=0.;
        if(coord.y<delta.y)nearZ=0.;
        if(coord.y>1.-delta.y)farZ=0.;
        a-=(right-left+farZ-nearZ)/(2.*delta.x);
    }
    float v=(w.y+dt*a)*exp(-.95*dt);
    color=vec4(w.x+dt*v,v,0,0);
}
