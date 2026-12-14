> Reference notes: equations and original trainer/loader examples are retained.
> Current fleet parameters and rendering policies are described in the README,
> configuration files and architecture notes.

# Airborne flight foundation retained in Stage 5 — equations and explanation

The implementation is a compact, explainable six-degree-of-freedom teaching
model for a generic single-engine aircraft. Coefficients are illustrative and
editable, not flight-tested data. The model creates motion from forces and
moments; it does not set a target altitude, speed or turn rate during flight.
`FlightDynamics` has no dependency on rendering, terrain or UI APIs.

## Frames, units and state

World axes are +X east, +Y up, -Z north. The aircraft's body axes are +X right,
+Y up, -Z forward. A normalised quaternion Q maps body vectors to world vectors.
This is the graphics convention already used by the aircraft hierarchy, not the
aviation forward/right/down convention. Positive pilot pitch raises the nose
(+body X rotation), positive right roll lowers the right wing (-body Z), and
positive right yaw turns the nose toward the right (-body Y).

State comprises world position r, world velocity v, body angular velocity
omega, body-to-world quaternion Q, filtered surface commands and elapsed
simulation time. Flight state and integration use doubles; rendering receives
float transforms after the fixed step. Inertia is diagonal in the body frame:
Ixx is pitch, Iyy yaw, Izz roll in this convention. Angles in the force equations
are radians; named `*_deg` settings, UI and CSV angular fields use degrees.

World sea level is Y=-8 m. Altitude MSL = r.y - (-8). The default 600 m MSL
spawn therefore has world Y=592 m. AGL = world Y minus max(exact terrain height,
sea level) inside the terrain; outside its grid, only the known water plane is
used. AGL is an elevation query, not an obstacle clearance system.

## Relative airflow

Let w be the uniform air-mass velocity in world axes:

    v_air_world = v - w
    V = length(v_air_world)                          [m/s, TAS]
    v_air_body = conjugate(Q) * v_air_world
    alpha = atan2(-v_air_body.y, -v_air_body.z)       [AoA]
    beta = asin(clamp(v_air_body.x / V, -1, 1))      [sideslip]
    rho = rho0 * exp(-h_MSL / density_height)
    dynamic_pressure = 0.5 * rho * V^2               [Pa]

Atmospheric altitude is bounded to -500..15000 m for the density approximation;
this is an exponential atmosphere, not a full pressure/temperature standard
atmosphere. At very low speed, alpha/beta safely become zero and the forward
axis supplies a finite direction. Dynamic pressure tends to zero naturally.

A constant horizontal wind does not change forces if ground velocity changes
by the same vector. The tests verify this Galilean invariance and the resulting
ground displacement. Wind has no random turbulence, gust spectrum or ground
wind gradient yet. Vertical wind affects ground vertical speed and altitude;
it is not a direct upward force.

## Lift, drag, side force, thrust and weight

Wing aspect ratio AR=b^2/S and induced-drag factor k=1/(pi*e*AR).
In attached flow:

    CL_attached = CL0 + CLalpha * clamp(alpha, -critical, critical)
                  + flap_lift * flap_fraction
    CL_separated = separated_lift * sin(2*alpha)
    stall_blend = smoothstep(critical, critical+transition, abs(alpha))
    CL = mix(CL_attached, CL_separated, stall_blend)
    CD = CD0 + k*CL^2 + flap_drag*flap_fraction + gear_drag*gear_fraction
         + engine_off_windmill_drag
         + stall_drag*sin(alpha)^2*stall_blend + 0.15*beta^2
         + 0.35*smoothstep(70deg, 140deg, abs(alpha))

With body-right R=Q*(1,0,0), body-forward F=Q*(0,0,-1), and airflow unit
vector A=v_air_world/V:

    lift_direction = normalize(cross(R,A))
    lift = lift_direction * dynamic_pressure*S*CL*cos(beta)^2
    drag = -A * dynamic_pressure*S*CD
    side = -R * dynamic_pressure*S*side_force*beta
    thrust = F * throttle * min(static_thrust, efficiency*shaft_power/max(V,15))
             * (rho/rho0)^0.7                       [engine on only]
    weight = (0, -mass*g, 0)
    acceleration_world = (lift+drag+side+thrust+weight)/mass

A degenerate cross product produces zero lift rather than NaN. Lift is
perpendicular to relative velocity; drag always opposes it. Signed CL supports
negative lift. The side term damps lateral motion. Lift is also reduced during
large sideslip. These are approximations for an educational simulator; stall
and extreme backward/inverted flight are not wind-tunnel-calibrated models.

There is no rotation-independent upward lift shortcut. In a bank, the lift
vector acquires a horizontal component and changes the velocity direction.
The wings lose vertical lift unless extra lift is generated. A turn is an
emergent result of translational dynamics, not a direct heading update.

Throttle is a command 0..1, with a power-based propeller model and low-speed
static-thrust limit. Engine off gives exactly zero thrust at any throttle and
adds a small windmilling drag coefficient. There is no RPM/fuel/mixture/torque
engine model. The propeller visual is an animation, not a measured RPM gauge.
Gear and flap fractions come from their animated actuators, so drag/lift changes
follow extension instead of jumping at key press.

## Turning moments and angular motion

The same dynamic pressure drives control authority and aerodynamic damping.
Define pitch rate px=omega.x, right roll rate rr=-omega.z and right yaw rate
yr=-omega.y, using inv2V=1/(2*max(V,10)):

    Cm = pitch_bias - pitch_stability*alpha
         + elevator_power*clamp(filtered_pitch+trim,-1,1)
         - pitch_damping*px*chord*inv2V
         - stall_pitch*stall_blend*sign(alpha)
    Cr = aileron_power*filtered_roll - dihedral*beta
         - roll_damping*rr*span*inv2V
    Cy = rudder_power*filtered_yaw + yaw_stability*beta
         - yaw_damping*yr*span*inv2V - adverse_yaw*filtered_roll
    moment_body = dynamic_pressure*S * (chord*Cm, -span*Cy, -span*Cr)
    omega_dot = inverse(I) * (moment_body - cross(omega, I*omega))

The gyroscopic cross term is included. Angular velocities are not Euler-angle
rates. Pilot controls pass through an exponential servo with 0.12 s default
time constant; this is separate from the later visual hinge smoothing.
At low airspeed, low dynamic pressure reduces control effectiveness naturally.
No automatic bank clamp or artificial auto-level rotation is applied. Stability
and dihedral derivatives may make a bank decay; banked spawn is not an autopilot.

Quaternion propagation uses a body-frame exponential rotation:

    Q_new = normalize(Q_old * angleAxis(length(omega_mid)*dt,
                                        omega_mid/length(omega_mid)))

Body-to-world Q postmultiplies the body rotation. Zero angular speed leaves Q
unchanged. This avoids gimbal lock in the physical orientation, including rolls;
UI pitch/heading/bank are conventional angle readouts and can become ambiguous
near vertical attitudes. The underlying quaternion stays valid.

## Fixed-step numerical method

The default application tick is 1/120 s. Each dynamics step is divided into
substeps no larger than 1/240 s (two per default tick). Position, velocity and
angular velocity use explicit midpoint integration: evaluate acceleration at
the start, construct a half-step state, evaluate forces/moments there, then
advance using that evaluation. Q uses the half-step angular velocity in its
exponential update. The servo is updated exponentially per substep.

`setState` checks finite vectors/time and normalises Q. The step rejects a
negative, non-finite or oversized dt; no ad hoc velocity/position cap disguises
dynamics. The finite world boundary is in Application; Stage 5 ground response is in the
shared FlightSimulation/GroundContact wrapper, outside this airborne module.
Rendering lerps position and slerps the two latest physical orientations.
Cameras and hinges follow that same rendered root. Render frame rate never
becomes the flight integration dt. The bounded catch-up policy from Stage 1
still drops surplus simulation time under severe overload; it does not guarantee
wall-clock real-time operation on an overloaded machine.

## Spawns, trim, stall and gliding

Cruise starts at 600 m MSL, 47 m/s, calm wind and heading north, by default.
A bisection solves alpha for weight support including thrust's vertical
component; thrust balances drag, and elevator trim cancels the pitch moment.
No continuing controller holds these values after spawn. Changed parameters
can make a requested equilibrium unattainable; solved alpha/throttle/trim are
bounded, so a heavily altered aircraft need not remain level hands-off.

Glide starts engine off at an approximate best-L/D condition. Using the drag
polar, CL_best=sqrt((CD0+windmill_drag)/k); gamma=-atan(CD/CL), and speed is
chosen for L approximately equal to weight*cos(gamma). The initial flight path
already descends. Drag dissipates mechanical energy; gravity supplies forward
motion along the descent. Default 30 s probe loses about 86 m while retaining
about 35 m/s airspeed. No position or speed script maintains the glide.

Stall starts at 26 m/s, AoA=critical+transition+2 degrees (27 degrees with the
defaults), throttle .18, zero trim. Above critical AoA the coefficient blends
toward separated flow, drag increases, and the pitch model tends to unload.
The indicator uses abs(AoA)>critical and TAS>2 m/s, not just a low-speed flag.
Reduce AoA, allow airspeed to recover, then pull up gently with enough altitude.
Default stability can also recover a hands-off stalled spawn; the model does
not force a permanent nose-high stall. It does not model spins or buffeting.
The displayed one-g stall speed is a coefficient-based reference, not a dynamic
threshold; bank/load, density, gear/flaps and manoeuvring change the situation.

Banked starts with 25 degrees of right bank and higher initial lift. The lift
vector produces a right turn. There is no scripted circular path or guaranteed
constant bank/altitude. Surface controls and trim remain live in every scenario.

## Telemetry definitions

| Field | Definition |
|---|---|
| TAS | Magnitude of world velocity minus wind |
| EAS | TAS*sqrt(rho/rho0); equivalent airspeed, not calibrated IAS |
| Ground speed | sqrt(v.x^2+v.z^2); horizontal only |
| VSI | v.y in world m/s, positive upward |
| MSL / AGL | Sea-datum altitude / exact terrain-or-water height clearance |
| Heading | Nose azimuth; 0 north, 90 east, wrapped 0..360 |
| Pitch / bank | Nose elevation / right-wing-down roll readouts |
| Normal G | Non-gravitational force projected on body-up divided by mass*g |
| Lift N | Signed magnitude, sign taken from CL |
| Rates | Pitch=omega.x, right roll=-omega.z, right yaw=-omega.y, deg/s |
| Quaternion | Body-to-world, CSV columns w,x,y,z |

The optional CSV opens in truncate mode, writes spawn, 5 Hz simulation samples
and a nonduplicate final sample, and flushes each row. Respawn increments
flight_id and resets simulation time. Actual filtered surface commands and
flap/gear fractions are included. Blank AGL plus surface_valid=0 means no world
query, as with the CPU-only probe. Quantities are SI except explicitly named
angular degrees; the HUD additionally converts speeds to knots. Recording is
optional, and sample frequency is independent of display FPS.

## Scope and references

Stage 5 adds the shared contact/actuator/airframe-probe model documented in
ground_physics.md; the former surface-stop guard has been replaced. The finite
|X|/|Z|=4800 / MSL=6000 exercise boundary remains. There is still no ground effect,
compressibility, structural overspeed failure, weather/turbulence, propeller
torque, fuel burn, aerodynamic-table import or calibrated aircraft validation.
Existing procedural visuals remain placeholders for model import.

Standard equation references for study (not downloaded source dependencies):

- NASA Glenn, [Lift equation](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/lift-equation/).
- NASA Glenn, [Modern drag equation](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/modern-drag-equation/).
- NASA Glenn, [Lift-to-drag ratio](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/lift-to-drag-ratio/).
- JSBSim reference manual, [Equations of motion II](https://jsbsim-team.github.io/jsbsim-reference-manual/formulation/equations-of-motion-ii/).

Our axes, simplified coefficients, trim and integration are implemented locally;
JSBSim is not linked. The mathematical force relations do not certify that this
teaching aircraft reproduces a real aeroplane's handling.
