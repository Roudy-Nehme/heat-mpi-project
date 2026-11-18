# Numerical Methods Background Tasks

## Task 3.2 - Second derivative

### (a) Derivation

Taylor expansion about x gives:

f(x+h) = f(x) + h*f'(x) + h^2*f''(x)/2
         + h^3*f'''(x)/6 + h^4*f''''(x)/24 + ...

f(x-h) = f(x) - h*f'(x) + h^2*f''(x)/2
         - h^3*f'''(x)/6 + h^4*f''''(x)/24 + ...

Adding and rearranging:

D2 f(x) = [f(x+h) - 2*f(x) + f(x-h)] / h^2

### (b) Truncation error and order

Adding the Taylor expansions through the sixth-order remainder:

f(x+h) + f(x-h)
  = 2*f(x) + h^2*f''(x)
    + (h^4/12)*f''''(x) + O(h^6)

Subtracting 2*f(x) and dividing by h^2 gives:

D2 f(x) = f''(x) + (h^2/12)*f''''(x) + O(h^4)

Therefore, the truncation error is:

D2 f(x) - f''(x)
  = (h^2/12)*f''''(x) + O(h^4)

The leading error is proportional to h^2.
Hence the formula is second-order accurate.

### (c) Numerical verification

Test function: f(x) = sin(x), evaluated at x = 1.
Exact second derivative: f''(1) = -sin(1).

h        absolute error     reduction factor
0.1      7.00992120e-04     -
0.05     1.75291847e-04     3.999
0.025    4.38257007e-05     4.000
0.0125   1.09565963e-05     4.000

Halving h reduces the error by approximately 4.
Thus the observed convergence order is log2(4) = 2,
confirming that the centered second derivative is
second-order accurate.

## Task 3.4 - The discrete Laplacian

### (a) Second derivative in x

u_xx(x_i,y_j) is approximated by:

[u_(i-1,j) - 2*u_(i,j) + u_(i+1,j)] / (Delta x)^2

### (b) Second derivative in y

u_yy(x_i,y_j) is approximated by:

[u_(i,j-1) - 2*u_(i,j) + u_(i,j+1)] / (Delta y)^2

### (c) Combine the two derivatives

The Laplacian is u_xx + u_yy.

Discrete Laplacian:

[u_(i-1,j) - 2*u_(i,j) + u_(i+1,j)] / dx^2
+
[u_(i,j-1) - 2*u_(i,j) + u_(i,j+1)] / dy^2

For a sufficiently smooth function, the truncation
error is O(dx^2 + dy^2).

### (d) Equal grid spacing

When dx = dy = h:

L_h u_(i,j) =
[u_(i-1,j) + u_(i+1,j) + u_(i,j-1)
 + u_(i,j+1) - 4*u_(i,j)] / h^2

This is the five-point discrete Laplacian.

### (e) Five-point stencil and weights

                 +1/h^2
                    |
     +1/h^2 --- -4/h^2 --- +1/h^2
                    |
                 +1/h^2

The central node (i,j) has weight -4/h^2.
The four immediate neighbors each have weight +1/h^2.
No diagonal nodes are used.

### (f) Comparison with mean-value formula (1.2)

Define the average of the four neighboring values:

average = (left + right + bottom + top) / 4

Then:

L_h u(i,j) = (4/h^2) * (average - u(i,j))

If the neighbors are warmer on average, L_h u is positive
and the temperature increases. If they are cooler, it is
negative and the temperature decreases.

This agrees with the physical interpretation of equation
(1.2): heat flows so that local temperature differences
are smoothed out.

## Task 5.2 - The 2D update rule

### (a) General grid spacing

The 2D heat equation is:

u_t = alpha * (u_xx + u_yy)

Forward Euler gives:

[u_new(i,j) - u_old(i,j)] / dt
    = alpha * L_h(u_old)

Using the discrete Laplacian:

u_new(i,j) = u_old(i,j) + alpha*dt * (
    [u_old(i-1,j) - 2*u_old(i,j) + u_old(i+1,j)] / dx^2
  + [u_old(i,j-1) - 2*u_old(i,j) + u_old(i,j+1)] / dy^2
)

This is an explicit scheme because every value on
the right-hand side is from the previous time level.

### (b) Equal grid spacing

Set dx = dy = h and define:

r = alpha*dt/h^2

The update simplifies to:

u_new(i,j) = (1-4*r)*u_old(i,j)
           + r*(u_old(i-1,j) + u_old(i+1,j)
               + u_old(i,j-1) + u_old(i,j+1))

The dimensionless parameter r controls the time-step
size relative to the spatial grid resolution.

For our serial solver, alpha = 1 and h = 1/N,
so dt = r*h^2.

This matches the five-point update in src/heat.cpp.

### (c) Space-time stencil

At time level n, the five required values are:

                   u_old(i,j+1)
                        |
u_old(i-1,j) -- u_old(i,j) -- u_old(i+1,j)
                        |
                   u_old(i,j-1)

These five values at time n are used to compute:

                   u_new(i,j)

at time n+1.

No values at time n+1 are needed on the right-hand side.
Therefore, the update is explicit.

### (d) Floating-point operations and memory accesses

Assume the constant coefficient (1-4*r) is precomputed.

For one interior grid update:
- Sum four neighbors: 3 additions.
- Multiply the center by (1-4*r): 1 multiplication.
- Multiply the neighbor sum by r: 1 multiplication.
- Add the two weighted terms: 1 addition.

Total: 4 additions + 2 multiplications = 6 FLOPs.

The update reads 5 double-precision temperature values
(center, left, right, top, bottom) and writes 1 double.

Logical memory traffic without cache reuse:
5 reads * 8 bytes + 1 write * 8 bytes = 48 bytes.

If the coefficient (1-4*r) is calculated inside each
update, count 2 additional FLOPs, giving 8 FLOPs.

Actual memory traffic may be lower because neighboring
updates reuse values already held in cache.

## Task 5.5 - Accuracy and consistency

The PDE is u_t = alpha*(u_xx + u_yy).

Taylor expansion of the forward Euler derivative gives:

D_t u = u_t + (dt/2)*u_tt + O(dt^2)

The centered spatial differences give:

D_xx u = u_xx + (dx^2/12)*u_xxxx + O(dx^4)
D_yy u = u_yy + (dy^2/12)*u_yyyy + O(dy^4)

Substituting the exact solution into the scheme,
the PDE terms cancel. The residual is:

tau = (dt/2)*u_tt
    - alpha*(dx^2/12)*u_xxxx
    - alpha*(dy^2/12)*u_yyyy
    + O(dt^2 + dx^4 + dy^4)

Thus:

tau = O(dt) + O(dx^2) + O(dy^2)

Therefore p = 1 and q = 2.

The scheme is consistent because tau approaches zero
as dt, dx, and dy approach zero for smooth solutions.

For dx = dy = h and fixed r = alpha*dt/h^2,
we have dt = O(h^2), giving total error O(h^2)
under the stability condition.

## Task 6.3 - Von Neumann analysis in 2D

### (a) Amplification factor

Define rx = alpha*dt/dx^2 and ry = alpha*dt/dy^2.

Assume a Fourier mode:

u^n(j,k) = G^n * exp(i*(j*theta + k*phi))

Substituting into the explicit scheme and dividing
by the original Fourier mode gives:

G = 1 + rx*(exp(i*theta) + exp(-i*theta) - 2)
      + ry*(exp(i*phi) + exp(-i*phi) - 2)

Using exp(iz) + exp(-iz) = 2*cos(z):

G(theta,phi) = 1 - 4*rx*sin^2(theta/2)
                 - 4*ry*sin^2(phi/2)

The amplification factor is real.

### (b) Worst-case mode and general stability condition

The sine-squared terms are largest when:

theta = pi and phi = pi

The corresponding grid mode is (-1)^(j+k),
which alternates signs in a checkerboard pattern.

At these frequencies:

G_min = 1 - 4*(rx + ry)

Because G is real and G_max = 1, stability requires:

G_min >= -1

1 - 4*(rx + ry) >= -1

Therefore:

rx + ry <= 1/2

Substituting rx = alpha*dt/dx^2 and
ry = alpha*dt/dy^2 gives:

dt <= 1 / [2*alpha*(1/dx^2 + 1/dy^2)]

This is the general 2D stability condition.

### (c) Equal grid spacing

Set dx = dy = h.

Then rx = ry = r, where:

r = alpha*dt/h^2

The general stability condition rx + ry <= 1/2 becomes:

2*r <= 1/2

Therefore:

r <= 1/4 = 0.25

Equivalently:

dt <= h^2/(4*alpha)

For our solver alpha = 1, so dt <= h^2/4.
This is the stability condition enforced in src/heat.cpp.

### (d) Comparison of 1D, 2D, and 3D

For equal grid spacing h, define r = alpha*dt/h^2.

The explicit heat scheme has stability limits:

1D: r <= 1/2, so dt <= h^2/(2*alpha)
2D: r <= 1/4, so dt <= h^2/(4*alpha)
3D: r <= 1/6, so dt <= h^2/(6*alpha)

In d spatial dimensions, the general limit is:

r <= 1/(2*d)

As the number of dimensions increases, the maximum
stable time step decreases because each grid point
interacts with more neighboring points.

## Task 7.2 - Convergence study

### (a) Experimental setup

We used Case V with the exact solution
u = sin(pi*x)*sin(pi*y)*exp(-2*pi^2*t).

Final time T = 0.05, alpha = 1, and r = 0.2.
With h = 1/N, dt = 0.2/N^2.
Thus steps = T/dt = N^2/4, an integer.

The stability limit r <= 0.25 is satisfied.

### (b) Convergence results

N    h          steps   err_inf       err_l2h       p_obs
16   0.062500   64      1.663371e-3   8.316853e-4   -
32   0.031250   256     4.141824e-4   2.070912e-4   2.0058
64   0.015625   1024    1.034425e-4   5.172124e-5   2.0014
128  0.0078125  4096    2.585419e-5   1.292709e-5   2.0004
256  0.00390625 16384   6.463145e-6   3.231572e-6   2.0001

p_obs = log2(E(h)/E(h/2)), using the discrete L2 error.

The required log-log graph is saved at:
results/plots/serial_convergence.png

### (c) Comparison with predicted order

Task 7.1 predicts second-order convergence because
dt = r*h^2 and the error is O(dt + h^2) = O(h^2).

The measured orders approach 2, agreeing with theory.
Halving h reduces the error by approximately four times.

## Task 8.2 - Surface-to-volume communication

Consider N*N grid points distributed over P processes.
Assume an interior process with all its neighbors.

### (a) Horizontal strips

Each process owns approximately N/P rows of length N.

It has two neighbors, above and below.
Each step it sends one boundary row to each neighbor
and receives one ghost row from each neighbor.

Sent: 2*N numbers.
Received: 2*N numbers.
Messages: 2 sends and 2 receives (4 one-way messages).

### (b) Square blocks

Arrange processes in a sqrt(P) by sqrt(P) grid.
Each block has side length approximately N/sqrt(P).

An interior process has four neighbors.

Sent: 4*N/sqrt(P) numbers.
Received: 4*N/sqrt(P) numbers.
Messages: 4 sends and 4 receives (8 one-way messages).

Edge and corner processes have fewer neighbors.

### (c) Communication-time model

For one message of m numbers:

t_msg = ts + m*tw

With bidirectional send/receive exchanges and no overlap
between different neighbors, approximate per-step times are:

T_strips = 2*(ts + N*tw)

T_blocks = 4*(ts + (N/sqrt(P))*tw)

These expressions treat simultaneous send and receive
with one neighbor as one exchange. Fully serialized
one-way messages can cost up to twice as much.

For small ts, bandwidth dominates. Blocks communicate
less data than strips when P > 4, so blocks can be better.

For very large ts, startup latency dominates.
Strips use fewer neighbor exchanges and are preferred.

### (d) Communication-to-computation ratio

A process updates approximately N^2/P grid points.
Let c be computation time per grid-point update:

T_comp = c*N^2/P

For strips:

T_comm/T_comp
  = 2*(ts + N*tw)/(c*N^2/P)
  = 2*P*ts/(c*N^2) + 2*P*tw/(c*N)

With fixed P, the latency term decreases as 1/N^2
and the bandwidth term decreases as 1/N.

Large grids have more computation relative to
communication. On a slow network such as Tailscale,
small grids may run slower with MPI, while sufficiently
large grids have a better chance of benefiting.
