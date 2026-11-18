# Part 1 - Numerical Method and Verification

## Discretization

The heat equation is u_t = u_xx + u_yy on [0,1]^2.
The grid spacing is h = 1/N and r = dt/h^2.

The explicit five-point update is:

u_new(i,j) = (1-4r)*u(i,j)
           + r*(u(i-1,j)+u(i+1,j)+u(i,j-1)+u(i,j+1))

Only interior nodes are updated. Boundary values stay fixed.

## Stability

For a Fourier mode with frequencies theta and phi,
the amplification factor is:

G = 1 - 4r*(sin^2(theta/2) + sin^2(phi/2))

The worst mode has theta = phi = pi, giving G = 1-8r.
The stability requirement |G| <= 1 gives r <= 1/4.

At r = 0.2625, the worst mode has G = -1.1,
so alternating grid-scale errors grow in magnitude.

## Convergence

The method has first-order accuracy in time and
second-order accuracy in space.

At fixed r, dt = r*h^2, so the overall error is O(h^2).

Case V uses the exact solution:
u(x,y,t) = sin(pi*x)*sin(pi*y)*exp(-2*pi^2*t)

At T = 0.05, the five-grid experiment gave observed
convergence orders approaching 2.

## Instability experiment

For Case 1, N=32, the stable run used r=0.25 and
210 steps. The unstable run used r=0.2625 and 200 steps.
Both reached T=0.05126953125.

The first observed violation of the physical range [0,1]
occurred at step 112 near the four corners.

By step 200, all 961 interior nodes were outside [0,1].
The observed blow-up is consistent with amplification
of unstable high-frequency modes.
