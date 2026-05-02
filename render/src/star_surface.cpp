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

double StarSurface::fbm(double x, double y, double z, int octaves, double lacunarity, double gain) {
    double value = 0.0;
    double amplitude = 1.0;
    double frequency = 1.0;
    for (int i = 0; i < octaves; ++i) {
        value += amplitude * simplex3d(x * frequency, y * frequency, z * frequency);
        amplitude *= gain;
        frequency *= lacunarity;
    }
    return value;
}

double StarSurface::limb_darkening(double cos_theta, double u) {
    double val = 1.0 - u * (1.0 - cos_theta);
    return std::max(0.0, val);
}

StarSurface::Params StarSurface::params_from_mass(double mass_solar) {
    Params p;
    double temp = StarColor::mass_to_temperature(mass_solar);

    // Cooler stars (M/K type): larger, darker spots; bigger granules; strong limb darkening
    // Hotter stars (A/O type): smaller spots; finer granulation; weaker limb darkening; brighter corona
    if (temp < 4000) {
        // M/K type
        p.spot_threshold = -0.3;   // More frequent spots
        p.spot_darkening = 0.45;   // Very dark spots
        p.granule_scale = 2.0;    // Large granules
        p.granule_contrast = 0.20; // Strong contrast
        p.facula_strength = 0.05;  // Weak faculae
        p.corona_intensity = 0.15; // Faint corona
        p.corona_color_shift = 0.0;// Reddish corona
        p.limb_u = 0.75;          // Strong limb darkening
    } else if (temp < 6000) {
        // G type (Sun-like)
        p.spot_threshold = -0.4;
        p.spot_darkening = 0.35;
        p.granule_scale = 3.0;
        p.granule_contrast = 0.15;
        p.facula_strength = 0.10;
        p.corona_intensity = 0.25;
        p.corona_color_shift = 0.3;
        p.limb_u = 0.60;
    } else if (temp < 10000) {
        // F/A type
        p.spot_threshold = -0.55;
        p.spot_darkening = 0.20;
        p.granule_scale = 4.0;
        p.granule_contrast = 0.08;
        p.facula_strength = 0.15;
        p.corona_intensity = 0.35;
        p.corona_color_shift = 0.6;
        p.limb_u = 0.45;
    } else {
        // B/O type
        p.spot_threshold = -0.7;   // Rare spots
        p.spot_darkening = 0.10;
        p.granule_scale = 5.0;    // Very fine granulation
        p.granule_contrast = 0.04;
        p.facula_strength = 0.20;
        p.corona_intensity = 0.50; // Bright corona
        p.corona_color_shift = 1.0;// Bluish corona
        p.limb_u = 0.35;
    }

    return p;
}

double StarSurface::detail_blend(int pixel_r) {
    // Smooth blend from 0 (no detail) at small apparent size to 1 (full detail)
    // Transition over pixel_r 8..25
    if (pixel_r <= 8) return 0.0;
    if (pixel_r >= 25) return 1.0;
    double t = (pixel_r - 8) / 17.0;
    return t * t * (3.0 - 2.0 * t); // smoothstep
}

void StarSurface::compute(double cos_theta, double phi, double time, int seed,
                          const Params& params,
                          double& out_r, double& out_g, double& out_b) {
    double theta = std::acos(std::clamp(cos_theta, -1.0, 1.0));

    // Map spherical coordinates to 3D noise input
    double sin_t = std::sin(theta);
    double cos_t = std::cos(theta);

    double scale = params.granule_scale;
    double time_scale = 0.08;

    double nx = sin_t * std::cos(phi) * scale;
    double ny = sin_t * std::sin(phi) * scale;
    double nz = cos_t * scale + seed * 17.3;
    double nt = time * time_scale;

    // 1. Large-scale convection (2 octaves, low frequency)
    double convection = fbm(nx, ny, nz + nt, 2, 2.0, 0.5) * params.granule_contrast;

    // 2. Fine granulation (3 octaves, higher frequency)
    double granulation = fbm(nx * 2.5, ny * 2.5, nz * 2.5 + nt * 1.5, 3, 2.0, 0.5) * params.granule_contrast * 0.4;

    // 3. Very fine detail (2 octaves, highest frequency)
    double detail = fbm(nx * 8.0, ny * 8.0, nz * 8.0 + nt * 3.0, 2, 2.0, 0.5) * params.granule_contrast * 0.1;

    // 4. Sunspots (using separate noise channel)
    double spot_noise = simplex3d(nx * 1.5 + 50, ny * 1.5 + 80, nz * 1.5 + 120 + nt * 0.3);
    double spot = 0.0;
    if (spot_noise < params.spot_threshold) {
        // Smooth spot edge: darker toward center of spot
        double spot_center = (params.spot_threshold - spot_noise) / (1.0 + std::abs(params.spot_threshold));
        spot = -spot_center * params.spot_darkening;
    }

    // 5. Faculae (bright regions near spots, more visible toward limb)
    double facula_noise = simplex3d(nx * 1.5 + 50 + 30, ny * 1.5 + 80 + 30, nz * 1.5 + 120 + nt * 0.3);
    double facula = 0.0;
    if (facula_noise > 0.5 && cos_theta < 0.7) {
        // Faculae are brighter at the limb
        double limb_boost = (1.0 - cos_theta) * 2.0;
        facula = (facula_noise - 0.5) * params.facula_strength * limb_boost;
    }

    // Combined brightness modulation
    double brightness = 1.0 + convection + granulation + detail + spot + facula;

    // 6. Limb darkening with chromatic shift
    // Red channel: weaker limb darkening (redder at edge)
    double ld_r = limb_darkening(cos_theta, params.limb_u * 0.85);
    // Green channel: standard
    double ld_g = limb_darkening(cos_theta, params.limb_u);
    // Blue channel: stronger limb darkening (blue drops off faster)
    double ld_b = limb_darkening(cos_theta, params.limb_u * 1.2);

    out_r = brightness * ld_r;
    out_g = brightness * ld_g;
    out_b = brightness * ld_b;
}

void StarSurface::compute_corona(double r_ratio, double phi, double time, int seed,
                                 const Params& params,
                                 double& out_r, double& out_g, double& out_b) {
    // r_ratio = distance from center / star radius, >= 1.0
    double dist = r_ratio - 1.0; // Distance above surface in radii

    // Base corona brightness: exponential decay (K corona)
    double k_corona = std::exp(-dist * 2.5) * params.corona_intensity;

    // F corona (outer, dust-scattered): slower decay
    double f_corona = std::exp(-dist * 0.8) * params.corona_intensity * 0.15;

    // Streamers: elongated structures from noise
    double streamer_scale = 1.5;
    double nx = std::cos(phi) * streamer_scale;
    double ny = std::sin(phi) * streamer_scale;
    double nz = seed * 7.1;
    double nt = time * 0.03;

    // Streamer shape: modulated by angular position
    double streamer_noise = simplex3d(nx, ny, nz + nt);
    double streamer = std::max(0.0, streamer_noise) * std::exp(-dist * 1.5) * params.corona_intensity * 0.5;

    // Combine
    double total = k_corona + f_corona + streamer;

    // Chromatic: corona is whiter than the star, shifted by temperature
    // Hot stars → bluer corona; cool stars → redder corona
    double shift = params.corona_color_shift;
    // shift: 0 = red corona, 1 = blue corona
    out_r = total * (1.0 - shift * 0.3);
    out_g = total * (0.9 + shift * 0.1);
    out_b = total * (0.7 + shift * 0.5);
}

} // namespace anybody
