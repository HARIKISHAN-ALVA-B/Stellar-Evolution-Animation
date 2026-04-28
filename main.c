#include <GL/freeglut.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// --- Modern OpenGL Extension Pointers ---
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#endif

typedef char GLchar;
GLuint (APIENTRY * glCreateShader_) (GLenum);
void (APIENTRY * glShaderSource_) (GLuint, GLsizei, const GLchar* const*, const GLint*);
void (APIENTRY * glCompileShader_) (GLuint);
void (APIENTRY * glGetShaderiv_) (GLuint, GLenum, GLint*);
void (APIENTRY * glGetShaderInfoLog_) (GLuint, GLsizei, GLsizei*, GLchar*);
GLuint (APIENTRY * glCreateProgram_) (void);
void (APIENTRY * glAttachShader_) (GLuint, GLuint);
void (APIENTRY * glLinkProgram_) (GLuint);
void (APIENTRY * glGetProgramiv_) (GLuint, GLenum, GLint*);
void (APIENTRY * glGetProgramInfoLog_) (GLuint, GLsizei, GLsizei*, GLchar*);
void (APIENTRY * glUseProgram_) (GLuint);
GLint (APIENTRY * glGetUniformLocation_) (GLuint, const GLchar*);
void (APIENTRY * glUniform1f_) (GLint, GLfloat);
void (APIENTRY * glUniform3f_) (GLint, GLfloat, GLfloat, GLfloat);

// --- Globals ---
float globalTime = 0.0f;
int lastTime = 0;
GLuint starShaderProgram;
GLuint coronaShaderProgram;

// Star shader uniform locations
GLint uTimeLoc, uColALoc, uColBLoc, uNoiseScaleLoc, uAlphaLoc, uSpeedLoc;
// Corona shader uniform locations
GLint ucTimeLoc, ucColLoc, ucAlphaLoc;

// Data Structures
#define NUM_STARS 1500
typedef struct { float x, y, z, r, g, b, phase, twinkleSpeed; } Star;
Star stars[NUM_STARS];

#define NUM_PARTICLES 1000
typedef struct { float x, y, z, r, g, b, vx, vy, vz; } Particle;
Particle particles[NUM_PARTICLES];

// Supernova debris system
#define NUM_DEBRIS 500
typedef struct { float x, y, z, vx, vy, vz, r, g, b, life; } Debris;
Debris debris[NUM_DEBRIS];
int debrisActive = 0;

// Protostellar jet particles
#define NUM_JET_PARTICLES 200
typedef struct { float x, y, z, vy, life, r, g, b; } JetParticle;
JetParticle jets[NUM_JET_PARTICLES];
int jetsActive = 0;

// Solar flare arcs
#define NUM_FLARES 5
typedef struct { float angle, arcHeight, speed, phase, r, g, b, startTime; } SolarFlare;
SolarFlare flares[NUM_FLARES];

// --- Planetary System ---
#define NUM_PLANETS 6
typedef struct {
    float orbitRadius;   // Distance from star
    float orbitSpeed;    // Angular speed (rad/s)
    float orbitTilt;     // Orbit inclination (degrees)
    float planetRadius;  // Visual size
    float r, g, b;       // Planet color
    float ringInner, ringOuter; // Ring dimensions (0 = no ring)
    float ringR, ringG, ringB;  // Ring color
    float axisTilt;      // Axial tilt for rotation
    float spinSpeed;     // Self-rotation speed
    int   numMoons;      // Number of moons
    float moonOrbitR[3]; // Moon orbit radii (max 3)
    float moonSpeed[3];  // Moon orbit speeds
    float moonSize[3];   // Moon sizes
    float moonR[3], moonG[3], moonB[3]; // Moon colors
} Planet;

Planet planets[NUM_PLANETS] = {
    // Mercury-like: small, grey, close, fast
    { 12.0f, 0.08f, 2.0f, 0.35f,  0.6f, 0.55f, 0.5f,  0,0,0, 0,0,0,  3.0f, 2.0f, 0, {0},{0},{0}, {0},{0},{0} },
    // Venus-like: thick atmosphere, golden
    { 18.0f, 0.055f, 1.5f, 0.55f,  0.9f, 0.7f, 0.3f,  0,0,0, 0,0,0,  177.0f, -0.5f, 0, {0},{0},{0}, {0},{0},{0} },
    // Earth-like: blue-green with moon
    { 26.0f, 0.04f, 0.5f, 0.6f,  0.2f, 0.5f, 0.85f,  0,0,0, 0,0,0,  23.4f, 1.5f, 1, {1.8f},{0.12f},{0.15f}, {0.8f},{0.8f},{0.75f} },
    // Mars-like: red, small, two tiny moons
    { 34.0f, 0.03f, 1.8f, 0.4f,  0.85f, 0.35f, 0.15f,  0,0,0, 0,0,0,  25.0f, 1.8f, 2, {1.2f,1.6f},{0.15f,0.1f},{0.08f,0.06f}, {0.7f,0.6f},{0.65f,0.6f},{0.6f,0.55f} },
    // Jupiter-like: large gas giant with bands, ring
    { 50.0f, 0.018f, 1.3f, 2.2f,  0.85f, 0.65f, 0.4f,  2.8f, 3.8f, 0.7f, 0.6f, 0.4f,  3.1f, 0.7f, 2, {3.5f,5.0f},{0.06f,0.04f},{0.2f,0.25f}, {0.9f,0.7f},{0.85f,0.6f},{0.7f,0.5f} },
    // Neptune-like: deep blue, distant
    { 68.0f, 0.01f, 0.8f, 1.4f,  0.15f, 0.3f, 0.85f,  1.8f, 2.3f, 0.5f, 0.6f, 0.9f,  28.3f, 1.1f, 1, {2.5f},{0.08f},{0.12f}, {0.5f},{0.5f},{0.55f} }
};

// --- Asteroid Belt ---
#define NUM_ASTEROIDS 300
typedef struct { float orbitR, angle, y_off, size, speed, r, g, b; } Asteroid;
Asteroid asteroids[NUM_ASTEROIDS];
int asteroidsInitialized = 0;

// --- Planetary Nebula Shell ---
#define NUM_NEBULA_SHELL 400
typedef struct { float theta, phi, r_offset, r, g, b, phase; } NebulaShellParticle;
NebulaShellParticle nebulaShell[NUM_NEBULA_SHELL];
int nebulaShellInitialized = 0;

// Spline Keyframe structure
typedef struct {
    float time;
    float colA[3];
    float colB[3];
    float noiseScale;
    float alpha;
    float scale;
    float speed;
} Keyframe;

// REDESIGNED TIMELINE (300s total):
// Act 1: Molecular Cloud     0-30s    (30s) - Quick establishing shot
// Act 2: Gravitational Collapse 30-55s (25s) - Dramatic infall
// Act 3: Protostar Birth     55-90s   (35s) - Turbulent core ignites, bipolar jets
// Act 4: Nuclear Ignition    90-120s  (30s) - Fusion starts, brilliant flash
// Act 5: Main Sequence Star 120-180s  (60s) - Stable star + solar system forms
// Act 6: Red Giant          180-220s  (40s) - Swelling, companion star drama
// Act 7: Supernova          220-250s  (30s) - Catastrophic explosion
// Act 8: White Dwarf        250-300s  (50s) - Remnant + planetary nebula

#define NUM_FRAMES 10
Keyframe acts[NUM_FRAMES] = {
    //  time   colA(dark)                   colB(bright)                noise  alpha scale  speed
    {0.0f,   {0.15f, 0.0f, 0.08f},       {0.4f,  0.05f,  0.15f},     0.3f,  0.0f,  0.5f,  0.05f},  // Dark void
    {20.0f,  {0.3f,  0.0f, 0.05f},       {0.7f,  0.1f,  0.1f},       0.6f,  0.3f,  1.5f,  0.2f},   // Cloud condensing
    {55.0f,  {0.5f,  0.08f, 0.02f},      {0.9f,  0.25f,  0.1f},      1.2f,  0.8f,  3.0f,  0.6f},   // Protostar emerges
    {85.0f,  {0.7f,  0.15f, 0.0f},       {1.0f,  0.4f,  0.08f},      1.8f,  1.0f,  3.5f,  1.5f},   // Hot turbulent core
    {110.0f, {0.9f,  0.3f,  0.0f},       {1.0f,  0.7f,  0.2f},       2.0f,  1.0f,  4.5f,  2.5f},   // Fusion ignition
    {180.0f, {0.95f, 0.5f,  0.05f},      {1.0f,  0.95f,  0.6f},      2.5f,  1.0f,  5.0f,  3.0f},   // Main sequence peak
    {220.0f, {0.9f,  0.15f, 0.0f},       {1.0f,  0.4f,   0.1f},      3.5f,  1.0f,  20.0f, 5.0f},   // Red giant swelling
    {240.0f, {1.0f,  0.2f,  0.0f},       {1.0f,  0.85f,  0.9f},      5.0f,  1.0f,  45.0f, 18.0f},  // Supernova peak
    {260.0f, {0.1f,  0.3f,  0.8f},       {0.6f,  0.85f,  1.0f},      3.0f,  1.0f,  0.4f,  0.2f},   // White dwarf
    {300.0f, {0.08f, 0.25f, 0.7f},       {0.5f,  0.8f,   0.95f},     2.5f,  0.8f,  0.3f,  0.15f}   // Fading remnant
};

// --- Narrator subtitle timing ---
typedef struct {
    float startTime;
    float endTime;
    const char* text;
} Subtitle;

#define NUM_SUBS 24
Subtitle subs[NUM_SUBS] = {
    // Act 1: Molecular Cloud (0-30s)
    {0.0f,    8.0f,  "Deep in interstellar space, a vast molecular cloud drifts in silence."},
    {10.0f,  22.0f,  "Hydrogen, helium, and traces of cosmic dust — the raw ingredients of a star."},
    {24.0f,  30.0f,  "Then... something disturbs the equilibrium."},

    // Act 2: Gravitational Collapse (30-55s)
    {30.0f,  40.0f,  "A nearby supernova shockwave slams into the cloud!"},
    {40.0f,  52.0f,  "Gravity takes hold. The cloud begins to collapse — faster and faster."},

    // Act 3: Protostar Birth (55-90s)
    {55.0f,  67.0f,  "A dense, glowing core emerges from the chaos — a Protostar is born."},
    {68.0f,  80.0f,  "Violent bipolar jets erupt from the poles, blasting material into space."},
    {82.0f,  90.0f,  "The core temperature soars past 2,000 Kelvin."},

    // Act 4: Nuclear Ignition (90-120s)
    {90.0f,  100.0f, "10 million degrees. Hydrogen atoms fuse into helium — NUCLEAR IGNITION."},
    {102.0f, 115.0f, "A shockwave of energy blasts outward, perfectly balancing gravity's crush."},
    {116.0f, 120.0f, "A star is born."},

    // Act 5: Main Sequence (120-180s)
    {120.0f, 133.0f, "The star enters its Main Sequence — stable, radiant, and alive."},
    {135.0f, 148.0f, "Around it, a solar system takes shape: planets, moons, and asteroids."},
    {150.0f, 163.0f, "For billions of years, this cosmic engine burns in perfect equilibrium."},
    {165.0f, 178.0f, "But deep within the core, the hydrogen fuel is slowly running out."},

    // Act 6: Red Giant (180-220s)
    {180.0f, 193.0f, "The balance shatters. The outer layers swell into a monstrous Red Giant."},
    {195.0f, 208.0f, "The star engulfs its inner planets — a titan consuming its own children."},
    {210.0f, 220.0f, "The bloated giant is unstable. The end is near."},

    // Act 7: Supernova (220-250s)
    {220.0f, 230.0f, "The core collapses in milliseconds. The rebound triggers a SUPERNOVA."},
    {232.0f, 242.0f, "A blinding shockwave seeds the cosmos with iron, gold, and the elements of life."},
    {244.0f, 250.0f, "The most violent explosion in the universe."},

    // Act 8: White Dwarf & Nebula (250-300s)
    {252.0f, 265.0f, "When the light fades, only a small, dense White Dwarf remains."},
    {267.0f, 282.0f, "Around it, a beautiful planetary nebula expands — the star's final masterpiece."},
    {284.0f, 298.0f, "And from this enriched dust... someday... new stars will be born."}
};

// --- Shader Source Code ---
const char* vertexShaderSource =
"#version 120\n"
"varying vec3 v_pos;\n"
"varying vec3 v_normal;\n"
"varying vec3 v_eyeDir;\n"
"void main() {\n"
"    v_pos = gl_Vertex.xyz;\n"
"    v_normal = normalize(gl_NormalMatrix * gl_Normal);\n"
"    vec4 eyePos = gl_ModelViewMatrix * gl_Vertex;\n"
"    v_eyeDir = normalize(-eyePos.xyz);\n"
"    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;\n"
"}\n";

const char* fragmentShaderSource =
"#version 120\n"
"varying vec3 v_pos;\n"
"varying vec3 v_normal;\n"
"varying vec3 v_eyeDir;\n"
"uniform float u_time;\n"
"uniform float u_speed;\n"
"uniform vec3 u_colA;\n"
"uniform vec3 u_colB;\n"
"uniform float u_noiseScale;\n"
"uniform float u_alpha;\n"
// --- Simplex noise ---
"vec3 mod289(vec3 x) { return x - floor(x * (1.0 / 289.0)) * 289.0; }\n"
"vec4 mod289(vec4 x) { return x - floor(x * (1.0 / 289.0)) * 289.0; }\n"
"vec4 permute(vec4 x) { return mod289(((x*34.0)+1.0)*x); }\n"
"vec4 taylorInvSqrt(vec4 r) { return 1.79284291400159 - 0.85373472095314 * r; }\n"
"float snoise(vec3 v) {\n"
"  const vec2 C = vec2(1.0/6.0, 1.0/3.0);\n"
"  const vec4 D = vec4(0.0, 0.5, 1.0, 2.0);\n"
"  vec3 i = floor(v + dot(v, C.yyy));\n"
"  vec3 x0 = v - i + dot(i, C.xxx);\n"
"  vec3 g = step(x0.yzx, x0.xyz); vec3 l = 1.0 - g;\n"
"  vec3 i1 = min(g.xyz, l.zxy); vec3 i2 = max(g.xyz, l.zxy);\n"
"  vec3 x1 = x0 - i1 + C.xxx; vec3 x2 = x0 - i2 + C.yyy; vec3 x3 = x0 - D.yyy;\n"
"  i = mod289(i);\n"
"  vec4 p = permute(permute(permute(\n"
"    i.z + vec4(0.0, i1.z, i2.z, 1.0)) +\n"
"    i.y + vec4(0.0, i1.y, i2.y, 1.0)) +\n"
"    i.x + vec4(0.0, i1.x, i2.x, 1.0));\n"
"  float n_ = 0.142857142857; vec3 ns = n_ * D.wyz - D.xzx;\n"
"  vec4 j = p - 49.0 * floor(p * ns.z * ns.z);\n"
"  vec4 x_ = floor(j * ns.z); vec4 y_ = floor(j - 7.0 * x_);\n"
"  vec4 x = x_ * ns.x + ns.yyyy; vec4 y = y_ * ns.x + ns.yyyy;\n"
"  vec4 h = 1.0 - abs(x) - abs(y);\n"
"  vec4 b0 = vec4(x.xy, y.xy); vec4 b1 = vec4(x.zw, y.zw);\n"
"  vec4 s0 = floor(b0)*2.0 + 1.0; vec4 s1 = floor(b1)*2.0 + 1.0;\n"
"  vec4 sh = -step(h, vec4(0.0));\n"
"  vec4 a0 = b0.xzyw + s0.xzyw*sh.xxyy; vec4 a1 = b1.xzyw + s1.xzyw*sh.zzww;\n"
"  vec3 p0 = vec3(a0.xy,h.x); vec3 p1 = vec3(a0.zw,h.y);\n"
"  vec3 p2 = vec3(a1.xy,h.z); vec3 p3 = vec3(a1.zw,h.w);\n"
"  vec4 norm = taylorInvSqrt(vec4(dot(p0,p0),dot(p1,p1),dot(p2,p2),dot(p3,p3)));\n"
"  p0 *= norm.x; p1 *= norm.y; p2 *= norm.z; p3 *= norm.w;\n"
"  vec4 m = max(0.6 - vec4(dot(x0,x0),dot(x1,x1),dot(x2,x2),dot(x3,x3)), 0.0);\n"
"  m = m * m;\n"
"  return 42.0 * dot(m*m, vec4(dot(p0,x0),dot(p1,x1),dot(p2,x2),dot(p3,x3)));\n"
"}\n"
"void main() {\n"
"    vec3 wpos = v_pos * u_noiseScale;\n"
"    float timeMod = u_time * u_speed;\n"
"    float n1 = snoise(wpos * 1.0 + timeMod);\n"
"    float n2 = snoise(wpos * 2.0 - timeMod * 0.6) * 0.5;\n"
"    float n3 = snoise(wpos * 4.0 + timeMod * 0.3) * 0.25;\n"
"    float noise = (n1 + n2 + n3) * 0.5 + 0.5;\n"
"    noise = clamp(noise, 0.0, 1.0);\n"
"    float t = pow(noise, 1.5);\n"
"    vec3 color = mix(u_colA, u_colB, t);\n"
// Limb darkening: bright center, dark edges
"    float NdotV = max(dot(normalize(v_normal), normalize(v_eyeDir)), 0.0);\n"
"    float limb = pow(NdotV, 0.4);\n"
"    color *= (0.4 + 0.6 * limb);\n"
// Bright core hotspot
"    float core = pow(NdotV, 3.0);\n"
"    color += core * 0.3 * u_colB;\n"
"    gl_FragColor = vec4(color, u_alpha);\n"
"}\n";

// Corona glow shader - soft atmospheric halo
const char* coronaVertSource =
"#version 120\n"
"varying vec3 v_normal;\n"
"varying vec3 v_eyeDir;\n"
"void main() {\n"
"    v_normal = normalize(gl_NormalMatrix * gl_Normal);\n"
"    vec4 eyePos = gl_ModelViewMatrix * gl_Vertex;\n"
"    v_eyeDir = normalize(-eyePos.xyz);\n"
"    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;\n"
"}\n";

const char* coronaFragSource =
"#version 120\n"
"varying vec3 v_normal;\n"
"varying vec3 v_eyeDir;\n"
"uniform float u_time;\n"
"uniform vec3 u_col;\n"
"uniform float u_alpha;\n"
"void main() {\n"
"    float NdotV = max(dot(normalize(v_normal), normalize(v_eyeDir)), 0.0);\n"
// Inverse fresnel: glow at edges, transparent at center
"    float glow = pow(1.0 - NdotV, 2.5);\n"
"    float flicker = 1.0 + 0.1 * sin(u_time * 6.0) * sin(u_time * 9.7);\n"
"    gl_FragColor = vec4(u_col * flicker, glow * u_alpha * 0.6);\n"
"}\n";

// --- Initialization ---
void initGLFunctions() {
    glCreateShader_ = (GLuint (APIENTRY *)(GLenum)) wglGetProcAddress("glCreateShader");
    glShaderSource_ = (void (APIENTRY *)(GLuint, GLsizei, const GLchar* const*, const GLint*)) wglGetProcAddress("glShaderSource");
    glCompileShader_ = (void (APIENTRY *)(GLuint)) wglGetProcAddress("glCompileShader");
    glGetShaderiv_ = (void (APIENTRY *)(GLuint, GLenum, GLint*)) wglGetProcAddress("glGetShaderiv");
    glGetShaderInfoLog_ = (void (APIENTRY *)(GLuint, GLsizei, GLsizei*, GLchar*)) wglGetProcAddress("glGetShaderInfoLog");
    glCreateProgram_ = (GLuint (APIENTRY *)(void)) wglGetProcAddress("glCreateProgram");
    glAttachShader_ = (void (APIENTRY *)(GLuint, GLuint)) wglGetProcAddress("glAttachShader");
    glLinkProgram_ = (void (APIENTRY *)(GLuint)) wglGetProcAddress("glLinkProgram");
    glGetProgramiv_ = (void (APIENTRY *)(GLuint, GLenum, GLint*)) wglGetProcAddress("glGetProgramiv");
    glGetProgramInfoLog_ = (void (APIENTRY *)(GLuint, GLsizei, GLsizei*, GLchar*)) wglGetProcAddress("glGetProgramInfoLog");
    glUseProgram_ = (void (APIENTRY *)(GLuint)) wglGetProcAddress("glUseProgram");
    glGetUniformLocation_ = (GLint (APIENTRY *)(GLuint, const GLchar*)) wglGetProcAddress("glGetUniformLocation");
    glUniform1f_ = (void (APIENTRY *)(GLint, GLfloat)) wglGetProcAddress("glUniform1f");
    glUniform3f_ = (void (APIENTRY *)(GLint, GLfloat, GLfloat, GLfloat)) wglGetProcAddress("glUniform3f");
}

GLuint buildProgram(const char* vsrc, const char* fsrc) {
    GLuint vs = glCreateShader_(GL_VERTEX_SHADER);
    glShaderSource_(vs, 1, &vsrc, NULL);
    glCompileShader_(vs);

    GLuint fs = glCreateShader_(GL_FRAGMENT_SHADER);
    glShaderSource_(fs, 1, &fsrc, NULL);
    glCompileShader_(fs);

    GLuint prog = glCreateProgram_();
    glAttachShader_(prog, vs);
    glAttachShader_(prog, fs);
    glLinkProgram_(prog);
    return prog;
}

void compileShaders() {
    initGLFunctions();
    if (!glCreateShader_) {
        printf("Critical: Modern GL functions unsupported.\n");
        return;
    }
    starShaderProgram = buildProgram(vertexShaderSource, fragmentShaderSource);
    uTimeLoc       = glGetUniformLocation_(starShaderProgram, "u_time");
    uColALoc       = glGetUniformLocation_(starShaderProgram, "u_colA");
    uColBLoc       = glGetUniformLocation_(starShaderProgram, "u_colB");
    uNoiseScaleLoc = glGetUniformLocation_(starShaderProgram, "u_noiseScale");
    uAlphaLoc      = glGetUniformLocation_(starShaderProgram, "u_alpha");
    uSpeedLoc      = glGetUniformLocation_(starShaderProgram, "u_speed");

    coronaShaderProgram = buildProgram(coronaVertSource, coronaFragSource);
    ucTimeLoc  = glGetUniformLocation_(coronaShaderProgram, "u_time");
    ucColLoc   = glGetUniformLocation_(coronaShaderProgram, "u_col");
    ucAlphaLoc = glGetUniformLocation_(coronaShaderProgram, "u_alpha");
}

void resetParticles() {
    for (int i = 0; i < NUM_PARTICLES; i++) {
        // Spread particles in a large spherical shell
        float u = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        float theta = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        float r = 20.0f + ((float)rand() / RAND_MAX) * 60.0f;
        particles[i].x = r * sqrt(1.0f - u*u) * cos(theta);
        particles[i].y = r * sqrt(1.0f - u*u) * sin(theta);
        particles[i].z = r * u;

        particles[i].vx = ((float)rand() / RAND_MAX * 2.0f - 1.0f) * 0.02f;
        particles[i].vy = ((float)rand() / RAND_MAX * 2.0f - 1.0f) * 0.02f;
        particles[i].vz = ((float)rand() / RAND_MAX * 2.0f - 1.0f) * 0.02f;

        particles[i].r = 0.3f + 0.3f * ((float)rand() / RAND_MAX);
        particles[i].g = 0.15f + 0.2f * ((float)rand() / RAND_MAX);
        particles[i].b = 0.7f + 0.3f * ((float)rand() / RAND_MAX);
    }
}

void spawnDebris() {
    debrisActive = 1;
    for (int i = 0; i < NUM_DEBRIS; i++) {
        float u = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        float theta = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        float spd = 0.5f + ((float)rand() / RAND_MAX) * 2.5f;
        float sx = sqrt(1.0f - u*u) * cos(theta);
        float sy = sqrt(1.0f - u*u) * sin(theta);
        float sz = u;
        debris[i].x = sx * 2.0f;
        debris[i].y = sy * 2.0f;
        debris[i].z = sz * 2.0f;
        debris[i].vx = sx * spd;
        debris[i].vy = sy * spd;
        debris[i].vz = sz * spd;
        // Hot white/orange/yellow debris
        debris[i].r = 0.9f + 0.1f * ((float)rand() / RAND_MAX);
        debris[i].g = 0.5f + 0.5f * ((float)rand() / RAND_MAX);
        debris[i].b = 0.1f + 0.3f * ((float)rand() / RAND_MAX);
        debris[i].life = 1.0f;
    }
}

void initGL() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);

    // Stars with twinkling data
    for (int i = 0; i < NUM_STARS; i++) {
        float u = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        float theta = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        float r = 300.0f + ((float)rand() / RAND_MAX) * 500.0f;
        stars[i].x = r * sqrt(1.0f - u*u) * cos(theta);
        stars[i].y = r * sqrt(1.0f - u*u) * sin(theta);
        stars[i].z = r * u;
        stars[i].r = 0.8f + 0.2f * ((float)rand() / RAND_MAX);
        stars[i].g = 0.8f + 0.2f * ((float)rand() / RAND_MAX);
        stars[i].b = 1.0f;
        stars[i].phase = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        stars[i].twinkleSpeed = 0.5f + ((float)rand() / RAND_MAX) * 3.0f;
    }

    resetParticles();
    compileShaders();

    // Initialize asteroid belt
    for (int i = 0; i < NUM_ASTEROIDS; i++) {
        asteroids[i].orbitR = 40.0f + ((float)rand() / RAND_MAX) * 6.0f; // Between Mars and Jupiter
        asteroids[i].angle  = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        asteroids[i].y_off  = (((float)rand() / RAND_MAX) - 0.5f) * 1.5f;
        asteroids[i].size   = 0.05f + ((float)rand() / RAND_MAX) * 0.15f;
        asteroids[i].speed  = 0.02f + ((float)rand() / RAND_MAX) * 0.01f;
        asteroids[i].r = 0.5f + ((float)rand() / RAND_MAX) * 0.3f;
        asteroids[i].g = 0.4f + ((float)rand() / RAND_MAX) * 0.2f;
        asteroids[i].b = 0.3f + ((float)rand() / RAND_MAX) * 0.15f;
    }
    asteroidsInitialized = 1;

    // Initialize planetary nebula shell particles
    for (int i = 0; i < NUM_NEBULA_SHELL; i++) {
        nebulaShell[i].theta = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        nebulaShell[i].phi   = ((float)rand() / RAND_MAX) * M_PI;
        nebulaShell[i].r_offset = ((float)rand() / RAND_MAX) * 3.0f;
        nebulaShell[i].phase = ((float)rand() / RAND_MAX) * 2.0f * M_PI;
        // Soft nebula colors: blue, green, pink mix
        float colorChoice = (float)rand() / RAND_MAX;
        if (colorChoice < 0.33f) {
            // Teal/cyan
            nebulaShell[i].r = 0.1f + ((float)rand() / RAND_MAX) * 0.15f;
            nebulaShell[i].g = 0.6f + ((float)rand() / RAND_MAX) * 0.3f;
            nebulaShell[i].b = 0.7f + ((float)rand() / RAND_MAX) * 0.3f;
        } else if (colorChoice < 0.66f) {
            // Pink/magenta
            nebulaShell[i].r = 0.7f + ((float)rand() / RAND_MAX) * 0.3f;
            nebulaShell[i].g = 0.15f + ((float)rand() / RAND_MAX) * 0.2f;
            nebulaShell[i].b = 0.5f + ((float)rand() / RAND_MAX) * 0.3f;
        } else {
            // Violet
            nebulaShell[i].r = 0.4f + ((float)rand() / RAND_MAX) * 0.3f;
            nebulaShell[i].g = 0.1f + ((float)rand() / RAND_MAX) * 0.15f;
            nebulaShell[i].b = 0.8f + ((float)rand() / RAND_MAX) * 0.2f;
        }
    }
    nebulaShellInitialized = 1;
}

float lerp(float a, float b, float t) { return a + t * (b - a); }

// --- Text rendering with alpha fade ---
void renderText(const char* text, float alpha) {
    if (alpha < 0.01f) return;

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);
    gluOrtho2D(0, w, 0, h);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);

    glColor4f(1.0f, 1.0f, 1.0f, alpha);
    int text_width = 0;
    for (const char* c = text; *c != '\0'; c++)
        text_width += glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, *c);

    glRasterPos2f((w - text_width) / 2.0f, 40.0f);
    for (const char* c = text; *c != '\0'; c++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);

    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

// Get subtitle + fade alpha for current time
void getSubtitle(float cycleTime, const char** outText, float* outAlpha) {
    float fadeDuration = 1.5f;
    *outText = "";
    *outAlpha = 0.0f;
    for (int i = 0; i < NUM_SUBS; i++) {
        if (cycleTime >= subs[i].startTime && cycleTime < subs[i].endTime) {
            *outText = subs[i].text;
            float dur = subs[i].endTime - subs[i].startTime;
            float localT = cycleTime - subs[i].startTime;
            // Fade in
            float fadeIn = (localT < fadeDuration) ? (localT / fadeDuration) : 1.0f;
            // Fade out
            float remaining = dur - localT;
            float fadeOut = (remaining < fadeDuration) ? (remaining / fadeDuration) : 1.0f;
            *outAlpha = fadeIn * fadeOut;
            return;
        }
    }
}

void display() {
    float cycleTime = fmod(globalTime, 300.0f);

    // Supernova flash (now at 235-240s)
    if (cycleTime >= 235.0f && cycleTime < 240.0f) {
        float f = (cycleTime - 235.0f) / 5.0f;
        glClearColor(1.0f - f * 0.2f, 1.0f - f * 0.6f, 1.0f - f * 0.9f, 1.0f);
    }
    // Ignition flash (brief bright pulse at ~95s)
    else if (cycleTime >= 95.0f && cycleTime < 97.0f) {
        float f = (cycleTime - 95.0f) / 2.0f;
        float flash = sin(f * M_PI);
        glClearColor(flash * 0.4f, flash * 0.25f, flash * 0.05f, 1.0f);
    }
    // Shockwave trigger flash (brief at ~32s — nearby supernova)
    else if (cycleTime >= 30.0f && cycleTime < 31.5f) {
        float f = (cycleTime - 30.0f) / 1.5f;
        float flash = sin(f * M_PI);
        glClearColor(flash * 0.15f, flash * 0.1f, flash * 0.2f, 1.0f);
    }
    else {
        glClearColor(0.0f, 0.0f, 0.02f, 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Keyframe interpolation
    Keyframe curr = acts[0], next = acts[1];
    float t = 0.0f;
    for (int i = 0; i < NUM_FRAMES - 1; i++) {
        if (cycleTime >= acts[i].time && cycleTime < acts[i+1].time) {
            curr = acts[i]; next = acts[i+1];
            t = (cycleTime - curr.time) / (next.time - curr.time);
            t = t * t * (3.0f - 2.0f * t);
            break;
        }
    }

    float finalScale = lerp(curr.scale, next.scale, t);
    float finalAlpha = lerp(curr.alpha, next.alpha, t);
    float finalNoise = lerp(curr.noiseScale, next.noiseScale, t);
    float finalSpeed = lerp(curr.speed, next.speed, t);
    float cA[3] = { lerp(curr.colA[0], next.colA[0], t), lerp(curr.colA[1], next.colA[1], t), lerp(curr.colA[2], next.colA[2], t) };
    float cB[3] = { lerp(curr.colB[0], next.colB[0], t), lerp(curr.colB[1], next.colB[1], t), lerp(curr.colB[2], next.colB[2], t) };

    // Screen shake — multiple events
    float jitterX = 0, jitterY = 0, jitterZ = 0;
    float shakeIntensity = 0.0f;

    // Initial shockwave trigger (30-33s)
    if (cycleTime >= 30.0f && cycleTime < 33.0f) {
        shakeIntensity = 1.5f * sin((cycleTime - 30.0f) / 3.0f * M_PI);
    }
    // Ignition burst (95-98s)
    if (cycleTime >= 95.0f && cycleTime < 98.0f) {
        shakeIntensity = 2.0f * sin((cycleTime - 95.0f) / 3.0f * M_PI);
    }
    // Supernova (225-250s)
    if (cycleTime >= 225.0f && cycleTime < 250.0f) {
        float si = (cycleTime - 225.0f) * 0.06f;
        if (cycleTime >= 235.0f) si *= 5.0f;
        if (cycleTime >= 245.0f) si *= (1.0f - (cycleTime - 245.0f) / 5.0f);
        if (si < 0.0f) si = 0.0f;
        if (si > shakeIntensity) shakeIntensity = si;
    }
    if (shakeIntensity > 0.01f) {
        jitterX = (((float)rand() / RAND_MAX) - 0.5f) * shakeIntensity;
        jitterY = (((float)rand() / RAND_MAX) - 0.5f) * shakeIntensity;
        jitterZ = (((float)rand() / RAND_MAX) - 0.5f) * shakeIntensity;
    }

    // Dynamic cinematic camera — varies by phase for visual interest
    float baseAngle = globalTime * (M_PI * 2.0f / 120.0f); // Slightly faster orbit
    float camRadius;
    float camHeight;

    if (cycleTime < 30.0f) {
        // Wide establishing shot, slow drift
        camRadius = 180.0f - cycleTime * 1.5f;
        camHeight = sin(globalTime * 0.08f) * 20.0f;
    } else if (cycleTime < 55.0f) {
        // Zoom in during collapse
        float collapseT = (cycleTime - 30.0f) / 25.0f;
        camRadius = lerp(135.0f, 80.0f, collapseT);
        camHeight = sin(globalTime * 0.15f) * 25.0f;
    } else if (cycleTime < 90.0f) {
        // Close-up of protostar — dramatic
        camRadius = 80.0f + sin(globalTime * 0.2f) * 15.0f;
        camHeight = sin(globalTime * 0.12f) * 30.0f + 10.0f;
    } else if (cycleTime < 120.0f) {
        // Pull back during ignition
        float ignT = (cycleTime - 90.0f) / 30.0f;
        camRadius = lerp(80.0f, 140.0f, ignT);
        camHeight = sin(globalTime * 0.1f) * 35.0f;
    } else if (cycleTime < 180.0f) {
        // Stable wide view for solar system
        camRadius = 140.0f + sin(globalTime * (M_PI * 2.0f / 60.0f)) * 30.0f;
        camHeight = sin(globalTime * 0.08f) * 30.0f;
    } else if (cycleTime < 220.0f) {
        // Zoom out as star swells to red giant
        float rgT = (cycleTime - 180.0f) / 40.0f;
        camRadius = lerp(140.0f, 200.0f, rgT);
        camHeight = sin(globalTime * 0.1f) * 40.0f;
    } else if (cycleTime < 250.0f) {
        // Dramatic close then pull during supernova
        float snT = (cycleTime - 220.0f) / 30.0f;
        camRadius = 120.0f + snT * 80.0f;
        camHeight = sin(globalTime * 0.15f) * 20.0f;
    } else {
        // Serene drift for white dwarf
        camRadius = 120.0f + sin(globalTime * 0.05f) * 20.0f;
        camHeight = sin(globalTime * 0.07f) * 15.0f;
    }

    gluLookAt(
        cos(baseAngle) * camRadius + jitterX,
        camHeight + jitterY,
        sin(baseAngle) * camRadius + jitterZ,
        0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f);

    // --- 1. Twinkling Starfield ---
    glDisable(GL_DEPTH_TEST);
    glPointSize(1.5f);
    glBegin(GL_POINTS);
    for (int i = 0; i < NUM_STARS; i++) {
        float twinkle = 0.5f + 0.5f * sin(globalTime * stars[i].twinkleSpeed + stars[i].phase);
        twinkle = 0.3f + 0.7f * twinkle;
        glColor3f(stars[i].r * twinkle, stars[i].g * twinkle, stars[i].b * twinkle);
        glVertex3f(stars[i].x, stars[i].y, stars[i].z);
    }
    glEnd();
    glEnable(GL_DEPTH_TEST);

    // --- 2. Main Star (shader-driven) ---
    if (finalAlpha < 0.99f) glDepthMask(GL_FALSE);
    if (starShaderProgram && finalAlpha > 0.01f) {
        glUseProgram_(starShaderProgram);
        glUniform1f_(uTimeLoc, globalTime);
        glUniform3f_(uColALoc, cA[0], cA[1], cA[2]);
        glUniform3f_(uColBLoc, cB[0], cB[1], cB[2]);
        glUniform1f_(uNoiseScaleLoc, finalNoise);
        glUniform1f_(uAlphaLoc, finalAlpha);
        glUniform1f_(uSpeedLoc, finalSpeed);

        glPushMatrix();
        glScalef(finalScale, finalScale, finalScale);
        glutSolidSphere(1.0, 128, 128);

        // Supernova shockwave (now at 235-250s)
        if (cycleTime >= 235.0f && cycleTime <= 250.0f) {
            float shockScale = 1.0f + (cycleTime - 235.0f) * 8.0f;
            glScalef(shockScale, shockScale, shockScale);
            glUniform1f_(uAlphaLoc, 1.0f - (cycleTime - 235.0f) / 15.0f);
            glutSolidSphere(1.0, 64, 64);
        }

        // Ignition shockwave burst (at ~95s — smaller, faster)
        if (cycleTime >= 95.0f && cycleTime <= 100.0f) {
            float ignShock = 1.0f + (cycleTime - 95.0f) * 3.0f;
            glPushMatrix();
            glScalef(ignShock, ignShock, ignShock);
            glUniform1f_(uAlphaLoc, 0.6f * (1.0f - (cycleTime - 95.0f) / 5.0f));
            glutSolidSphere(1.0, 48, 48);
            glPopMatrix();
        }
        glPopMatrix();
        glUseProgram_(0);
    }
    if (finalAlpha < 0.99f) glDepthMask(GL_TRUE);

    // --- 3. Corona / Atmospheric Halo ---
    if (coronaShaderProgram && finalAlpha > 0.1f) {
        glDepthMask(GL_FALSE);
        glUseProgram_(coronaShaderProgram);
        glUniform1f_(ucTimeLoc, globalTime);
        glUniform3f_(ucColLoc, cB[0], cB[1], cB[2]);
        glUniform1f_(ucAlphaLoc, finalAlpha);

        glPushMatrix();
        float coronaScale = finalScale * 1.35f;
        glScalef(coronaScale, coronaScale, coronaScale);
        glutSolidSphere(1.0, 64, 64);
        glPopMatrix();

        glUseProgram_(0);
        glDepthMask(GL_TRUE);
    }

    // --- 4. Nebula Particles with color evolution + accretion disk spin ---
    glDepthMask(GL_FALSE);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < NUM_PARTICLES; i++) {
        // Gravity pull increases over time — faster collapse (starts at 20s, strong by 55s)
        float pullForce = 0.0f;
        if (cycleTime > 20.0f) pullForce = 0.0003f + (cycleTime - 20.0f) * 0.00006f;

        // Accretion disk: tangential velocity (cross product with up vector)
        if (cycleTime > 25.0f && cycleTime < 120.0f) {
            float dist = sqrt(particles[i].x*particles[i].x + particles[i].y*particles[i].y + particles[i].z*particles[i].z);
            if (dist > 0.5f) {
                float spinForce = 0.00008f;
                // Cross product of position with Y-up gives tangential direction
                float tx = -particles[i].z / dist;
                float tz =  particles[i].x / dist;
                particles[i].vx += tx * spinForce;
                particles[i].vz += tz * spinForce;
            }
        }

        particles[i].vx -= particles[i].x * pullForce;
        particles[i].vy -= particles[i].y * pullForce;
        particles[i].vz -= particles[i].z * pullForce;

        particles[i].vx *= 0.985f;
        particles[i].vy *= 0.985f;
        particles[i].vz *= 0.985f;

        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].z += particles[i].vz;

        // Fade out once absorbed into the star (faster — done by ~100s)
        float pAlpha = 1.0f;
        if (cycleTime > 70.0f) pAlpha = 1.0f - (cycleTime - 70.0f) / 40.0f;
        if (pAlpha < 0.0f) pAlpha = 0.0f;

        if (pAlpha > 0.01f) {
            // Color evolution: blue -> red -> yellow as they collapse
            float colorT = 0.0f;
            if (cycleTime > 20.0f) colorT = (cycleTime - 20.0f) / 80.0f;
            if (colorT > 1.0f) colorT = 1.0f;

            float pr, pg, pb;
            if (colorT < 0.5f) {
                // Blue -> Red
                float ct = colorT * 2.0f;
                pr = lerp(particles[i].r, 0.9f, ct);
                pg = lerp(particles[i].g, 0.15f, ct);
                pb = lerp(particles[i].b, 0.1f, ct);
            } else {
                // Red -> Yellow/White
                float ct = (colorT - 0.5f) * 2.0f;
                pr = lerp(0.9f, 1.0f, ct);
                pg = lerp(0.15f, 0.8f, ct);
                pb = lerp(0.1f, 0.3f, ct);
            }

            glColor4f(pr, pg, pb, pAlpha * 0.7f);
            glVertex3f(particles[i].x, particles[i].y, particles[i].z);
        }
    }
    glEnd();
    glDepthMask(GL_TRUE);

    // --- 5. Supernova Debris ---
    if (debrisActive) {
        glDepthMask(GL_FALSE);
        glPointSize(2.5f);
        glBegin(GL_POINTS);
        int aliveCount = 0;
        for (int i = 0; i < NUM_DEBRIS; i++) {
            if (debris[i].life > 0.0f) {
                aliveCount++;
                debris[i].x += debris[i].vx;
                debris[i].y += debris[i].vy;
                debris[i].z += debris[i].vz;
                // Slow down over time
                debris[i].vx *= 0.997f;
                debris[i].vy *= 0.997f;
                debris[i].vz *= 0.997f;
                debris[i].life -= 0.0008f;
                if (debris[i].life < 0.0f) debris[i].life = 0.0f;

                // Color cools from white/orange to dark red over lifetime
                float lr = debris[i].r * debris[i].life;
                float lg = debris[i].g * debris[i].life * debris[i].life;
                float lb = debris[i].b * debris[i].life * debris[i].life * debris[i].life;

                glColor4f(lr, lg, lb, debris[i].life * 0.8f);
                glVertex3f(debris[i].x, debris[i].y, debris[i].z);
            }
        }
        glEnd();
        glDepthMask(GL_TRUE);
        if (aliveCount == 0) debrisActive = 0;
    }

    // --- 5b. Expanding Shockwave Ring (nearby supernova at 30-40s) ---
    if (cycleTime >= 30.0f && cycleTime < 42.0f) {
        float shockT = cycleTime - 30.0f;
        float shockRadius = shockT * 20.0f;
        float shockAlpha = 1.0f - shockT / 12.0f;
        if (shockAlpha > 0.01f) {
            glDepthMask(GL_FALSE);
            glLineWidth(2.5f);
            glBegin(GL_LINE_LOOP);
            for (int seg = 0; seg < 120; seg++) {
                float a = (float)seg / 120.0f * 2.0f * M_PI;
                float wave = 1.0f + 0.1f * sin(a * 12.0f + globalTime * 5.0f);
                glColor4f(0.6f, 0.4f, 1.0f, shockAlpha * 0.5f);
                glVertex3f(cos(a) * shockRadius * wave, sin(a * 3.0f) * 2.0f, sin(a) * shockRadius * wave);
            }
            glEnd();
            // Second ring, offset
            glBegin(GL_LINE_LOOP);
            for (int seg = 0; seg < 90; seg++) {
                float a = (float)seg / 90.0f * 2.0f * M_PI;
                glColor4f(0.8f, 0.5f, 0.9f, shockAlpha * 0.3f);
                glVertex3f(cos(a) * shockRadius * 0.7f, 3.0f + sin(a * 2.0f) * 1.5f, sin(a) * shockRadius * 0.7f);
            }
            glEnd();
            glLineWidth(1.0f);
            glDepthMask(GL_TRUE);
        }
    }

    // --- 5c. Protostellar Bipolar Jets (60-90s) ---
    if (cycleTime >= 60.0f && cycleTime < 92.0f) {
        float jetAlpha;
        if (cycleTime < 65.0f)
            jetAlpha = (cycleTime - 60.0f) / 5.0f;
        else if (cycleTime < 88.0f)
            jetAlpha = 1.0f;
        else
            jetAlpha = 1.0f - (cycleTime - 88.0f) / 4.0f;

        if (jetAlpha > 0.01f) {
            glDepthMask(GL_FALSE);
            // Draw jet beams as lines radiating from poles
            float jetLength = 30.0f + sin(globalTime * 2.0f) * 8.0f;
            float jetWidth = finalScale * 0.3f;

            // Top jet (positive Y)
            glBegin(GL_TRIANGLE_STRIP);
            for (int seg = 0; seg <= 40; seg++) {
                float t2 = (float)seg / 40.0f;
                float y = t2 * jetLength;
                float width = jetWidth * (1.0f - t2 * 0.8f);
                float wobble = sin(t2 * 10.0f + globalTime * 4.0f) * width * 0.3f;
                float brightness = 1.0f - t2 * 0.7f;
                glColor4f(0.4f * brightness, 0.6f * brightness, 1.0f * brightness, jetAlpha * brightness * 0.6f);
                glVertex3f(-width + wobble, y, 0.0f);
                glVertex3f(width + wobble, y, 0.0f);
            }
            glEnd();

            // Bottom jet (negative Y) — mirror
            glBegin(GL_TRIANGLE_STRIP);
            for (int seg = 0; seg <= 40; seg++) {
                float t2 = (float)seg / 40.0f;
                float y = -t2 * jetLength;
                float width = jetWidth * (1.0f - t2 * 0.8f);
                float wobble = sin(t2 * 10.0f + globalTime * 4.0f + 1.0f) * width * 0.3f;
                float brightness = 1.0f - t2 * 0.7f;
                glColor4f(0.4f * brightness, 0.6f * brightness, 1.0f * brightness, jetAlpha * brightness * 0.6f);
                glVertex3f(-width + wobble, y, 0.0f);
                glVertex3f(width + wobble, y, 0.0f);
            }
            glEnd();

            // Jet particles — small dots along the jets
            glPointSize(2.0f);
            glBegin(GL_POINTS);
            for (int i = 0; i < 60; i++) {
                float t2 = ((float)((i + (int)(globalTime * 40.0f)) % 60)) / 60.0f;
                float y = t2 * jetLength * ((i % 2 == 0) ? 1.0f : -1.0f);
                float spread = (1.0f - t2) * jetWidth * 1.5f;
                float px2 = (sin(i * 1.7f + globalTime * 3.0f)) * spread;
                float pz2 = (cos(i * 2.3f + globalTime * 2.5f)) * spread;
                float brightness = 1.0f - t2 * 0.8f;
                glColor4f(0.5f * brightness, 0.7f * brightness, 1.0f, jetAlpha * brightness * 0.5f);
                glVertex3f(px2, y, pz2);
            }
            glEnd();

            glDepthMask(GL_TRUE);
        }
    }

    // --- 5d. Solar Flares / Prominences (120-200s) ---
    if (cycleTime >= 120.0f && cycleTime < 200.0f) {
        float flareAlpha;
        if (cycleTime < 125.0f)
            flareAlpha = (cycleTime - 120.0f) / 5.0f;
        else if (cycleTime < 195.0f)
            flareAlpha = 1.0f;
        else
            flareAlpha = 1.0f - (cycleTime - 195.0f) / 5.0f;

        if (flareAlpha > 0.01f) {
            glDepthMask(GL_FALSE);
            // Draw several arc-shaped flares
            for (int f = 0; f < NUM_FLARES; f++) {
                float fAngle = (float)f / NUM_FLARES * 2.0f * M_PI + globalTime * 0.1f;
                float arcH = 3.0f + 2.0f * sin(globalTime * 0.8f + f * 1.5f);
                float baseR = finalScale * 1.05f;

                glPushMatrix();
                glRotatef(fAngle * 180.0f / M_PI, 0.0f, 1.0f, 0.0f);

                glBegin(GL_LINE_STRIP);
                for (int seg = 0; seg <= 30; seg++) {
                    float t2 = (float)seg / 30.0f;
                    float arcAngle = t2 * M_PI;
                    float r = baseR + sin(arcAngle) * arcH;
                    float y = cos(arcAngle) * arcH * 0.5f;
                    float flicker = 0.8f + 0.2f * sin(globalTime * 5.0f + t2 * 8.0f);
                    float brightness = sin(arcAngle);
                    glColor4f(
                        1.0f * flicker,
                        0.5f * brightness * flicker,
                        0.1f * brightness,
                        flareAlpha * brightness * 0.7f
                    );
                    glVertex3f(r, y, 0.0f);
                }
                glEnd();

                glPopMatrix();
            }
            glDepthMask(GL_TRUE);
        }
    }

    // --- 6. Solar System Scene (Main Sequence: 130-200s) ---
    if (cycleTime >= 128.0f && cycleTime < 205.0f) {
        float sceneAlpha;
        // Fade in 128-135s
        if (cycleTime < 135.0f)
            sceneAlpha = (cycleTime - 128.0f) / 7.0f;
        // Full visibility 135-195s
        else if (cycleTime < 195.0f)
            sceneAlpha = 1.0f;
        // Fade out 195-205s
        else
            sceneAlpha = 1.0f - (cycleTime - 195.0f) / 10.0f;

        if (sceneAlpha > 0.01f) {
            // Draw each planet
            for (int p = 0; p < NUM_PLANETS; p++) {
                float orbitAngle = globalTime * planets[p].orbitSpeed;

                // --- Draw orbit path (subtle dotted ring) ---
                glDisable(GL_DEPTH_TEST);
                glLineWidth(1.0f);
                glBegin(GL_LINE_LOOP);
                for (int seg = 0; seg < 180; seg++) {
                    float a = (float)seg / 180.0f * 2.0f * M_PI;
                    float ox = cos(a) * planets[p].orbitRadius;
                    float oz = sin(a) * planets[p].orbitRadius;
                    float oy = oz * sin(planets[p].orbitTilt * M_PI / 180.0f);
                    oz = oz * cos(planets[p].orbitTilt * M_PI / 180.0f);
                    glColor4f(0.3f, 0.35f, 0.5f, sceneAlpha * 0.15f);
                    glVertex3f(ox, oy, oz);
                }
                glEnd();
                glEnable(GL_DEPTH_TEST);

                // --- Planet position ---
                float px = cos(orbitAngle) * planets[p].orbitRadius;
                float pz = sin(orbitAngle) * planets[p].orbitRadius;
                float py = pz * sin(planets[p].orbitTilt * M_PI / 180.0f);
                pz = pz * cos(planets[p].orbitTilt * M_PI / 180.0f);

                glPushMatrix();
                glTranslatef(px, py, pz);

                // Self-rotation
                glRotatef(planets[p].axisTilt, 0.0f, 0.0f, 1.0f);
                glRotatef(globalTime * planets[p].spinSpeed * 30.0f, 0.0f, 1.0f, 0.0f);

                // Planet body - use lighting for 3D look
                glEnable(GL_LIGHTING);
                glEnable(GL_LIGHT0);
                float lightPos[] = {0.0f - px, 0.0f - py, 0.0f - pz, 0.0f}; // Light from star
                glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
                float starLight[] = {1.0f, 0.95f, 0.8f, 1.0f};
                glLightfv(GL_LIGHT0, GL_DIFFUSE, starLight);
                float ambient[] = {0.08f, 0.08f, 0.12f, 1.0f};
                glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);

                float matDiffuse[] = {
                    planets[p].r * sceneAlpha,
                    planets[p].g * sceneAlpha,
                    planets[p].b * sceneAlpha,
                    sceneAlpha
                };
                float matAmbient[] = {
                    planets[p].r * 0.15f * sceneAlpha,
                    planets[p].g * 0.15f * sceneAlpha,
                    planets[p].b * 0.15f * sceneAlpha,
                    sceneAlpha
                };
                float matSpec[] = {0.3f, 0.3f, 0.3f, 1.0f};
                glMaterialfv(GL_FRONT, GL_DIFFUSE, matDiffuse);
                glMaterialfv(GL_FRONT, GL_AMBIENT, matAmbient);
                glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
                glMaterialf(GL_FRONT, GL_SHININESS, 20.0f);

                glutSolidSphere(planets[p].planetRadius, 32, 32);

                glDisable(GL_LIGHTING);

                // --- Planet Ring (if applicable) ---
                if (planets[p].ringOuter > 0.0f) {
                    glDepthMask(GL_FALSE);
                    glBegin(GL_TRIANGLE_STRIP);
                    for (int seg = 0; seg <= 120; seg++) {
                        float a = (float)seg / 120.0f * 2.0f * M_PI;
                        float cs = cos(a), sn = sin(a);
                        glColor4f(planets[p].ringR, planets[p].ringG, planets[p].ringB, sceneAlpha * 0.4f);
                        glVertex3f(cs * planets[p].ringInner, 0.0f, sn * planets[p].ringInner);
                        glColor4f(planets[p].ringR * 0.6f, planets[p].ringG * 0.6f, planets[p].ringB * 0.6f, sceneAlpha * 0.15f);
                        glVertex3f(cs * planets[p].ringOuter, 0.0f, sn * planets[p].ringOuter);
                    }
                    glEnd();
                    glDepthMask(GL_TRUE);
                }

                glPopMatrix();

                // --- Moons ---
                for (int m = 0; m < planets[p].numMoons && m < 3; m++) {
                    float moonAngle = globalTime * planets[p].moonSpeed[m];
                    float mx = px + cos(moonAngle) * planets[p].moonOrbitR[m];
                    float mz = pz + sin(moonAngle) * planets[p].moonOrbitR[m];
                    float my = py + sin(moonAngle * 0.5f) * 0.2f;

                    glPushMatrix();
                    glTranslatef(mx, my, mz);
                    glColor4f(
                        planets[p].moonR[m] * sceneAlpha,
                        planets[p].moonG[m] * sceneAlpha,
                        planets[p].moonB[m] * sceneAlpha,
                        sceneAlpha
                    );
                    glutSolidSphere(planets[p].moonSize[m], 16, 16);
                    glPopMatrix();
                }
            }

            // --- Asteroid Belt (between Mars and Jupiter orbits) ---
            if (asteroidsInitialized) {
                glDepthMask(GL_FALSE);
                for (int i = 0; i < NUM_ASTEROIDS; i++) {
                    float a = asteroids[i].angle + globalTime * asteroids[i].speed;
                    float ax = cos(a) * asteroids[i].orbitR;
                    float az = sin(a) * asteroids[i].orbitR;
                    float ay = asteroids[i].y_off;

                    glPushMatrix();
                    glTranslatef(ax, ay, az);
                    // Tumble the asteroid
                    glRotatef(globalTime * 50.0f + i * 37.0f, 1.0f, 0.7f, 0.3f);
                    glColor4f(
                        asteroids[i].r * sceneAlpha,
                        asteroids[i].g * sceneAlpha,
                        asteroids[i].b * sceneAlpha,
                        sceneAlpha * 0.8f
                    );
                    glutSolidSphere(asteroids[i].size, 6, 6);
                    glPopMatrix();
                }
                glDepthMask(GL_TRUE);
            }
        }
    }

    // --- 7. Binary Companion Star (120-200s) ---
    if (cycleTime >= 118.0f && cycleTime < 200.0f) {
        float compAlpha;
        if (cycleTime < 125.0f)
            compAlpha = (cycleTime - 118.0f) / 7.0f;
        else if (cycleTime < 192.0f)
            compAlpha = 1.0f;
        else
            compAlpha = 1.0f - (cycleTime - 192.0f) / 8.0f;

        if (compAlpha > 0.01f) {
            float compOrbitAngle = globalTime * 0.015f;
            float compDist = 90.0f;
            float cx = cos(compOrbitAngle) * compDist;
            float cz = sin(compOrbitAngle) * compDist;
            float cy = sin(compOrbitAngle * 0.3f) * 10.0f;

            // Companion star glow (reddish dwarf)
            glDepthMask(GL_FALSE);

            // Outer glow halo
            glPushMatrix();
            glTranslatef(cx, cy, cz);
            glColor4f(1.0f, 0.3f, 0.15f, compAlpha * 0.08f);
            glutSolidSphere(4.5f, 32, 32);
            glColor4f(1.0f, 0.45f, 0.2f, compAlpha * 0.2f);
            glutSolidSphere(3.0f, 32, 32);
            // Core
            glColor4f(1.0f, 0.6f, 0.35f, compAlpha * 0.9f);
            glutSolidSphere(1.8f, 32, 32);
            // Bright hot center
            glColor4f(1.0f, 0.9f, 0.7f, compAlpha);
            glutSolidSphere(1.0f, 24, 24);
            glPopMatrix();

            // Gravitational tether line (subtle)
            glBegin(GL_LINES);
            glColor4f(0.5f, 0.3f, 0.8f, compAlpha * 0.06f);
            glVertex3f(0.0f, 0.0f, 0.0f);
            glColor4f(1.0f, 0.5f, 0.3f, compAlpha * 0.06f);
            glVertex3f(cx, cy, cz);
            glEnd();

            glDepthMask(GL_TRUE);
        }
    }

    // --- 8. Accretion Disk Rings (Red Giant phase: 190-235s) ---
    if (cycleTime >= 188.0f && cycleTime < 237.0f) {
        float diskAlpha;
        if (cycleTime < 195.0f)
            diskAlpha = (cycleTime - 188.0f) / 7.0f;
        else if (cycleTime < 228.0f)
            diskAlpha = 1.0f;
        else
            diskAlpha = 1.0f - (cycleTime - 228.0f) / 9.0f;

        if (diskAlpha > 0.01f) {
            glDepthMask(GL_FALSE);
            // Multiple concentric rings with different colors
            float ringDefs[][5] = {
                // innerR, outerR, r, g, b
                {finalScale * 1.5f, finalScale * 2.5f, 1.0f, 0.6f, 0.15f},
                {finalScale * 2.8f, finalScale * 3.8f, 0.9f, 0.4f, 0.1f},
                {finalScale * 4.2f, finalScale * 5.5f, 0.7f, 0.25f, 0.08f},
                {finalScale * 6.0f, finalScale * 8.0f, 0.5f, 0.15f, 0.05f}
            };
            int numRings = 4;

            for (int ring = 0; ring < numRings; ring++) {
                float innerR = ringDefs[ring][0];
                float outerR = ringDefs[ring][1];
                float rr = ringDefs[ring][2];
                float rg = ringDefs[ring][3];
                float rb = ringDefs[ring][4];

                // Rotate the disk slightly
                glPushMatrix();
                glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
                glRotatef(globalTime * (3.0f - ring * 0.5f), 0.0f, 1.0f, 0.0f);

                glBegin(GL_TRIANGLE_STRIP);
                for (int seg = 0; seg <= 180; seg++) {
                    float a = (float)seg / 180.0f * 2.0f * M_PI;
                    float cs = cos(a), sn = sin(a);
                    // Wave perturbation for organic look
                    float wave = 1.0f + 0.05f * sin(a * 8.0f + globalTime * 2.0f);

                    glColor4f(rr, rg, rb, diskAlpha * 0.5f);
                    glVertex3f(cs * innerR * wave, sin(a * 3.0f + globalTime) * 0.3f, sn * innerR * wave);
                    glColor4f(rr * 0.4f, rg * 0.4f, rb * 0.4f, diskAlpha * 0.1f);
                    glVertex3f(cs * outerR * wave, sin(a * 5.0f + globalTime * 0.7f) * 0.5f, sn * outerR * wave);
                }
                glEnd();

                glPopMatrix();
            }
            glDepthMask(GL_TRUE);
        }
    }

    // --- 9. Planetary Nebula Shell (White Dwarf: 250-300s) ---
    if (cycleTime >= 248.0f && nebulaShellInitialized) {
        float nebAlpha;
        if (cycleTime < 255.0f)
            nebAlpha = (cycleTime - 248.0f) / 7.0f;
        else
            nebAlpha = 1.0f;

        float shellExpansion = (cycleTime - 248.0f) * 1.8f; // Expanding radius
        if (shellExpansion > 80.0f) shellExpansion = 80.0f;

        glDepthMask(GL_FALSE);
        glPointSize(2.5f);
        glBegin(GL_POINTS);
        for (int i = 0; i < NUM_NEBULA_SHELL; i++) {
            float theta = nebulaShell[i].theta + globalTime * 0.02f;
            float phi = nebulaShell[i].phi;
            float r = shellExpansion + nebulaShell[i].r_offset;

            // Bipolar shape: pinched at equator, expanded at poles
            float bipolar = 0.6f + 0.4f * fabs(cos(phi));
            r *= bipolar;

            float sx = r * sin(phi) * cos(theta);
            float sy = r * cos(phi);
            float sz = r * sin(phi) * sin(theta);

            // Pulsing glow
            float pulse = 0.7f + 0.3f * sin(globalTime * 1.5f + nebulaShell[i].phase);
            float distFade = 1.0f - (r / 85.0f);
            if (distFade < 0.0f) distFade = 0.0f;

            glColor4f(
                nebulaShell[i].r * pulse,
                nebulaShell[i].g * pulse,
                nebulaShell[i].b * pulse,
                nebAlpha * distFade * 0.6f
            );
            glVertex3f(sx, sy, sz);
        }
        glEnd();

        // Inner glowing ring of the nebula
        float ringR = shellExpansion * 0.5f;
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        for (int seg = 0; seg < 120; seg++) {
            float a = (float)seg / 120.0f * 2.0f * M_PI;
            float wave = 1.0f + 0.08f * sin(a * 6.0f + globalTime * 3.0f);
            float glow = 0.5f + 0.5f * sin(globalTime * 2.0f + a * 2.0f);
            glColor4f(
                0.3f + 0.4f * glow,
                0.7f * glow,
                0.9f,
                nebAlpha * 0.4f
            );
            glVertex3f(cos(a) * ringR * wave, sin(a * 2.0f + globalTime) * 1.5f, sin(a) * ringR * wave);
        }
        glEnd();
        glLineWidth(1.0f);

        glDepthMask(GL_TRUE);
    }

    // --- 10. Subtitle with fade ---
    const char* subText;
    float subAlpha;
    getSubtitle(cycleTime, &subText, &subAlpha);
    renderText(subText, subAlpha);

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (float)w / (float)h, 0.1f, 1200.0f);
}

void timer(int value) {
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    float dt = (currentTime - lastTime) / 1000.0f;
    lastTime = currentTime;

    float prevT = fmod(globalTime, 300.0f);
    globalTime += dt;
    float currT = fmod(globalTime, 300.0f);

    // Spawn debris at supernova peak (now at 235s)
    if (prevT < 235.0f && currT >= 235.0f) {
        spawnDebris();
    }

    // Reset on loop
    if (prevT > 295.0f && currT < 5.0f) {
        resetParticles();
        debrisActive = 0;
    }

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1280, 720);
    glutInitWindowPosition(50, 50);
    glutCreateWindow("Stellar Evolution");

    initGL();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);

    lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timer, 0);

    glutMainLoop();
    return 0;
}
