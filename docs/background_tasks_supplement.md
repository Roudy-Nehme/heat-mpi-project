# Numerical Methods Background — Supplementary Solutions

## Task 1.1 — Checking the mean-value formula

Let c = cos(phi) and s = sin(phi).

The two-variable Taylor expansion is:

u(x+rc,y+rs) = u + r(c*u_x+s*u_y)
 + r^2/2*(c^2*u_xx+2*c*s*u_xy+s^2*u_yy)
 + higher-order terms.

Integrating over phi from 0 to 2*pi:
- The linear terms vanish.
- The mixed derivative term vanishes.
- The integrals of cos^2(phi) and sin^2(phi) equal pi.
- All third-order terms vanish by symmetry.

Dividing by 2*pi gives:

average = u + r^2/4*(u_xx+u_yy) + O(r^4).

Therefore:

average = u + r^2/4*Laplacian(u) + O(r^4).

The Laplacian measures how much the surrounding
average exceeds the central value.

## Task 1.2 — Dimensional analysis

(a) Thermal diffusivity alpha has units m^2/s.

Therefore alpha*t/L^2 has no units.

(b) The characteristic diffusion time is:

tau = L^2/alpha.

This is the unique time scale formed from alpha and L,
up to a dimensionless multiplicative constant.

Using L = 0.1 m and the diffusivities in Chapter 1:

Copper:
alpha = 1.1e-4 m^2/s
tau = 90.91 s.

Carbon steel:
alpha = 1.3e-5 m^2/s
tau = 769.23 s.

Copper spreads heat approximately 8.46 times faster
on this characteristic time scale.

(c) Introduce:

X = x/L
Y = y/L
S = alpha*t/L^2.

Writing u(x,y,t) = U(X,Y,S), the chain rule gives:

u_t = alpha/L^2 * U_S
u_xx = U_XX/L^2
u_yy = U_YY/L^2.

Substitution into the heat equation and cancellation
of alpha/L^2 gives:

U_S = U_XX + U_YY.

Thus the dimensionless solver needs no material
diffusivity or absolute length scale.

Initial and boundary data must also be rescaled.
For rectangular plates, the aspect ratio is retained.

## Task 1.3 — Fourier modes

Define:

k_x = m*pi/L_x
k_y = n*pi/L_y
lambda = alpha*(k_x^2+k_y^2).

The proposed solution is:

u = sin(k_x*x)*sin(k_y*y)*exp(-lambda*t).

Differentiating:

u_t = -lambda*u
u_xx = -k_x^2*u
u_yy = -k_y^2*u.

Hence:

alpha*(u_xx+u_yy) = -lambda*u = u_t.

The sine factors vanish at x=0, x=L_x,
y=0 and y=L_y because m and n are integers.

The initial condition is:

u(x,y,0) = sin(k_x*x)*sin(k_y*y).

Higher-frequency modes decay more rapidly.

## Task 2.1 — Taylor expansions

(a)

f(x+h) = f(x) + h*f'(x)
 + h^2/2*f''(x)
 + h^3/6*f'''(x)
 + h^4/24*f''''(x) + O(h^5).

(b)

f(x-h) = f(x) - h*f'(x)
 + h^2/2*f''(x)
 - h^3/6*f'''(x)
 + h^4/24*f''''(x) + O(h^5).

Odd powers change sign because h is replaced by -h.

(c)

f(x+2h) = f(x) + 2h*f'(x)
 + 2h^2*f''(x)
 + 4h^3/3*f'''(x)
 + 2h^4/3*f''''(x) + O(h^5).

## Task 3.1 — Backward difference

Using the Taylor expansion of f(x-h):

D_minus f = [f(x)-f(x-h)]/h

 = f'(x) - h/2*f''(x)
 + h^2/6*f'''(x) + O(h^3).

Therefore:

D_minus f - f' = -h/2*f'' + O(h^2).

The backward difference is first-order accurate.

## Task 3.3 — Sanity checks

The centered second derivative is:

D2 f = [f(x-h)-2*f(x)+f(x+h)]/h^2.

(a) For f(x)=1, the numerator is 1-2+1=0.

For f(x)=x, the numerator is:
(x-h)-2x+(x+h)=0.

For f(x)=x^2, the numerator is:
(x-h)^2-2x^2+(x+h)^2=2h^2.

Thus the results are exactly 0, 0 and 2
in exact arithmetic, matching the derivatives.

(b) The coefficients sum to 1-2+1=0.
Consequently, constant functions have zero
discrete second derivative.

(c) Let A = [f(x-h)+f(x+h)]/2.

Then D2 f = 2*(A-f(x))/h^2.

The derivative is positive when the neighboring
average exceeds the central value.

## Task 3.5 — Where does round-off take over?

We evaluated the centered second derivative of
sin(x) at x=1 for h=10^(-1) through 10^(-10).

The exact second derivative is -sin(1).

Measured absolute errors:

h          error
1e-1       7.0099212048e-4
1e-2       7.0122349987e-6
1e-3       7.0082590176e-8
1e-4       3.0251194882e-9
1e-5       7.5797677634e-7
1e-6       7.8067857972e-5
1e-7       8.8037163390e-3
1e-8       2.6875203982e-1
1e-9       1.1186377345e2
1e-10      8.4147098481e-1

The minimum measured error occurs at h=1e-4.

The approximate total error is:

E(h) = A*h^2 + B*epsilon/h^2.

Balancing the truncation and round-off terms
gives h proportional to epsilon^(1/4).

For double precision, epsilon is of order 1e-16,
so the expected optimal h is of order 1e-4.

For smaller h, cancellation and division by h^2
amplify floating-point rounding errors.
The errors need not increase monotonically.

Figure: results/plots/background_task3_5.png

Data: results/background_task3_5.csv

## Task 4.1 — Experiments with forward Euler

The ODE is u'=-50*u, u(0)=1, on [0,1].

The exact solution is u(t)=exp(-50*t).

(a) Forward Euler:

u_(n+1) = (1-50*dt)*u_n.

(b) Stability requires:

|1-50*dt| <= 1.

Therefore 0 <= dt <= 0.04.

Selected experimental results at t=1:

dt          forward Euler      backward Euler
0.2         -5.904900e4         6.209213e-6
0.1          1.048576e6         1.653817e-8
0.05         3.325257e3         1.314132e-11
0.04166667   6.827953e0         1.834461e-12
0.04        -1.000000e0         1.180235e-12
0.03846154   1.247916e-1         7.729540e-13
0.02         0                  8.881784e-16
0.01         7.888609e-31        2.459654e-18

The largest stable tested time step is 0.04.
At this boundary the solution oscillates without
decaying, so stability does not imply accuracy.

(c) Convergence results:

dt          absolute error     observed order
1e-4        2.27345818e-23      -
5e-5        1.17046129e-23      0.957811
2.5e-5      5.93901219e-24      0.978782
1.25e-5     2.99148628e-24      0.989361
6.25e-6     1.50127660e-24      0.994673

The observed order approaches one, confirming
first-order convergence.

(d) Backward Euler:

u_(n+1) = u_n - 50*dt*u_(n+1).

Solving gives:

u_(n+1) = u_n/(1+50*dt).

Its amplification factor is 1/(1+50*dt),
which lies between zero and one for every dt>0.

All tested backward Euler runs remain bounded.
Unlike forward Euler, backward Euler has no
stability restriction for this decay problem.

Large stable steps can nevertheless be inaccurate.

Implementation: scripts/background_experiments.py

## Task 5.1 — Warm-up: one dimension

(a) Spatial discretization gives:

du_i/dt = alpha/dx^2 *
 (u_(i-1)-2*u_i+u_(i+1)).

(b) Applying forward Euler:

u_i^(n+1) = u_i^n
 + alpha*dt/dx^2 *
 (u_(i-1)^n-2*u_i^n+u_(i+1)^n).

(c) Define r=alpha*dt/dx^2.

Then:

u_i^(n+1) = (1-2r)*u_i^n
 + r*u_(i-1)^n + r*u_(i+1)^n.

The parameter r is dimensionless and has the same
structure as alpha*t/L^2 from Task 1.2.

## Task 5.3 — Interpreting the update

For equal spacing:

u_new = (1-4r)*u_center
 + r*(u_left+u_right+u_top+u_bottom).

(a) The weights sum to:

1-4r+4r=1.

A uniform temperature remains unchanged provided
the boundary values are compatible.

(b) Let A be the average of the four neighbors.

Then:

u_new-u_center = 4r*(A-u_center).

A point warms when its surroundings are warmer
and cools when its surroundings are colder.

For nonnegative weights, the update is a weighted
average of existing temperatures.

## Task 5.4 — Insulated edges in 2D

(a) The left boundary nodes u_(0,j) become unknowns,
except at corners fixed by Dirichlet conditions.

Introduce ghost nodes at i=-1.

The centered Neumann condition gives:

[u_(1,j)-u_(-1,j)]/(2*dx)=0.

Therefore u_(-1,j)=u_(1,j).

Refresh these ghost values before each time step
and apply the same stencil at the insulated edge.

(b) At an insulated/Dirichlet corner, use the
prescribed Dirichlet value, assuming compatible data.

At a corner shared by two insulated edges,
the corner is an unknown. Mirror the ghost values
in both coordinate directions.

For example, at the bottom-left corner:

u_(-1,0)=u_(1,0)
u_(0,-1)=u_(0,1).

No diagonal ghost is needed for the five-point stencil.

(c) For the prescribed coordinate derivative
u_x(0,t)=h(t):

[u_(1,j)-u_(-1,j)]/(2*dx)=h(t).

Therefore:

u_(-1,j)=u_(1,j)-2*dx*h(t).

The ghost value is refreshed using the current
time level.

## Task 6.1 — Verify the upwind computation

The amplification factor is:

G = 1-nu+nu*exp(-i*theta).

Its complex conjugate is:

G_bar = 1-nu+nu*exp(i*theta).

Multiplication gives:

|G|^2 = (1-nu)^2 + nu^2
 + 2*nu*(1-nu)*cos(theta).

Using cos(theta)=1-2*sin^2(theta/2):

|G|^2 = 1-4*nu*(1-nu)*sin^2(theta/2).

Stability for every Fourier mode requires:

nu*(1-nu) >= 0.

Thus 0 <= nu <= 1, the CFL condition.

## Task 6.2 — Von Neumann analysis in 1D

(a) Substitute u_j^n=G^n*exp(i*j*theta)
into the 1D explicit update.

This gives:

G = 1-2r+r*exp(-i*theta)+r*exp(i*theta)
  = 1-4r*sin^2(theta/2).

The amplification factor is real.

(b) At theta=0, G=1.

At theta=pi, G=1-4r.
This is the alternating sawtooth pattern (-1)^j.

The maximum absolute amplification is:

max(1,abs(1-4r)).

The alternating mode is the critical mode
for determining the upper stability bound.

(c) Requiring 1-4r >= -1 gives r <= 1/2.

Hence:

dt <= dx^2/(2*alpha).

## Task 6.4 — Positivity of the weights

The center weight is 1-4r and each of the four
neighbor weights equals r.

All weights are nonnegative when:

0 <= r <= 1/4.

Equivalently:

dt <= h^2/(4*alpha).

This agrees with the 2D Von Neumann analysis.

Under this condition the update is a convex
combination and cannot create temperatures
outside the previous global temperature range
when the prescribed boundaries remain in that range.

Above the bound, the central weight is negative.
Overshoots, undershoots and growing oscillations
can occur.

## Task 6.6 — Counting the work

For alpha=1 and h=1/N, the largest stable
time step is dt=1/(4*N^2).

(a) The grid contains (N+1)^2 nodes.
There are (N-1)^2 updated interior nodes.

To reach T=0.1, the number of steps is:

K = 0.4*N^2,

when this is an integer. Otherwise use the
ceiling and reduce dt slightly to reach T exactly.

(b) With six FLOPs per interior update:

F = 6*K*(N-1)^2
  approximately 2.4*N^4 FLOPs.

(c) Doubling N increases the leading work by:

2^4 = 16.

(d) At 1e9 useful FLOPs per second:

N=1000:
approximately 2.4e12 FLOPs.
Runtime approximately 2400 seconds = 40 minutes.

N=4000:
approximately 6.144e14 FLOPs.
Runtime approximately 614400 seconds = 7.11 days.

These are idealized computation-only estimates,
not measured execution times.

## Task 6.7 — Breaking it on purpose

The stability limit is r=0.25.

Increasing the time step by 5 percent gives:

r=1.05*0.25=0.2625.

Our Case 1 experiment used N=32 and compared
runs at the same final physical time.

Stable run:
r=0.25, 210 steps.
Minimum interior temperature: 0.419240.
Maximum interior temperature: 0.994167.
Nodes outside [0,1]: 0.

Unstable run:
r=0.2625, 200 steps.
Minimum interior temperature: -609.638577.
Maximum interior temperature: 609.426805.
Nodes outside [0,1]: 961.

The first physical-range violation occurs at
step 112, at physical time 0.0287109375,
symmetrically near the four corners.

Eight interior nodes are initially affected.

The worst theoretical Fourier mode is the
checkerboard pattern (-1)^(i+j).

At r=0.2625 its amplification factor is:

G = 1-8r = -1.1.

Its sign alternates every step and its magnitude
grows by 10 percent per step.

This explains the growth of high-frequency
oscillations and eventual numerical blow-up.

The actual spatial pattern should be checked
against the saved stability figure.

Figure: results/plots/stability_case1_comparison.png

Data: results/stability_case1_summary.txt

## Task 7.1 — Predicting the order

The scheme has truncation error:

O(dt+h^2).

Keeping r=alpha*dt/h^2 fixed implies:

dt=r*h^2/alpha = O(h^2).

Consequently, the total error is O(h^2).

Under stability and appropriate smoothness,
second-order convergence in h is expected.

Halving h should reduce the error by a factor
approaching four.

## Task 8.1 — Why not update in place?

(a) Assume rows are visited in increasing j order
and columns in increasing i order.

The left and bottom neighbors have already been
updated to time level n+1.

The right and top neighbors still contain
time level n values.

(b) The resulting update mixes time levels.
It is not the original explicit scheme and
depends on the order of traversal.

(c) In MPI, different processes update separate
subdomains concurrently. An order-dependent
update would introduce dependencies on process
scheduling and decomposition.

Double buffering ensures that every update reads
only values from the previous time level.

After all updates are computed, swap the arrays.
This preserves the intended scheme and avoids
copying the entire grid.
