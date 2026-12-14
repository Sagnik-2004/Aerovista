> Reference notes: equations and original trainer/loader examples are retained.
> Current fleet parameters and rendering policies are described in the README,
> configuration files and architecture notes.

# Stage 10 airport update

The hangar is now hollow. SurfaceWorld tests swept contacts against the same seven wall/header/roof boxes used for rendering. The hangar floor and added taxiway are apron surfaces at Y=0.015 m. Their geometry has the same top height. The west door opening is wide enough for both the bundled imported aircraft and procedural fallback. The existing tail-contact correction remains active during takeoff.

# Stage 9 tail-contact correction

The generic wheel and airframe system below now includes a separate conservative tail-support envelope for the bundled imported aircraft. Gentle tail contact contributes a normal reaction and limits nose-up rotation. Hard tail impact still crashes. Wheel telemetry remains separate from tail support. See takeoff_clearance.md for coordinates and the measured mesh regression.

# Stage 5 ground physics

The goal is a small explainable aircraft ground model, using the same rigid
body as the airborne model. No external physics engine is linked. Ground
response is solved at at most 1/240-second substeps, after aerodynamic/engine/
gravity integration. The default application remains 120 Hz with two substeps.

## Authoritative world surfaces

SurfaceWorld wraps the exact Terrain.sample query for the selected Low/High
heightfield. It adds the visible runway's top plane (Y=.01, |X|<=11, |Z|<=260),
apron top (Y=.015, X=12..50, Z=-5..85) and sea plane Y=-8. Outside the terrain
but within the known water extent, the sea is used rather than a fictional
clamped terrain extension. Airport geometry is not rebuilt or lengthened.

A segment-versus-expanded-box query conservatively represents the visible
hangar, including the roof. Sweeping body probes between consecutive physical
poses catches fast translations through that box. Terrain is sampled per body/
wheel point at each small substep. There is no general continuous collision
system for arbitrary imported geometry or exact rotating swept wing volumes.
Small lamps, paint thickness and detailed future objects are not separate colliders.

## Wheel positions and frames

Graphics/body axes remain +X right, +Y up, -Z forward. The quaternion maps body
to world. Main tyre bottom points are (-1.05,-1.095,.30) and
(1.05,-1.095,.30); nose tyre bottom is (0,-1.095,-1.9), in body metres. These
match the extended procedural wheels; the nose wheel's visual height is adjusted
to put all three tyres on one flat surface. Contact is enabled only when gear
fraction exceeds .97. This is rigid extended gear, not simulated oleo struts.

For each point, world arm r=Q*bodyPoint and point velocity is
v_contact=v_world + cross(Q*omega_body,r). The local surface supplies height
and its geometric normal n. A narrow .025 m contact band supports stable
constraints at small separations. Normal closing speed above 5 m/s is classified
as a hard landing. The threshold is a teaching choice, not a certified limit.

## Sequential impulse solve

For an impulse J at arm r:

    v_world += J / mass
    omega_body += conjugate(Q) * I_world_inverse(cross(r,J))
    I_world_inverse(a) = Q * ((conjugate(Q)*a) / inertia_diagonal)

The effective inverse mass along direction d is:

    K = 1/mass + dot(d, cross(I_world_inverse(cross(r,d)), r))

Twelve projected Gauss-Seidel passes solve each active wheel. Accumulated normal
impulse jn is clamped nonnegative so the ground can push but never pull. The
normal-velocity correction uses (targetNormalVelocity-currentNormalVelocity)/K.
A small penetration bias (.15 times excess depth divided by dt, capped at
.3 m/s) and a bounded residual positional correction address numerical sinking.
There is no bounce restitution at these landing speeds. This avoids modelling
an aircraft tyre as a springy ball. Touchdown reactions can be impulsive;
real strut compliance and tyre deformation are not implemented.

The wheel forward axis is the aircraft forward projected onto the contact
plane; its side axis is perpendicular in that plane. The nose forward axis
also includes steering. Tangential impulses oppose forward/side slip. They are
clamped by normal impulse and coefficients, then projected onto a friction
ellipse to avoid exceeding combined tyre grip. Main-wheel longitudinal grip
increases with brakes; nose-wheel friction supplies steering reaction.

| Constant | Hard airport surface | Terrain |
|---|---:|---:|
| Tyre lateral/braking coefficient | .75 | .45 |
| Unbraked rolling coefficient | .015 | .055 |
| Main longitudinal coefficient | rolling + brake*tyre coefficient | same formula |
| Nose longitudinal coefficient | rolling | rolling |

Parking brake selects full main-wheel brake continuously. H/mouse hold selects
service brake; releasing it removes the brake target. Static friction can hold
an idle aircraft, including on modest slopes. Grip is finite: parking brakes
are not a world-space position lock, and high loads/steep slopes can cause slip.
The rigid body's pitch/roll/yaw are never reset to level on touchdown.

Steering target is pilot rudder input * 28/(1+groundSpeed^2/144) degrees, filtered
with an 8/s response. Lower steering authority at high speed reduces sudden
nose-wheel turns. Steering produces tyre forces/moments, not a direct heading
edit. Q/E also retain their aerodynamic rudder moment in flight.

## Shared systems and visual animation

FlightSimulation owns the authoritative gear/flap fractions. Gear uses an
exponential 2.5/s response and flaps 4/s toward detents 0, .5, 1. Retraction is
inhibited when the previous solved step has weight on wheels. Aircraft visual
hinges receive these same fractions; actual fractions feed drag/lift. Surfaces
use the existing FlightDynamics filtered controls. Wheel spin follows signed
ground-forward travel; a separate nose steering node rotates the nose wheel.
These are visual wheel angles, not a wheel rotational-inertia/anti-skid model.

Engine, throttle, gravity and aerodynamic forces remain the Stage 4 model.
Engine off produces zero thrust. Idle throttle is not reverse thrust. There
is no fuel/startup/mixture/propeller-torque simulation. Normal-G telemetry adds
the solved contact reaction projected onto body up, rather than displaying zero
load for a parked aircraft. Very low-speed AoA/beta are displayed as zero;
raw CSV angles should not be interpreted as meaningful flight data near rest.

## Events, crash and reset

Contact count and reaction describe the current solve. A takeoff event requires
clearance above 3 m for .4 s, avoiding counts from tiny wheel chatter. A landing
event follows a genuinely airborne period and subsequent loaded wheel contact.
An airborne scenario begins already airborne and does not invent a takeoff count.
Starting/respawning resets counters; a continuous complete circuit records one
takeoff and one landing. Small ground contact gaps do not count as a new flight.

Eight approximate airframe probes cover belly, nose, tail, wing tips, canopy,
fin and centre. A probe reaching surface clearance .1 m, wheel water contact,
hangar sweep or excessive wheel-impact closing speed triggers a crash. The
last safe physical pose/time is retained and integration stops. Application
pauses, displays/logs the reason and records a crash sample. R rebuilds a clean
scenario with engine/throttle/gear/flaps/brakes/servos/counters/camera reset.
Environment time is retained. No crash debris, smoke, damage mesh or visual
explosion is implied. High translation sampling and rotational-probe coverage
are finite approximations, not complete mesh collision guarantees.

The exercise boundary remains separate from crashes. It stops outside horizontal
|X|/|Z|=4800 or above 6000 m MSL. M pose lab bypasses physical motion for graphics
inspection; those manual transforms cannot be used to establish a landing test.

## Repeatable complete loop

CircuitPilot is a separate optional feedback controller. Its outputs are the
same FlightInputs/GroundControls used by manual flight. It uses short-field
flaps, rotates after gaining airspeed, departs north into an early right turn,
flies the east/south circuit, captures the runway centreline, follows a descending
approach, flares and applies brakes. Roll/pitch feedback controls moments;
altitude/speed errors set targets, with aerodynamic/thrust feed-forward terms.
Waypoint switching changes control targets only. It never sets aircraft position,
orientation, velocity or elapsed time. It is a repeatable calm-weather regression
demo, not a general autopilot or obstacle avoidance planner.

RunwayCheck shares exactly the simulation, world surfaces, actuators and pilot
with the GUI. It asserts an airborne climb, one takeoff, one landing, no crash,
wheel support, runway location and final ground speed <.15 m/s, all in a single
unreset trace. Both Low and High terrain are tested. The full GUI check also
rendered the entire circuit, rather than showing only independent spawns.

Conceptual study reference: [Box2D simulation documentation](https://box2d.org/documentation/md_simulation.html)
explains constraint impulses and friction/restitution. Our solver is local 3D
code for this aircraft; Box2D is not embedded or used as a dependency. The
existing airborne equations/references remain in flight_physics.md.
