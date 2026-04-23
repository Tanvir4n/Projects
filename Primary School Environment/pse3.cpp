#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>


float carX[5] = {-1, -0.7, -0.3, 0.2, 0.6};
float cloud[4] = {-0.9, -0.3, 0.2, 0.7};
float birdX = -1.0;
float personX = -0.8;

bool rain = false;
bool night = false;

struct Rain {
    float x;
    float y;
};

Rain drop[300];
float starX[100];
float starY[100];

// =============================================
// TRANSFORMATION VARIABLES
// =============================================

// --- TRANSLATION ---
float sunOffsetX     = 0.0f;   // 'i'/'k' keys move sun left/right
float sunOffsetY     = 0.0f;   // 'u'/'j' keys move sun up/down

// --- SCALING ---
float treeScale      = 1.0f;   // '+'/'-' keys scale trees
float cloudScale     = 1.0f;   // '['/']' keys scale clouds

// --- ROTATION ---
float sunRotAngle    = 0.0f;   // Sun rotates automatically (ray spin)
float windmillAngle  = 0.0f;   // Windmill blades rotate (decorative)
float carTiltAngle   = 0.0f;   // Cars tilt slightly (wobble effect)

// =============================================
// WINDOW TO VIEWPORT CONVERSION
// =============================================
void ndcToPixel(float nx, float ny, int &px, int &py) {
    px = (int)((nx + 1.0f) * 0.5f * 1000);
    py = (int)((ny + 1.0f) * 0.5f * 700);
}
void pixelToNDC(int px, int py, float &nx, float &ny) {
    nx = (px / 500.0f) - 1.0f;
    ny = (py / 350.0f) - 1.0f;
}
void drawPixel(int px, int py) {
    float nx, ny;
    pixelToNDC(px, py, nx, ny);
    glBegin(GL_POINTS);
    glVertex2f(nx, ny);
    glEnd();
}

// =============================================
// DDA LINE ALGORITHM
// =============================================
void ddaLine(float x1, float y1, float x2, float y2) {
    int px1, py1, px2, py2;
    ndcToPixel(x1, y1, px1, py1);
    ndcToPixel(x2, y2, px2, py2);
    int dx = px2 - px1, dy = py2 - py1;
    int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    if (steps == 0) { drawPixel(px1, py1); return; }
    float xInc = dx / (float)steps, yInc = dy / (float)steps;
    float x = px1, y = py1;
    for (int i = 0; i <= steps; i++) {
        drawPixel((int)round(x), (int)round(y));
        x += xInc; y += yInc;
    }
}

// =============================================
// BRESENHAM'S LINE ALGORITHM
// =============================================
void bresenhamLine(float x1, float y1, float x2, float y2) {
    int px1, py1, px2, py2;
    ndcToPixel(x1, y1, px1, py1);
    ndcToPixel(x2, y2, px2, py2);
    int dx = abs(px2-px1), dy = abs(py2-py1);
    int sx = (px1<px2)?1:-1, sy = (py1<py2)?1:-1;
    int err = dx - dy;
    int x = px1, y = py1;
    while (true) {
        drawPixel(x, y);
        if (x==px2 && y==py2) break;
        int e2 = 2*err;
        if (e2 > -dy) { err -= dy; x += sx; }
        if (e2 <  dx) { err += dx; y += sy; }
    }
}

// =============================================
// MIDPOINT CIRCLE ALGORITHMS
// =============================================
void midpointCircle(float cx, float cy, float r) {
    int pcx, pcy;
    ndcToPixel(cx, cy, pcx, pcy);
    int pr = (int)(r * 500);
    if (pr <= 0) pr = 1;
    int x = 0, y = pr, d = 1 - pr;
    auto plot8 = [&](int ox, int oy) {
        drawPixel(pcx+ox,pcy+oy); drawPixel(pcx-ox,pcy+oy);
        drawPixel(pcx+ox,pcy-oy); drawPixel(pcx-ox,pcy-oy);
        drawPixel(pcx+oy,pcy+ox); drawPixel(pcx-oy,pcy+ox);
        drawPixel(pcx+oy,pcy-ox); drawPixel(pcx-oy,pcy-ox);
    };
    plot8(x, y);
    while (x < y) {
        x++;
        if (d < 0) d += 2*x+1;
        else { y--; d += 2*(x-y)+1; }
        plot8(x, y);
    }
}

void midpointCircleFilled(float cx, float cy, float r) {
    int pcx, pcy;
    ndcToPixel(cx, cy, pcx, pcy);
    int pr = (int)(r * 500);
    if (pr <= 0) { drawPixel(pcx, pcy); return; }
    int x = 0, y = pr, d = 1 - pr;
    auto hline = [&](int x0, int x1, int py) {
        for (int i = x0; i <= x1; i++) drawPixel(i, py);
    };
    hline(pcx-y, pcx+y, pcy);
    while (x < y) {
        x++;
        if (d < 0) d += 2*x+1;
        else { y--; d += 2*(x-y)+1; }
        hline(pcx-x,pcx+x,pcy+y); hline(pcx-x,pcx+x,pcy-y);
        hline(pcx-y,pcx+y,pcy+x); hline(pcx-y,pcx+y,pcy-x);
    }
}

void circle(float cx, float cy, float r) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < 360; i++) {
        float t = i * 3.1416f / 180.0f;
        glVertex2f(cx + r*cos(t), cy + r*sin(t));
    }
    glEnd();
}

// =============================================
// GRADIENT SKY
// =============================================
void gradientSky() {
    glBegin(GL_QUADS);
    if (night) glColor3f(0.02f,0.02f,0.15f); else glColor3f(0.2f,0.45f,0.9f);
    glVertex2f(-1,1); glVertex2f(1,1);
    if (night) glColor3f(0.05f,0.05f,0.2f);  else glColor3f(0.75f,0.85f,1.0f);
    glVertex2f(1,-1); glVertex2f(-1,-1);
    glEnd();
}

// =============================================
// SUN — TRANSLATION + ROTATION applied
// Translation: sunOffsetX, sunOffsetY move the sun
// Rotation: sunRotAngle spins the rays around sun center
// =============================================
void sun() {
    float cx = 0.8f + sunOffsetX;
    float cy = 0.75f + sunOffsetY;

    // Sun body (filled circle — no matrix needed for raster algo)
    glColor3f(1.0f, 0.9f, 0.2f);
    glPointSize(1.5f);
    midpointCircleFilled(cx, cy, 0.07f);

    // Rays — use glPushMatrix + glTranslatef + glRotatef
    // ROTATION: rays rotate around sun center by sunRotAngle
    // TRANSLATION: sun moved to cx, cy
    glPushMatrix();
        glTranslatef(cx, cy, 0.0f);      // TRANSLATION: move origin to sun center
        glRotatef(sunRotAngle, 0,0,1);   // ROTATION: spin rays around Z-axis

        glColor3f(1.0f, 0.7f, 0.0f);
        glPointSize(1.0f);
        for (int i = 0; i < 16; i++) {
            float a = i * 22.5f * 3.1416f / 180.0f;
            float x1 = 0.09f * cos(a), y1 = 0.09f * sin(a);
            float x2 = 0.16f * cos(a), y2 = 0.16f * sin(a);
            // Draw rays in local (translated+rotated) space
            glBegin(GL_LINES);
            glVertex2f(x1, y1);
            glVertex2f(x2, y2);
            glEnd();
        }
    glPopMatrix();
}

// =============================================
// MOON
// =============================================
void moon() {
    glColor3f(1.0f, 1.0f, 1.0f);
    glPointSize(2.0f);
    midpointCircleFilled(0.8f + sunOffsetX, 0.75f + sunOffsetY, 0.06f);
}

void stars() {
    glColor3f(1,1,1);
    glBegin(GL_POINTS);
    for (int i = 0; i < 100; i++)
        glVertex2f(starX[i], starY[i]);
    glEnd();
}

// =============================================
// CLOUD — SCALING applied
// cloudScale controlled by '[' and ']' keys
// glScalef scales cloud puffs around cloud center
// =============================================
void cloudDraw(float x, float y) {
    glPointSize(1.5f);

    // SCALING: push matrix, translate to cloud center, scale, draw, pop
    glPushMatrix();
        glTranslatef(x + 0.075f, y + 0.02f, 0.0f);  // TRANSLATION: cloud anchor
        glScalef(cloudScale, cloudScale, 1.0f);       // SCALING: uniform scale
        glTranslatef(-(x + 0.075f), -(y + 0.02f), 0.0f); // translate back

        if (rain) glColor3f(0.45f,0.45f,0.45f); else glColor3f(0.85f,0.85f,0.85f);
        midpointCircleFilled(x+0.03f, y-0.02f, 0.05f);
        midpointCircleFilled(x+0.09f, y-0.02f, 0.05f);
        midpointCircleFilled(x+0.15f, y-0.02f, 0.05f);
        if (rain) glColor3f(0.55f,0.55f,0.55f); else glColor3f(1.0f,1.0f,1.0f);
        midpointCircleFilled(x,         y,         0.05f);
        midpointCircleFilled(x+0.05f,   y+0.02f,   0.06f);
        midpointCircleFilled(x+0.10f,   y+0.03f,   0.06f);
        midpointCircleFilled(x+0.15f,   y+0.01f,   0.05f);
        midpointCircleFilled(x+0.04f,   y+0.05f,   0.04f);
        midpointCircleFilled(x+0.10f,   y+0.06f,   0.04f);
    glPopMatrix();
}

// =============================================
// BIRD — DDA lines
// =============================================
void bird(float x, float y) {
    glColor3f(0,0,0);
    glPointSize(1.0f);
    ddaLine(x,         y,         x+0.015f, y+0.015f);
    ddaLine(x+0.015f,  y+0.015f,  x+0.03f,  y);
    ddaLine(x+0.03f,   y,         x+0.045f, y+0.015f);
    ddaLine(x+0.045f,  y+0.015f,  x+0.06f,  y);
    glPointSize(3);
    glBegin(GL_POINTS); glVertex2f(x+0.03f, y); glEnd();
    glPointSize(1.0f);
}

// =============================================
// GRASS
// =============================================
void grass() {
    glColor3f(0.35f,0.75f,0.35f);
    glBegin(GL_QUADS);
    glVertex2f(-1,-0.6f); glVertex2f(1,-0.6f);
    glVertex2f(1,-0.3f);  glVertex2f(-1,-0.3f);
    glEnd();
}

// =============================================
// ROAD
// =============================================
void road() {
    glColor3f(0.4f,0.4f,0.4f);
    glBegin(GL_QUADS);
    glVertex2f(-1,-0.6f); glVertex2f(1,-0.6f);
    glVertex2f(1,-0.9f);  glVertex2f(-1,-0.9f);
    glEnd();
    glColor3f(1,1,1);
    glPointSize(3.0f);
    for (float i = -0.9f; i < 0.9f; i += 0.25f) {
        for (int row = 0; row < 4; row++) {
            float yOff = -0.755f + row*0.002f;
            bresenhamLine(i, yOff, i+0.12f, yOff);
        }
    }
    glPointSize(1.0f);
}

// =============================================
// ZEBRA CROSSING
// =============================================
void zebra() {
    glColor3f(1,1,1);
    glPointSize(3.0f);
    for (float y = -0.62f; y > -0.88f; y -= 0.07f) {
        for (int row = 0; row < 5; row++) {
            float yOff = y - row*0.004f;
            bresenhamLine(0.50f, yOff, 0.70f, yOff);
        }
    }
    glPointSize(1.0f);
}

// =============================================
// BUILDING
// =============================================
void building(float x, float h) {
    if      (x < -0.8f) glColor3f(0.6f,0.75f,0.95f);
    else if (x < -0.6f) glColor3f(0.85f,0.7f,0.9f);
    else if (x <  0.3f) glColor3f(0.7f,0.85f,0.7f);
    else                glColor3f(0.95f,0.75f,0.6f);
    glBegin(GL_QUADS);
    glVertex2f(x,-0.45f); glVertex2f(x+0.2f,-0.45f);
    glVertex2f(x+0.2f,h); glVertex2f(x,h);
    glEnd();
    if (night) glColor3f(1.0f,0.9f,0.4f); else glColor3f(0.25f,0.45f,0.75f);
    for (float yw = -0.40f; yw < h; yw += 0.1f)
        for (float iw = x+0.03f; iw < x+0.17f; iw += 0.06f) {
            glBegin(GL_QUADS);
            glVertex2f(iw,yw); glVertex2f(iw+0.035f,yw);
            glVertex2f(iw+0.035f,yw+0.05f); glVertex2f(iw,yw+0.05f);
            glEnd();
        }
}

// =============================================
// SCHOOL
// =============================================
void school() {
    float s = -0.75f;
    glColor3f(0.90f,0.40f,0.35f);
    glBegin(GL_QUADS);
    glVertex2f(-0.05f+s,-0.45f); glVertex2f(0.23f+s,-0.45f);
    glVertex2f(0.23f+s,0.28f);   glVertex2f(-0.05f+s,0.28f);
    glEnd();
    glColor3f(0.92f,0.55f,0.45f);
    glBegin(GL_QUADS);
    glVertex2f(-0.28f+s,-0.45f); glVertex2f(-0.05f+s,-0.45f);
    glVertex2f(-0.05f+s,0.18f);  glVertex2f(-0.28f+s,0.18f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2f(0.23f+s,-0.45f); glVertex2f(0.46f+s,-0.45f);
    glVertex2f(0.46f+s,0.18f);  glVertex2f(0.23f+s,0.18f);
    glEnd();
    glColor3f(0.85f,0.85f,0.85f);
    glBegin(GL_QUADS);
    glVertex2f(-0.30f+s,0.18f); glVertex2f(0.48f+s,0.18f);
    glVertex2f(0.43f+s,0.24f);  glVertex2f(-0.25f+s,0.24f);
    glEnd();
    glColor3f(0.95f,0.95f,0.95f);
    glBegin(GL_QUADS);
    glVertex2f(0.03f+s,-0.45f); glVertex2f(0.15f+s,-0.45f);
    glVertex2f(0.15f+s,0.10f);  glVertex2f(0.03f+s,0.10f);
    glEnd();
    glColor3f(0.92f,0.92f,0.92f);
    for (float x = 0.05f; x <= 0.13f; x += 0.04f) {
        glBegin(GL_QUADS);
        glVertex2f(x+s,-0.45f); glVertex2f(x+s+0.015f,-0.45f);
        glVertex2f(x+s+0.015f,0.10f); glVertex2f(x+s,0.10f);
        glEnd();
    }
    glColor3f(0.20f,0.45f,0.85f);
    glBegin(GL_QUADS);
    glVertex2f(0.08f+s,-0.45f); glVertex2f(0.11f+s,-0.45f);
    glVertex2f(0.11f+s,-0.20f); glVertex2f(0.08f+s,-0.20f);
    glEnd();
    if (night) glColor3f(1.0f,0.9f,0.4f); else glColor3f(0.45f,0.80f,0.98f);
    for (float y = -0.02f; y <= 0.10f; y += 0.12f)
        for (float x = -0.25f; x <= 0.36f; x += 0.18f) {
            if (x > -0.02f && x < 0.20f) continue;
            glBegin(GL_QUADS);
            glVertex2f(x+s,y); glVertex2f(x+s+0.08f,y);
            glVertex2f(x+s+0.08f,y+0.08f); glVertex2f(x+s,y+0.08f);
            glEnd();
        }
    glColor3f(0.75f,0.10f,0.10f);
    glBegin(GL_QUADS);
    glVertex2f(0.02f+s,0.24f); glVertex2f(0.16f+s,0.24f);
    glVertex2f(0.16f+s,0.30f); glVertex2f(0.02f+s,0.30f);
    glEnd();
    glColor3f(1,1,1);
    glRasterPos2f(0.04f+s, 0.262f);
    char text[] = "SCHOOL";
    for (int i = 0; i < 6; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, text[i]);
}

// =============================================
// BANK
// =============================================
void bank() {
    float s = -0.05f;
    glColor3f(0.72f,0.12f,0.22f);
    glBegin(GL_QUADS);
    glVertex2f(-0.08f+s,-0.45f); glVertex2f(0.20f+s,-0.45f);
    glVertex2f(0.20f+s,0.30f);   glVertex2f(-0.08f+s,0.30f);
    glEnd();
    glColor3f(0.55f,0.05f,0.15f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-0.10f+s,0.30f); glVertex2f(0.22f+s,0.30f); glVertex2f(0.06f+s,0.40f);
    glEnd();
    glColor3f(0.90f,0.75f,0.80f);
    glBegin(GL_QUADS);
    glVertex2f(0.00f+s,-0.45f); glVertex2f(0.12f+s,-0.45f);
    glVertex2f(0.12f+s,0.10f);  glVertex2f(0.00f+s,0.10f);
    glEnd();
    glColor3f(0.35f,0.05f,0.10f);
    glBegin(GL_QUADS);
    glVertex2f(0.045f+s,-0.45f); glVertex2f(0.075f+s,-0.45f);
    glVertex2f(0.075f+s,-0.20f); glVertex2f(0.045f+s,-0.20f);
    glEnd();
    glColor3f(0.45f,0.02f,0.10f);
    glBegin(GL_QUADS);
    glVertex2f(-0.02f+s,0.22f); glVertex2f(0.14f+s,0.22f);
    glVertex2f(0.14f+s,0.27f);  glVertex2f(-0.02f+s,0.27f);
    glEnd();
    glColor3f(1,1,1);
    glRasterPos2f(0.015f+s, 0.235f);
    char text[] = "BANK";
    for (int i = 0; i < 4; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, text[i]);
}

// =============================================
// POLICE STATION
// =============================================
void policeStation() {
    float s = 0.55f;
    glColor3f(0.20f,0.30f,0.45f);
    glBegin(GL_QUADS);
    glVertex2f(-0.05f+s,-0.45f); glVertex2f(0.23f+s,-0.45f);
    glVertex2f(0.23f+s,0.28f);   glVertex2f(-0.05f+s,0.28f);
    glEnd();
    glColor3f(0.15f,0.25f,0.40f);
    glBegin(GL_QUADS);
    glVertex2f(-0.25f+s,-0.45f); glVertex2f(-0.05f+s,-0.45f);
    glVertex2f(-0.05f+s,0.15f);  glVertex2f(-0.25f+s,0.15f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2f(0.23f+s,-0.45f); glVertex2f(0.43f+s,-0.45f);
    glVertex2f(0.43f+s,0.15f);  glVertex2f(0.23f+s,0.15f);
    glEnd();
    glColor3f(0.10f,0.15f,0.25f);
    glBegin(GL_QUADS);
    glVertex2f(-0.27f+s,0.15f); glVertex2f(0.45f+s,0.15f);
    glVertex2f(0.40f+s,0.22f);  glVertex2f(-0.22f+s,0.22f);
    glEnd();
    glColor3f(0.25f,0.35f,0.55f);
    glBegin(GL_QUADS);
    glVertex2f(0.06f+s,0.28f); glVertex2f(0.12f+s,0.28f);
    glVertex2f(0.12f+s,0.45f); glVertex2f(0.06f+s,0.45f);
    glEnd();
    glColor3f(1,0,0);
    glPointSize(2.0f);
    midpointCircleFilled(0.09f+s, 0.47f, 0.015f);
    glColor3f(0.85f,0.85f,0.9f);
    glBegin(GL_QUADS);
    glVertex2f(0.05f+s,-0.45f); glVertex2f(0.13f+s,-0.45f);
    glVertex2f(0.13f+s,0.08f);  glVertex2f(0.05f+s,0.08f);
    glEnd();
    glColor3f(0.10f,0.20f,0.45f);
    glBegin(GL_QUADS);
    glVertex2f(0.075f+s,-0.45f); glVertex2f(0.105f+s,-0.45f);
    glVertex2f(0.105f+s,-0.18f); glVertex2f(0.075f+s,-0.18f);
    glEnd();
    if (night) glColor3f(1.0f,0.9f,0.4f); else glColor3f(0.35f,0.70f,0.95f);
    for (float y = -0.05f; y <= 0.07f; y += 0.12f)
        for (float x = -0.23f; x <= 0.35f; x += 0.18f) {
            if (x > -0.01f && x < 0.19f) continue;
            glBegin(GL_QUADS);
            glVertex2f(x+s,y); glVertex2f(x+s+0.07f,y);
            glVertex2f(x+s+0.07f,y+0.07f); glVertex2f(x+s,y+0.07f);
            glEnd();
        }
    glColor3f(0.05f,0.10f,0.35f);
    glBegin(GL_QUADS);
    glVertex2f(0.02f+s,0.24f); glVertex2f(0.17f+s,0.24f);
    glVertex2f(0.17f+s,0.29f); glVertex2f(0.02f+s,0.29f);
    glEnd();
    glColor3f(1,1,1);
    glRasterPos2f(0.04f+s, 0.255f);
    char text[] = "POLICE";
    for (int i = 0; i < 6; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, text[i]);
}

// =============================================
// TREE — SCALING applied
// treeScale controlled by '+' and '-' keys
// glScalef scales the tree around its base
// =============================================
void tree(float x) {
    float baseX = x + 0.015f;
    float baseY = -0.60f;

    // SCALING: push matrix, translate to tree base, scale, draw centered tree
    glPushMatrix();
        glTranslatef(baseX, baseY, 0.0f);   // TRANSLATION: move to tree base
        glScalef(treeScale, treeScale, 1.0f); // SCALING: scale around base point
        glTranslatef(-baseX, -baseY, 0.0f); // translate back

        glColor3f(0.35f,0.18f,0.05f);
        glPointSize(3.0f);
        ddaLine(x+0.000f,-0.60f, x+0.000f,-0.48f);
        ddaLine(x+0.010f,-0.60f, x+0.010f,-0.48f);
        ddaLine(x+0.020f,-0.60f, x+0.020f,-0.48f);
        ddaLine(x+0.030f,-0.60f, x+0.030f,-0.48f);

        glPointSize(1.5f);
        glColor3f(0.1f,0.6f,0.2f);
        midpointCircleFilled(x+0.015f,-0.45f, 0.06f);
        glColor3f(0.1f,0.7f,0.2f);
        midpointCircleFilled(x+0.015f,-0.40f, 0.05f);
        glColor3f(0.1f,0.8f,0.2f);
        midpointCircleFilled(x+0.015f,-0.35f, 0.04f);
        glPointSize(1.0f);
    glPopMatrix();
}

// =============================================
// CAR — ROTATION applied (wobble tilt)
// carTiltAngle gives slight oscillating tilt
// Each car gets a slightly different phase
// =============================================
void car(float x, float r, float g, float b, int idx) {
    float carCx = x + 0.085f;   // car center X
    float carCy = -0.69f;       // car center Y
    float tilt  = carTiltAngle * sin(idx * 1.2f); // per-car phase offset

    // ROTATION: push matrix, translate to car center, rotate, draw, pop
    glPushMatrix();
        glTranslatef(carCx, carCy, 0.0f);   // TRANSLATION: car center
        glRotatef(tilt, 0, 0, 1);           // ROTATION: slight wobble tilt
        glTranslatef(-carCx, -carCy, 0.0f); // translate back

        glColor3f(r,g,b);
        glBegin(GL_POLYGON);
        glVertex2f(x,      -0.72f); glVertex2f(x+0.15f,-0.72f);
        glVertex2f(x+0.17f,-0.69f); glVertex2f(x+0.14f,-0.66f);
        glVertex2f(x+0.05f,-0.66f); glVertex2f(x+0.02f,-0.69f);
        glEnd();

        glColor3f(0.7f,0.9f,1.0f);
        glBegin(GL_QUADS);
        glVertex2f(x+0.06f,-0.66f); glVertex2f(x+0.12f,-0.66f);
        glVertex2f(x+0.11f,-0.64f); glVertex2f(x+0.07f,-0.64f);
        glEnd();

        glColor3f(1,1,0.6f);
        glPointSize(2.0f);
        midpointCircleFilled(x+0.165f,-0.69f, 0.01f);
        glColor3f(1,0.2f,0.2f);
        midpointCircleFilled(x+0.01f, -0.69f, 0.01f);

        glColor3f(0,0,0);
        midpointCircle(x+0.04f,-0.73f, 0.02f);
        midpointCircle(x+0.13f,-0.73f, 0.02f);
        glColor3f(0.7f,0.7f,0.7f);
        midpointCircle(x+0.04f,-0.73f, 0.01f);
        midpointCircle(x+0.13f,-0.73f, 0.01f);
        glPointSize(1.0f);
    glPopMatrix();
}

// =============================================
// POLICE CAR
// =============================================
void policeCar(float x) {
    glColor3f(0.05f,0.05f,0.10f);
    glBegin(GL_POLYGON);
    glVertex2f(x,      -0.58f); glVertex2f(x+0.16f,-0.58f);
    glVertex2f(x+0.18f,-0.55f); glVertex2f(x+0.15f,-0.52f);
    glVertex2f(x+0.05f,-0.52f); glVertex2f(x+0.02f,-0.55f);
    glEnd();
    glColor3f(1,1,1);
    glBegin(GL_QUADS);
    glVertex2f(x+0.05f,-0.57f); glVertex2f(x+0.13f,-0.57f);
    glVertex2f(x+0.13f,-0.53f); glVertex2f(x+0.05f,-0.53f);
    glEnd();
    glColor3f(0.6f,0.85f,1.0f);
    glBegin(GL_QUADS);
    glVertex2f(x+0.06f,-0.52f); glVertex2f(x+0.12f,-0.52f);
    glVertex2f(x+0.11f,-0.50f); glVertex2f(x+0.07f,-0.50f);
    glEnd();
    glColor3f(1,0,0);
    glPointSize(2.0f);
    midpointCircleFilled(x+0.08f,-0.49f, 0.008f);
    glColor3f(0,0,1);
    midpointCircleFilled(x+0.10f,-0.49f, 0.008f);
    glColor3f(1,1,0.7f);
    midpointCircleFilled(x+0.175f,-0.55f, 0.01f);
    glColor3f(1,0.2f,0.2f);
    midpointCircleFilled(x+0.01f,-0.55f, 0.01f);
    glColor3f(0,0,0);
    midpointCircle(x+0.05f,-0.60f, 0.02f);
    midpointCircle(x+0.13f,-0.60f, 0.02f);
    glColor3f(0.7f,0.7f,0.7f);
    midpointCircle(x+0.05f,-0.60f, 0.01f);
    midpointCircle(x+0.13f,-0.60f, 0.01f);
    glPointSize(1.0f);
    glColor3f(0,0,0);
    glRasterPos2f(x+0.065f,-0.555f);
    char text[] = "POLICE";
    for (int i = 0; i < 6; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, text[i]);
}

// =============================================
// SCHOOL BUS
// =============================================
void schoolBus(float x) {
    glColor3f(1.0f,0.8f,0.0f);
    glBegin(GL_QUADS);
    glVertex2f(x,      -0.60f); glVertex2f(x+0.32f,-0.60f);
    glVertex2f(x+0.32f,-0.50f); glVertex2f(x,      -0.50f);
    glEnd();
    glBegin(GL_POLYGON);
    glVertex2f(x+0.32f,-0.60f); glVertex2f(x+0.37f,-0.57f);
    glVertex2f(x+0.37f,-0.53f); glVertex2f(x+0.32f,-0.50f);
    glEnd();
    glColor3f(0.2f,0.3f,0.5f);
    for (float i = 0.03f; i < 0.30f; i += 0.06f) {
        glBegin(GL_QUADS);
        glVertex2f(x+i,      -0.51f); glVertex2f(x+i+0.04f,-0.51f);
        glVertex2f(x+i+0.04f,-0.55f); glVertex2f(x+i,      -0.55f);
        glEnd();
    }
    glColor3f(0.15f,0.15f,0.15f);
    glBegin(GL_QUADS);
    glVertex2f(x+0.27f,-0.60f); glVertex2f(x+0.31f,-0.60f);
    glVertex2f(x+0.31f,-0.50f); glVertex2f(x+0.27f,-0.50f);
    glEnd();
    glColor3f(0,0,0);
    glPointSize(2.0f);
    midpointCircle(x+0.08f,-0.62f, 0.022f);
    midpointCircle(x+0.28f,-0.62f, 0.022f);
    glColor3f(0.8f,0.8f,0.8f);
    midpointCircle(x+0.08f,-0.62f, 0.010f);
    midpointCircle(x+0.28f,-0.62f, 0.010f);
    glColor3f(1,1,0.7f);
    midpointCircleFilled(x+0.36f,-0.56f, 0.01f);
    glPointSize(1.0f);
    glColor3f(0,0,0);
    glRasterPos2f(x+0.10f,-0.585f);
    char text[] = "SCHOOL BUS";
    for (int i = 0; i < 10; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, text[i]);
}

// =============================================
// TRAFFIC LIGHT
// =============================================
void trafficLight() {
    glColor3f(0.2f,0.2f,0.2f);
    glBegin(GL_QUADS);
    glVertex2f(0.60f,-0.6f); glVertex2f(0.62f,-0.6f);
    glVertex2f(0.62f,-0.4f); glVertex2f(0.60f,-0.4f);
    glEnd();
    glPointSize(2.0f);
    glColor3f(1,0,0);   midpointCircleFilled(0.61f,-0.42f, 0.015f);
    glColor3f(1,1,0);   midpointCircleFilled(0.61f,-0.47f, 0.015f);
    glColor3f(0,1,0);   midpointCircleFilled(0.61f,-0.52f, 0.015f);
    glPointSize(1.0f);
}

// =============================================
// STREET LIGHT
// =============================================
void streetLight(float x) {
    glColor3f(0.3f,0.3f,0.3f);
    glPointSize(3.0f);
    ddaLine(x,        -0.6f, x,        -0.30f);
    ddaLine(x+0.01f,  -0.6f, x+0.01f,  -0.30f);
    ddaLine(x+0.02f,  -0.6f, x+0.02f,  -0.30f);
    glPointSize(2.0f);
    bresenhamLine(x+0.02f,-0.31f, x+0.08f,-0.31f);
    bresenhamLine(x+0.02f,-0.30f, x+0.08f,-0.30f);
    if (night) glColor3f(1.0f,0.95f,0.6f); else glColor3f(0.6f,0.6f,0.6f);
    midpointCircleFilled(x+0.08f,-0.33f, 0.015f);
    glPointSize(1.0f);
}

// =============================================
// WINDMILL — ROTATION applied
// windmillAngle rotates blades continuously
// Drawn at a fixed position near police station
// =============================================
void windmill() {
    float wx = 0.90f, wy = -0.40f;  // base of pole

    // Pole — DDA Line
    glColor3f(0.4f,0.4f,0.4f);
    glPointSize(3.0f);
    ddaLine(wx, wy, wx, wy + 0.25f);
    ddaLine(wx+0.01f, wy, wx+0.01f, wy + 0.25f);
    glPointSize(1.0f);

    float cx = wx + 0.005f;
    float cy = wy + 0.25f;  // hub center

    // Hub circle
    glColor3f(0.6f,0.6f,0.6f);
    midpointCircleFilled(cx, cy, 0.012f);

    // ROTATION: blades spin around hub center
    glPushMatrix();
        glTranslatef(cx, cy, 0.0f);        // TRANSLATION: to hub center
        glRotatef(windmillAngle, 0, 0, 1); // ROTATION: spin blades
        // Draw 4 blades as elongated triangles
        glColor3f(0.85f,0.85f,0.90f);
        for (int b = 0; b < 4; b++) {
            float angle = b * 90.0f * 3.1416f / 180.0f;
            float bx1 = 0.0f, by1 = 0.0f;
            float bx2 = 0.10f * cos(angle) - 0.015f * sin(angle);
            float by2 = 0.10f * sin(angle) + 0.015f * cos(angle);
            float bx3 = 0.10f * cos(angle) + 0.015f * sin(angle);
            float by3 = 0.10f * sin(angle) - 0.015f * cos(angle);
            glBegin(GL_TRIANGLES);
            glVertex2f(bx1, by1);
            glVertex2f(bx2, by2);
            glVertex2f(bx3, by3);
            glEnd();
        }
    glPopMatrix();
}

// =============================================
// RAIN
// =============================================
void rainDraw() {
    glColor3f(0.7f,0.7f,1.0f);
    glPointSize(1.5f);
    for (int i = 0; i < 300; i++)
        ddaLine(drop[i].x, drop[i].y, drop[i].x+0.02f, drop[i].y-0.06f);
    glPointSize(1.0f);
}

void rainSplash() {
    glColor3f(0.8f,0.8f,1.0f);
    for (int i = 0; i < 80; i++) {
        float x = (rand()%200-100)/100.0f;
        float y = -0.88f+(rand()%10)/100.0f;
        glBegin(GL_LINES);
        glVertex2f(x,y); glVertex2f(x-0.01f,y+0.01f);
        glVertex2f(x,y); glVertex2f(x+0.01f,y+0.01f);
        glEnd();
    }
}

// =============================================
// FEATURE 1: ANIMATED WALKING PEDESTRIAN
// =============================================
float pedestrianX    = -0.95f;
float pedestrianWalk = 0.0f;
bool  showPedestrian = true;

void pedestrian(float x, float walkAngle) {
    float baseY = -0.62f;
    glColor3f(0.95f,0.75f,0.55f);
    glPointSize(1.5f);
    midpointCircleFilled(x, baseY+0.14f, 0.022f);
    glColor3f(0.2f,0.4f,0.8f);
    glPointSize(2.5f);
    ddaLine(x, baseY+0.12f, x, baseY+0.06f);
    ddaLine(x, baseY+0.06f, x, baseY+0.00f);
    float armSwing = 0.04f * sin(walkAngle);
    ddaLine(x, baseY+0.10f, x-0.025f+armSwing, baseY+0.05f);
    ddaLine(x, baseY+0.10f, x+0.025f-armSwing, baseY+0.05f);
    glColor3f(0.15f,0.15f,0.40f);
    glPointSize(2.5f);
    float legSwing = 0.05f * sin(walkAngle);
    ddaLine(x, baseY+0.00f, x-0.02f+legSwing, baseY-0.05f);
    ddaLine(x, baseY+0.00f, x+0.02f-legSwing, baseY-0.05f);
    glColor3f(0.1f,0.1f,0.1f);
    ddaLine(x-0.02f+legSwing, baseY-0.05f, x-0.04f+legSwing, baseY-0.05f);
    ddaLine(x+0.02f-legSwing, baseY-0.05f, x+0.04f-legSwing, baseY-0.05f);
    glPointSize(1.0f);
}

// =============================================
// FEATURE 2: AMBULANCE WITH FLASHING SIREN
// =============================================
float ambulanceX     = -1.2f;
int   ambulanceFlash =  0;
bool  flashState     = true;
bool  showAmbulance  = true;

void ambulance(float x, bool flashOn) {
    glColor3f(0.95f,0.95f,0.95f);
    glBegin(GL_QUADS);
    glVertex2f(x,       -0.68f); glVertex2f(x+0.28f,-0.68f);
    glVertex2f(x+0.28f,-0.57f); glVertex2f(x,       -0.57f);
    glEnd();
    glColor3f(0.88f,0.88f,0.88f);
    glBegin(GL_POLYGON);
    glVertex2f(x+0.28f,-0.68f); glVertex2f(x+0.34f,-0.65f);
    glVertex2f(x+0.34f,-0.59f); glVertex2f(x+0.28f,-0.57f);
    glEnd();
    glColor3f(0.65f,0.85f,1.0f);
    glBegin(GL_QUADS);
    glVertex2f(x+0.285f,-0.66f); glVertex2f(x+0.33f,-0.64f);
    glVertex2f(x+0.33f,-0.60f);  glVertex2f(x+0.285f,-0.60f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2f(x+0.03f,-0.59f); glVertex2f(x+0.12f,-0.59f);
    glVertex2f(x+0.12f,-0.63f); glVertex2f(x+0.03f,-0.63f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2f(x+0.14f,-0.59f); glVertex2f(x+0.23f,-0.59f);
    glVertex2f(x+0.23f,-0.63f); glVertex2f(x+0.14f,-0.63f);
    glEnd();
    glColor3f(0.9f,0.1f,0.1f);
    glPointSize(4.0f);
    bresenhamLine(x+0.02f,-0.655f, x+0.07f,-0.655f);
    bresenhamLine(x+0.02f,-0.650f, x+0.07f,-0.650f);
    bresenhamLine(x+0.02f,-0.645f, x+0.07f,-0.645f);
    bresenhamLine(x+0.04f,-0.67f,  x+0.04f,-0.63f);
    bresenhamLine(x+0.045f,-0.67f, x+0.045f,-0.63f);
    glPointSize(1.0f);
    glColor3f(0.8f,0.1f,0.1f);
    glRasterPos2f(x+0.09f,-0.658f);
    char text[] = "AMBULANCE";
    for (int i = 0; i < 9; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, text[i]);
    glColor3f(0.2f,0.2f,0.2f);
    glBegin(GL_QUADS);
    glVertex2f(x+0.10f,-0.57f); glVertex2f(x+0.26f,-0.57f);
    glVertex2f(x+0.26f,-0.56f); glVertex2f(x+0.10f,-0.56f);
    glEnd();
    glPointSize(2.5f);
    if (flashOn) {
        glColor3f(1,0,0); midpointCircleFilled(x+0.13f,-0.555f, 0.013f);
        glColor3f(1,1,1); midpointCircleFilled(x+0.17f,-0.555f, 0.013f);
        glColor3f(1,0,0); midpointCircleFilled(x+0.21f,-0.555f, 0.013f);
        glColor3f(1,1,1); midpointCircleFilled(x+0.25f,-0.555f, 0.013f);
    } else {
        glColor3f(1,1,1); midpointCircleFilled(x+0.13f,-0.555f, 0.013f);
        glColor3f(1,0,0); midpointCircleFilled(x+0.17f,-0.555f, 0.013f);
        glColor3f(1,1,1); midpointCircleFilled(x+0.21f,-0.555f, 0.013f);
        glColor3f(1,0,0); midpointCircleFilled(x+0.25f,-0.555f, 0.013f);
    }
    glColor3f(1,1,0.6f);
    midpointCircleFilled(x+0.335f,-0.63f, 0.012f);
    glColor3f(1,0.2f,0.2f);
    midpointCircleFilled(x+0.008f,-0.63f, 0.010f);
    glColor3f(0.05f,0.05f,0.05f);
    glPointSize(2.0f);
    midpointCircle(x+0.07f,-0.70f, 0.022f);
    midpointCircle(x+0.23f,-0.70f, 0.022f);
    glColor3f(0.65f,0.65f,0.65f);
    midpointCircle(x+0.07f,-0.70f, 0.011f);
    midpointCircle(x+0.23f,-0.70f, 0.011f);
    glColor3f(0.2f,0.2f,0.2f);
    midpointCircleFilled(x+0.07f,-0.70f, 0.004f);
    midpointCircleFilled(x+0.23f,-0.70f, 0.004f);
    glPointSize(1.0f);
}

// =============================================
// DISPLAY
// =============================================
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    gradientSky();
    grass();
    road();
    zebra();
    school();
    bank();
    policeStation();
    policeCar(0.75f);
    schoolBus(-0.95f);

    tree(-0.78f);
    tree(-0.53f);
    tree( 0.05f);
    tree( 0.32f);
    tree( 0.58f);

    streetLight(-0.85f);
    streetLight(-0.40f);
    streetLight( 0.10f);
    streetLight( 0.45f);

    trafficLight();
    windmill();   // New windmill with rotating blades

    if (night) { moon(); stars(); }
    else       { sun(); }

    if (!night) {
        bird(birdX,        0.80f);
        bird(birdX+0.18f,  0.76f);
        bird(birdX+0.36f,  0.82f);
        bird(birdX+0.55f,  0.78f);
    }

    for (int i = 0; i < 4; i++)
        cloudDraw(cloud[i], 0.8f - i*0.05f);

    for (int i = 0; i < 5; i++)
        car(carX[i], 0.2f*i, 0.4f, 1.0f-0.2f*i, i);

    if (showPedestrian)
        pedestrian(pedestrianX, pedestrianWalk);

    if (showAmbulance)
        ambulance(ambulanceX, flashState);

    if (rain) { rainDraw(); rainSplash(); }

    // =============================================
    // HUD — show current transformation values
    // =============================================
    glColor3f(1,1,1);
    glRasterPos2f(-0.99f, -0.97f);
    char hud[120];
    sprintf(hud, "Sun Move:i/k/u/j | Tree Scale:+/- (%.2f) | Cloud Scale:[/] (%.2f) | Wind:W | Rain:r/s | Night:n/d | Ped:p/o | Amb:a",
            treeScale, cloudScale);
    for (int i = 0; hud[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, hud[i]);

    glutSwapBuffers();
}

// =============================================
// UPDATE / TIMER
// =============================================
void update(int v) {
    for (int i = 0; i < 5; i++) {
        carX[i] += 0.0007f + (i*0.0003f);
        if (carX[i] > 1) carX[i] = -1;
    }
    for (int i = 0; i < 4; i++) {
        cloud[i] += 0.001f;
        if (cloud[i] > 1) cloud[i] = -1;
    }
    birdX += 0.002f;
    if (birdX > 1.2f) birdX = -1.2f;

    if (rain) {
        for (int i = 0; i < 300; i++) {
            drop[i].y -= 0.03f;
            drop[i].x += 0.01f;
            if (drop[i].y < -0.6f) {
                drop[i].y = 1.0f;
                drop[i].x = (rand()%200-100)/100.0f;
            }
        }
    }

    // Feature 1
    if (showPedestrian) {
        pedestrianX    += 0.0012f;
        pedestrianWalk += 0.15f;
        if (pedestrianX > 1.1f) pedestrianX = -1.1f;
    }

    // Feature 2
    if (showAmbulance) {
        ambulanceX += 0.004f;
        ambulanceFlash++;
        if (ambulanceFlash >= 8) {
            ambulanceFlash = 0;
            flashState = !flashState;
        }
        if (ambulanceX > 1.2f) ambulanceX = -1.2f;
    }

    // ---- TRANSFORMATION UPDATES ----

    // ROTATION: sun rays spin (auto, continuous)
    sunRotAngle += 0.3f;
    if (sunRotAngle >= 360.0f) sunRotAngle -= 360.0f;

    // ROTATION: windmill blades spin (auto, continuous)
    windmillAngle += 1.2f;
    if (windmillAngle >= 360.0f) windmillAngle -= 360.0f;

    // ROTATION: car tilt oscillates gently
    carTiltAngle = 1.5f * sin(glutGet(GLUT_ELAPSED_TIME) * 0.002f);

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// =============================================
// KEYBOARD
// =============================================
void keyboard(unsigned char key, int x, int y) {
    if (key == 'r') rain  = true;
    if (key == 's') rain  = false;
    if (key == 'n') night = true;
    if (key == 'd') night = false;

    // Feature 1
    if (key == 'p') showPedestrian = true;
    if (key == 'o') showPedestrian = false;

    // Feature 2
    if (key == 'a') showAmbulance = !showAmbulance;

    // ---- TRANSFORMATION KEYBOARD CONTROLS ----

    // TRANSLATION: move sun
    if (key == 'i') sunOffsetX -= 0.05f;  // sun left
    if (key == 'k') sunOffsetX += 0.05f;  // sun right
    if (key == 'u') sunOffsetY += 0.05f;  // sun up
    if (key == 'j') sunOffsetY -= 0.05f;  // sun down

    // SCALING: trees
    if (key == '+' || key == '=') { treeScale += 0.1f; if (treeScale > 3.0f) treeScale = 3.0f; }
    if (key == '-' || key == '_') { treeScale -= 0.1f; if (treeScale < 0.3f) treeScale = 0.3f; }

    // SCALING: clouds
    if (key == ']') { cloudScale += 0.1f; if (cloudScale > 3.0f) cloudScale = 3.0f; }
    if (key == '[') { cloudScale -= 0.1f; if (cloudScale < 0.3f) cloudScale = 0.3f; }

    // ROTATION: windmill speed boost (tap 'w')
    if (key == 'w') windmillAngle += 30.0f;
}

// =============================================
// INIT
// =============================================
void init() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1, 1, -1, 1);

    for (int i = 0; i < 100; i++) {
        starX[i] = (rand()%200-100)/100.0f;
        starY[i] = 0.45f+(rand()%55)/100.0f;
    }
    for (int i = 0; i < 300; i++) {
        drop[i].x = (rand()%200-100)/100.0f;
        drop[i].y = (rand()%200)/100.0f;
    }
    srand(time(0));
}

// =============================================
// MAIN
// =============================================
int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1000, 700);
    glutCreateWindow("Smart Primary School Environment");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}
