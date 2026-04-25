#include <anybody/render/star_surface.hpp>
#include <algorithm>

namespace anybody {

// Gradient vectors for 3D simplex noise
const int StarSurface::grad3[12][3] = {
    {1,1,0},{-1,1,0},{1,-1,0},{-1,-1,0},
    {1,0,1},{-1,0,1},{1,0,-1},{-1,0,-1},
    {0,1,1},{0,-1,1},{0,1,-1},{0,-1,-1}
};

// Permutation table (standard, repeated)
const int StarSurface::perm[512] = {
    151,160,137,91,90,15,131,13,201,95,96,53,194,233,7,225,
    140,36,103,30,69,142,8,99,37,240,21,10,23,190,6,148,
    247,120,234,75,0,26,197,62,94,252,219,203,117,35,11,32,
    57,177,33,88,237,149,56,87,174,20,125,136,171,168,68,175,
    74,165,71,134,139,48,27,166,77,146,158,231,83,111,229,122,
    60,211,133,230,220,105,92,41,55,46,245,40,244,102,143,54,
    65,25,63,161,1,216,80,73,209,76,132,187,208,89,18,169,
    200,196,135,130,116,188,159,86,164,100,109,198,173,186,3,64,
    52,217,226,250,124,123,5,202,38,147,118,126,255,82,85,212,
    207,206,59,227,47,16,58,17,182,189,28,42,223,183,170,213,
    119,248,152,2,44,154,163,70,221,153,101,155,167,43,172,9,
    129,22,39,253,19,98,108,110,79,113,224,232,178,185,112,104,
    218,246,97,228,251,34,242,193,238,210,144,12,191,179,162,241,
    81,51,145,235,249,14,239,107,49,192,214,31,181,199,106,157,
    184,84,204,176,115,121,50,45,127,4,150,254,138,236,205,93,
    222,114,67,29,24,72,243,141,128,195,78,66,215,61,156,180,
    // Repeat
    151,160,137,91,90,15,131,13,201,95,96,53,194,233,7,225,
    140,36,103,30,69,142,8,99,37,240,21,10,23,190,6,148,
    247,120,234,75,0,26,197,62,94,252,219,203,117,35,11,32,
    57,177,33,88,237,149,56,87,174,20,125,136,171,168,68,175,
    74,165,71,134,139,48,27,166,77,146,158,231,83,111,229,122,
    60,211,133,230,220,105,92,41,55,46,245,40,244,102,143,54,
    65,25,63,161,1,216,80,73,209,76,132,187,208,89,18,169,
    200,196,135,130,116,188,159,86,164,100,109,198,173,186,3,64,
    52,217,226,250,124,123,5,202,38,147,118,126,255,82,85,212,
    207,206,59,227,47,16,58,17,182,189,28,42,223,183,170,213,
    119,248,152,2,44,154,163,70,221,153,101,155,167,43,172,9,
    129,22,39,253,19,98,108,110,79,113,224,232,178,185,112,104,
    218,246,97,228,251,34,242,193,238,210,144,12,191,179,162,241,
    81,51,145,235,249,14,239,107,49,192,214,31,181,199,106,157,
    184,84,204,176,115,121,50,45,127,4,150,254,138,236,205,93,
    222,114,67,29,24,72,243,141,128,195,78,66,215,61,156,180
};

static inline double fast_floor(double x) {
    return (x >= 0) ? static_cast<int>(x) : static_cast<int>(x) - 1;
}

static inline double dot3(const int g[3], double x, double y, double z) {
    return g[0] * x + g[1] * y + g[2] * z;
}

double StarSurface::simplex3d(double x, double y, double z) {
    // Skewing factors for 3D simplex
    static const double F3 = 1.0 / 3.0;
    static const double G3 = 1.0 / 6.0;

    double s = (x + y + z) * F3;
    int i = static_cast<int>(fast_floor(x + s));
    int j = static_cast<int>(fast_floor(y + s));
    int k = static_cast<int>(fast_floor(z + s));

    double t = (i + j + k) * G3;
    double X0 = i - t, Y0 = j - t, Z0 = k - t;
    double x0 = x - X0, y0 = y - Y0, z0 = z - Z0;

    int i1, j1, k1, i2, j2, k2;
    if (x0 >= y0) {
        if (y0 >= z0) { i1=1; j1=0; k1=0; i2=1; j2=1; k2=0; }
        else if (x0 >= z0) { i1=1; j1=0; k1=0; i2=1; j2=0; k2=1; }
        else { i1=0; j1=0; k1=1; i2=1; j2=0; k2=1; }
    } else {
        if (y0 < z0) { i1=0; j1=0; k1=1; i2=0; j2=1; k2=1; }
        else if (x0 < z0) { i1=0; j1=1; k1=0; i2=0; j2=1; k2=1; }
        else { i1=0; j1=1; k1=0; i2=1; j2=1; k2=0; }
    }

    double x1 = x0 - i1 + G3, y1 = y0 - j1 + G3, z1 = z0 - k1 + G3;
    double x2 = x0 - i2 + 2*G3, y2 = y0 - j2 + 2*G3, z2 = z0 - k2 + 2*G3;
    double x3 = x0 - 1 + 3*G3, y3 = y0 - 1 + 3*G3, z3 = z0 - 1 + 3*G3;

    int ii = i & 255, jj = j & 255, kk = k & 255;

    double n0 = 0, n1 = 0, n2 = 0, n3 = 0;

    double t0 = 0.6 - x0*x0 - y0*y0 - z0*z0;
    if (t0 > 0) {
        t0 *= t0;
        int gi0 = perm[ii + perm[jj + perm[kk]]] % 12;
        n0 = t0 * t0 * dot3(grad3[gi0], x0, y0, z0);
    }

    double t1 = 0.6 - x1*x1 - y1*y1 - z1*z1;
    if (t1 > 0) {
        t1 *= t1;
        int gi1 = perm[ii + i1 + perm[jj + j1 + perm[kk + k1]]] % 12;
        n1 = t1 * t1 * dot3(grad3[gi1], x1, y1, z1);
    }

    double t2 = 0.6 - x2*x2 - y2*y2 - z2*z2;
    if (t2 > 0) {
        t2 *= t2;
        int gi2 = perm[ii + i2 + perm[jj + j2 + perm[kk + k2]]] % 12;
        n2 = t2 * t2 * dot3(grad3[gi2], x2, y2, z2);
    }

    double t3 = 0.6 - x3*x3 - y3*y3 - z3*z3;
    if (t3 > 0) {
        t3 *= t3;
        int gi3 = perm[ii + 1 + perm[jj + 1 + perm[kk + 1]]] % 12;
        n3 = t3 * t3 * dot3(grad3[gi3], x3, y3, z3);
    }

    return 32.0 * (n0 + n1 + n2 + n3);
}

double StarSurface::limb_darkening(double cos_theta, double u) {
    double val = 1.0 - u * (1.0 - cos_theta);
    return std::max(0.0, val);
}

double StarSurface::compute(double theta, double phi, double time, int seed) {
    // Map spherical coordinates to 3D noise input
    // theta: polar angle from normal (0 = center, pi/2 = limb)
    // phi: azimuthal angle
    double scale = 3.0; // Frequency of surface features
    double time_scale = 0.1; // Slow evolution

    // Convert to Cartesian on a sphere for seamless tiling
    double sin_t = std::sin(theta);
    double cos_t = std::cos(theta);
    double nx = sin_t * std::cos(phi) * scale;
    double ny = sin_t * std::sin(phi) * scale;
    double nz = cos_t * scale + seed * 17.3; // Offset by seed
    double nt = time * time_scale;

    // Large-scale convection (low frequency)
    double convection = simplex3d(nx, ny, nz + nt) * 0.15;

    // Medium-scale detail
    double detail = simplex3d(nx * 3.0, ny * 3.0, nz * 3.0 + nt * 2.0) * 0.08;

    // Dark spots / sunspots (rare, when noise is very negative)
    double spot_noise = simplex3d(nx * 2.0 + 100, ny * 2.0 + 200, nz * 2.0 + 300 + nt);
    double spot = (spot_noise < -0.5) ? -0.30 : 0.0;

    // Combined modulation
    double modulation = 1.0 + convection + detail + spot;

    // Limb darkening
    double ld = limb_darkening(cos_t);

    return modulation * ld;
}

} // namespace anybody
