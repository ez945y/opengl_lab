#include <GLUT/glut.h>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>

// 3D Math Library
typedef float M3DVector3f[3];
typedef float M3DVector4f[4];
typedef float M3DMatrix44f[16];

#define M3D_PI (3.14159265358979323846)

inline void m3dCopyVector3(M3DVector3f dst, const M3DVector3f src) { memcpy(dst, src, sizeof(M3DVector3f)); }
inline float m3dDotProduct(const M3DVector3f u, const M3DVector3f v) { return u[0]*v[0] + u[1]*v[1] + u[2]*v[2]; }

void m3dCrossProduct(M3DVector3f result, const M3DVector3f u, const M3DVector3f v) {
    result[0] = u[1]*v[2] - u[2]*v[1];
    result[1] = u[2]*v[0] - u[0]*v[2];
    result[2] = u[0]*v[1] - u[1]*v[0];
}

void m3dNormalizeVector(M3DVector3f u) {
    float magnitude = sqrtf(m3dDotProduct(u, u));
    if (magnitude > 0.0f) {
        u[0] /= magnitude; u[1] /= magnitude; u[2] /= magnitude;
    }
}

void m3dLoadIdentity44(M3DMatrix44f m) {
    static const M3DMatrix44f identity = { 1.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 1.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 1.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f, 1.0f };
    memcpy(m, identity, sizeof(M3DMatrix44f));
}

void m3dRotationMatrix44(M3DMatrix44f m, float angle, float x, float y, float z) {
    float mag, s, c;
    float xx, yy, zz, xy, yz, zx, xs, ys, zs, one_c;
    s = sinf(angle); c = cosf(angle);
    mag = sqrtf(x*x + y*y + z*z);
    if (mag == 0.0f) { m3dLoadIdentity44(m); return; }
    x /= mag; y /= mag; z /= mag;
    xx = x*x; yy = y*y; zz = z*z;
    xy = x*y; yz = y*z; zx = z*x;
    xs = x*s; ys = y*s; zs = z*s;
    one_c = 1.0f - c;
    m[0] = (one_c * xx) + c;   m[4] = (one_c * xy) - zs; m[8] = (one_c * zx) + ys; m[12] = 0.0f;
    m[1] = (one_c * xy) + zs;  m[5] = (one_c * yy) + c;   m[9] = (one_c * yz) - xs; m[13] = 0.0f;
    m[2] = (one_c * zx) - ys;  m[6] = (one_c * yz) + xs; m[10] = (one_c * zz) + c;  m[14] = 0.0f;
    m[3] = 0.0f;               m[7] = 0.0f;              m[11] = 0.0f;             m[15] = 1.0f;
}

void m3dMatrixMultiply44(M3DMatrix44f product, const M3DMatrix44f a, const M3DMatrix44f b) {
    for (int i = 0; i < 4; i++) {
        float ai0=a[i], ai1=a[i+4], ai2=a[i+8], ai3=a[i+12];
        product[i]    = ai0 * b[0] + ai1 * b[1] + ai2 * b[2] + ai3 * b[3];
        product[i+4]  = ai0 * b[4] + ai1 * b[5] + ai2 * b[6] + ai3 * b[7];
        product[i+8]  = ai0 * b[8] + ai1 * b[9] + ai2 * b[10] + ai3 * b[11];
        product[i+12] = ai0 * b[12] + ai1 * b[13] + ai2 * b[14] + ai3 * b[15];
    }
}

void m3dGetPlaneEquation(M3DVector4f planeEq, const M3DVector3f p1, const M3DVector3f p2, const M3DVector3f p3) {
    M3DVector3f v1, v2;
    v1[0] = p3[0] - p1[0]; v1[1] = p3[1] - p1[1]; v1[2] = p3[2] - p1[2];
    v2[0] = p2[0] - p1[0]; v2[1] = p2[1] - p1[1]; v2[2] = p2[2] - p1[2];
    m3dCrossProduct(planeEq, v1, v2);
    m3dNormalizeVector(planeEq);
    planeEq[3] = -(planeEq[0] * p3[0] + planeEq[1] * p3[1] + planeEq[2] * p3[2]);
}

void m3dMakePlanarShadowMatrix(M3DMatrix44f proj, const M3DVector4f planeEq, const M3DVector3f vLightPos) {
    float a = planeEq[0], b = planeEq[1], c = planeEq[2], d = planeEq[3];
    float dot = a * vLightPos[0] + b * vLightPos[1] + c * vLightPos[2] + d;
    proj[0] = dot - a * vLightPos[0]; proj[4] = 0.0f - b * vLightPos[0]; proj[8] = 0.0f - c * vLightPos[0]; proj[12] = 0.0f - d * vLightPos[0];
    proj[1] = 0.0f - a * vLightPos[1]; proj[5] = dot - b * vLightPos[1]; proj[9] = 0.0f - c * vLightPos[1]; proj[13] = 0.0f - d * vLightPos[1];
    proj[2] = 0.0f - a * vLightPos[2]; proj[6] = 0.0f - b * vLightPos[2]; proj[10] = dot - c * vLightPos[2]; proj[14] = 0.0f - d * vLightPos[2];
    proj[3] = 0.0f - a * vLightPos[3]; proj[7] = 0.0f - b * vLightPos[3]; proj[11] = 0.0f - c * vLightPos[3]; proj[15] = dot - d * vLightPos[3];
}

// GLFrame Class
class GLFrame {
protected:
    M3DVector3f vOrigin;
    M3DVector3f vForward;
    M3DVector3f vUp;
    M3DMatrix44f mMatrix;

public:
    GLFrame(void) {
        vOrigin[0] = 0.0f; vOrigin[1] = 0.0f; vOrigin[2] = 0.0f;
        vForward[0] = 0.0f; vForward[1] = 0.0f; vForward[2] = -1.0f;
        vUp[0] = 0.0f; vUp[1] = 1.0f; vUp[2] = 0.0f;
        m3dLoadIdentity44(mMatrix);
    }
    void SetOrigin(const M3DVector3f vPoint) { m3dCopyVector3(vOrigin, vPoint); }
    void SetOrigin(float x, float y, float z) { vOrigin[0] = x; vOrigin[1] = y; vOrigin[2] = z; }
    void ApplyActorTransform(void) { glMultMatrixf(mMatrix); }
    void ApplyCameraTransform(bool bRotOnly = false) {
        M3DMatrix44f m, v;
        m[0] = mMatrix[0]; m[1] = mMatrix[4]; m[2] = mMatrix[8]; m[3] = 0;
        m[4] = mMatrix[1]; m[5] = mMatrix[5]; m[6] = mMatrix[9]; m[7] = 0;
        m[8] = mMatrix[2]; m[9] = mMatrix[6]; m[10] = mMatrix[10]; m[11] = 0;
        m[12] = 0; m[13] = 0; m[14] = 0; m[15] = 1;
        glMultMatrixf(m);
        if (!bRotOnly) glTranslatef(-vOrigin[0], -vOrigin[1], -vOrigin[2]);
    }
    void MoveForward(float fDelta) { vOrigin[0] += vForward[0] * fDelta; vOrigin[1] += vForward[1] * fDelta; vOrigin[2] += vForward[2] * fDelta; }
    void RotateLocalY(float fAngle) {
        M3DMatrix44f rot;
        m3dRotationMatrix44(rot, fAngle, vUp[0], vUp[1], vUp[2]);
        M3DVector3f newForward;
        newForward[0] = rot[0]*vForward[0] + rot[4]*vForward[1] + rot[8]*vForward[2];
        newForward[1] = rot[1]*vForward[0] + rot[5]*vForward[1] + rot[9]*vForward[2];
        newForward[2] = rot[2]*vForward[0] + rot[6]*vForward[1] + rot[10]*vForward[2];
        m3dCopyVector3(vForward, newForward);
    }
};

// OpenGL Tools
#pragma pack(1)
typedef struct {
    GLbyte identsize;
    GLbyte colorMapType;
    GLbyte imageType;
    unsigned short colorMapStart;
    unsigned short colorMapLength;
    unsigned char colorMapBits;
    unsigned short xstart;
    unsigned short ystart;
    unsigned short width;
    unsigned short height;
    GLbyte bits;
    GLbyte descriptor;
} TGAHEADER;
#pragma pack(8)

GLbyte* gltLoadTGA(const char *szFileName, GLint *iWidth, GLint *iHeight, GLint *iComponents, GLenum *eFormat) {
    FILE *pFile;
    TGAHEADER tgaHeader;
    unsigned long lImageSize;
    GLbyte *pBits = NULL;
    pFile = fopen(szFileName, "rb");
    if(pFile == NULL) return NULL;
    fread(&tgaHeader, sizeof(TGAHEADER), 1, pFile);
    *iWidth = tgaHeader.width; *iHeight = tgaHeader.height;
    if(tgaHeader.bits == 24) *iComponents = 3; else *iComponents = 4;
    if(*iComponents == 3) *eFormat = GL_BGR_EXT; else *eFormat = GL_BGRA_EXT;
    lImageSize = (*iWidth) * (*iHeight) * (*iComponents);
    pBits = (GLbyte*)malloc(lImageSize * sizeof(GLbyte));
    if(pBits == NULL) return NULL;
    fread(pBits, lImageSize, 1, pFile);
    fclose(pFile);
    return pBits;
}

void gltDrawSphere(GLfloat fRadius, GLint iSlices, GLint iStacks) {
    GLfloat drho = (GLfloat)(M3D_PI) / (GLfloat) iStacks;
    GLfloat dtheta = 2.0f * (GLfloat)(M3D_PI) / (GLfloat) iSlices;
    GLfloat ds = 1.0f / (GLfloat) iSlices;
    GLfloat dt = 1.0f / (GLfloat) iStacks;
    GLfloat t = 1.0f;
    GLfloat s = 0.0f;
    GLint i, j;
    for (i = 0; i < iStacks; i++) {
        GLfloat rho = (GLfloat)i * drho;
        GLfloat srho = (GLfloat)(sin(rho));
        GLfloat crho = (GLfloat)(cos(rho));
        GLfloat srhodrho = (GLfloat)(sin(rho + drho));
        GLfloat crhodrho = (GLfloat)(cos(rho + drho));
        glBegin(GL_TRIANGLE_STRIP);
        s = 0.0f;
        for (j = 0; j <= iSlices; j++) {
            GLfloat theta = (j == iSlices) ? 0.0f : j * dtheta;
            GLfloat stheta = (GLfloat)(-sin(theta));
            GLfloat ctheta = (GLfloat)(cos(theta));
            GLfloat x = stheta * srho; GLfloat y = ctheta * srho; GLfloat z = crho;
            glTexCoord2f(s, t); glNormal3f(x, y, z); glVertex3f(x * fRadius, y * fRadius, z * fRadius);
            x = stheta * srhodrho; y = ctheta * srhodrho; z = crhodrho;
            glTexCoord2f(s, t - dt); glNormal3f(x, y, z); glVertex3f(x * fRadius, y * fRadius, z * fRadius);
            s += ds;
        }
        glEnd();
        t -= dt;
    }
}

void gltDrawTorus(GLfloat majorRadius, GLfloat minorRadius, GLint numMajor, GLint numMinor) {
    M3DVector3f vNormal;
    double majorStep = 2.0 * M3D_PI / numMajor;
    double minorStep = 2.0 * M3D_PI / numMinor;
    int i, j;
    for (i=0; i<numMajor; ++i) {
        double a0 = i * majorStep;
        double a1 = a0 + majorStep;
        GLfloat x0 = (GLfloat) cos(a0); GLfloat y0 = (GLfloat) sin(a0);
        GLfloat x1 = (GLfloat) cos(a1); GLfloat y1 = (GLfloat) sin(a1);
        glBegin(GL_TRIANGLE_STRIP);
        for (j=0; j<=numMinor; ++j) {
            double b = j * minorStep;
            GLfloat c = (GLfloat) cos(b); GLfloat r = minorRadius * c + majorRadius;
            GLfloat z = minorRadius * (GLfloat) sin(b);
            glTexCoord2f((float)i/numMajor, (float)j/numMinor);
            vNormal[0] = x0*c; vNormal[1] = y0*c; vNormal[2] = z/minorRadius;
            m3dNormalizeVector(vNormal);
            glNormal3fv(vNormal);
            glVertex3f(x0*r, y0*r, z);
            glTexCoord2f((float)(i+1)/numMajor, (float)j/numMinor);
            vNormal[0] = x1*c; vNormal[1] = y1*c; vNormal[2] = z/minorRadius;
            m3dNormalizeVector(vNormal);
            glNormal3fv(vNormal);
            glVertex3f(x1*r, y1*r, z);
        }
        glEnd();
    }
}

// Global variables
GLFrame frameCamera;
GLfloat fLightPos[4] = { 100.0f, 100.0f, -100.0f, 1.0f };
GLfloat fNoLight[] = { 0.0f, 0.0f, 0.0f, 0.0f };
GLfloat fLowLight[] = { 0.25f, 0.25f, 0.25f, 1.0f };
GLfloat fBrightLight[] = { 1.0f, 1.0f, 1.0f, 1.0f };
M3DMatrix44f mShadowMatrix;

#define GROUND_TEXTURE 0
#define TORUS_TEXTURE 1
#define SPHERE_TEXTURE 2
#define NUM_TEXTURES 3
GLuint textureObjects[NUM_TEXTURES];
const char *szTextureFiles[] = {"grass.tga", "wood.tga", "orb.tga"};

// Robot animation state
static bool g_bAnimate = true;
static GLfloat g_fRobotSpin = 0.0f;
static GLfloat g_fLeftArm = 0.0f;
static GLfloat g_fRightArm = 0.0f;
static GLfloat g_fLeftLeg = 0.0f;
static GLfloat g_fRightLeg = 0.0f;
static GLfloat g_fTorsoRotate = 0.0f;
static GLfloat g_fLimbPhase = 0.0f;

void DrawTexturedCube(GLfloat size) {
    GLfloat hs = size * 0.5f;
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hs,-hs, hs);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( hs,-hs, hs);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( hs, hs, hs);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hs, hs, hs);
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( hs,-hs,-hs);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-hs,-hs,-hs);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-hs, hs,-hs);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( hs, hs,-hs);
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hs,-hs,-hs);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-hs,-hs, hs);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-hs, hs, hs);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hs, hs,-hs);
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( hs,-hs, hs);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( hs,-hs,-hs);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( hs, hs,-hs);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( hs, hs, hs);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hs, hs, hs);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( hs, hs, hs);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( hs, hs,-hs);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hs, hs,-hs);
        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hs,-hs,-hs);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( hs,-hs,-hs);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( hs,-hs, hs);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hs,-hs, hs);
    glEnd();
}

void DrawRobot(void) {
    glBindTexture(GL_TEXTURE_2D, textureObjects[TORUS_TEXTURE]);
    glPushMatrix();
        glScalef(0.6f, 0.9f, 0.3f);
        DrawTexturedCube(1.0f);
    glPopMatrix();
    glPushMatrix();
        glTranslatef(0.0f, 0.75f, 0.0f);
        DrawTexturedCube(0.25f);
    glPopMatrix();
    glPushMatrix();
        glTranslatef(-0.35f, 0.35f, 0.0f);
        glRotatef(g_fLeftArm, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -0.3f, 0.0f);
        glScalef(0.18f, 0.6f, 0.18f);
        DrawTexturedCube(1.0f);
    glPopMatrix();
    glPushMatrix();
        glTranslatef(0.35f, 0.35f, 0.0f);
        glRotatef(g_fRightArm, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -0.3f, 0.0f);
        glScalef(0.18f, 0.6f, 0.18f);
        DrawTexturedCube(1.0f);
    glPopMatrix();
    glPushMatrix();
        glTranslatef(-0.17f, -0.7f, 0.0f);
        glRotatef(g_fLeftLeg, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -0.45f, 0.0f);
        glScalef(0.23f, 0.9f, 0.23f);
        DrawTexturedCube(1.0f);
    glPopMatrix();
    glPushMatrix();
        glTranslatef(0.17f, -0.7f, 0.0f);
        glRotatef(g_fRightLeg, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, -0.45f, 0.0f);
        glScalef(0.23f, 0.9f, 0.23f);
        DrawTexturedCube(1.0f);
    glPopMatrix();
}

void DrawGround(void) {
    GLfloat fExtent = 20.0f;
    GLfloat fStep = 1.0f;
    GLfloat y = -0.4f;
    GLfloat iStrip, iRun;
    GLfloat s = 0.0f;
    GLfloat t = 0.0f;
    GLfloat texStep = 1.0f / (fExtent * .075f);
    
    glBindTexture(GL_TEXTURE_2D, textureObjects[GROUND_TEXTURE]);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    glNormal3f(0.0f, 1.0f, 0.0f);
    glColor3f(1.0f, 1.0f, 1.0f);
    
    for(iStrip = -fExtent; iStrip <= fExtent; iStrip += fStep) {
        t = 0.0f;
        glBegin(GL_TRIANGLE_STRIP);
        for(iRun = fExtent; iRun >= -fExtent; iRun -= fStep) {
            glTexCoord2f(s, t);
            glVertex3f(iStrip, y, iRun);
            
            glTexCoord2f(s + texStep, t);
            glVertex3f(iStrip + fStep, y, iRun);
            
            t += texStep;
        }
        glEnd();
        s += texStep;
    }
}

void DrawInhabitants(GLint nShadow) {
    if(g_bAnimate) {
        g_fRobotSpin += 0.5f;
        g_fLimbPhase += 0.08f;
        float swing = 30.0f * sinf(g_fLimbPhase);
        g_fLeftArm = swing;
        g_fRightArm = -swing;
        g_fLeftLeg = -swing;
        g_fRightLeg = swing;
    }
    
    if (nShadow == 0) {
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    } else {
        glColor4f(0.0f, 0.0f, 0.0f, 0.6f); // Semi-transparent black for shadow
    }
    
    // Central robot
    glPushMatrix();
        glTranslatef(0.0f, 0.06f, -2.5f);
        glRotatef(g_fRobotSpin, 0.0f, 1.0f, 0.0f);
        glScalef(0.35f, 0.35f, 0.35f);
        DrawRobot();
    glPopMatrix();

    // Orbiting small sphere
    if (nShadow == 0) {
        glBindTexture(GL_TEXTURE_2D, textureObjects[SPHERE_TEXTURE]);
    }
    glPushMatrix();
        glTranslatef(0.0f, 0.06f, -2.5f);
        glRotatef(-g_fRobotSpin * 2.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.7f, 0.0f, 0.0f);
        gltDrawSphere(0.12f, 21, 11);
    glPopMatrix();
}

void RenderScene(void) {
    // Define ground plane for shadow projection
    M3DVector3f p1 = {-20.0f, -0.4f, -20.0f};
    M3DVector3f p2 = { 20.0f, -0.4f, -20.0f};
    M3DVector3f p3 = {-20.0f, -0.4f,  20.0f};
    M3DVector4f planeEq;
    m3dGetPlaneEquation(planeEq, p1, p2, p3);
    m3dMakePlanarShadowMatrix(mShadowMatrix, planeEq, fLightPos);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    
    glPushMatrix();
        frameCamera.ApplyCameraTransform();
        
        // Position light
        glLightfv(GL_LIGHT0, GL_POSITION, fLightPos);
        
        // Draw the ground
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);
        DrawGround();
        
        // Draw objects normally
        DrawInhabitants(0);
        
        // Draw shadows
        glPushMatrix();
            glDisable(GL_LIGHTING);
            glDisable(GL_TEXTURE_2D);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glEnable(GL_STENCIL_TEST);
            glStencilFunc(GL_EQUAL, 0, 0xFF);
            glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
            glMultMatrixf(mShadowMatrix);
            DrawInhabitants(1);
            glDisable(GL_STENCIL_TEST);
            glDisable(GL_BLEND);
            glEnable(GL_LIGHTING);
            glEnable(GL_TEXTURE_2D);
        glPopMatrix();
        
    glPopMatrix();
    
    glutSwapBuffers();
}

void SpecialKeys(int key, int x, int y) {
    if(key == GLUT_KEY_UP)
        frameCamera.MoveForward(0.1f);
    if(key == GLUT_KEY_DOWN)
        frameCamera.MoveForward(-0.1f);
    if(key == GLUT_KEY_LEFT)
        frameCamera.RotateLocalY(0.1f);
    if(key == GLUT_KEY_RIGHT)
        frameCamera.RotateLocalY(-0.1f);
    glutPostRedisplay();
}

void TimerFunction(int value) {
    glutPostRedisplay();
    glutTimerFunc(33, TimerFunction, 1);
}

void Keyboard(unsigned char key, int x, int y) {
    switch(key) {
        case 'p':
        case 'P':
            g_bAnimate = !g_bAnimate;
            break;
        case 27: exit(0);
    }
    glutPostRedisplay();
}

void ChangeSize(int w, int h) {
    GLfloat fAspect;
    if(h == 0) h = 1;
    glViewport(0, 0, w, h);
    fAspect = (GLfloat)w / (GLfloat)h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(35.0f, fAspect, 1.0f, 50.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void SetupRC() {
    glClearColor(fLowLight[0], fLowLight[1], fLowLight[2], fLowLight[3]);
    
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE_ARB);
    
    // Setup lighting
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, fNoLight);
    glLightfv(GL_LIGHT0, GL_AMBIENT, fLowLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, fBrightLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, fBrightLight);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    
    // Setup material
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glMaterialfv(GL_FRONT, GL_SPECULAR, fBrightLight);
    glMateriali(GL_FRONT, GL_SHININESS, 128);
    
    // Setup textures
    glEnable(GL_TEXTURE_2D);
    glGenTextures(NUM_TEXTURES, textureObjects);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    
    // Load textures
    for(int i = 0; i < NUM_TEXTURES; i++) {
        GLbyte *pBytes;
        GLint iWidth, iHeight, iComponents;
        GLenum eFormat;
        glBindTexture(GL_TEXTURE_2D, textureObjects[i]);
        pBytes = gltLoadTGA(szTextureFiles[i], &iWidth, &iHeight, &iComponents, &eFormat);
        gluBuild2DMipmaps(GL_TEXTURE_2D, iComponents, iWidth, iHeight, eFormat, GL_UNSIGNED_BYTE, pBytes);
        free(pBytes);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    // Setup stencil buffer
    glClearStencil(0);
}

void ShutdownRC(void) {
    glDeleteTextures(NUM_TEXTURES, textureObjects);
}

int main(int argc, char* argv[]) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL);
    glutInitWindowSize(800,600);
    glutCreateWindow("OpenGL SphereWorld Demo + Texture Maps + Shadows");
    glutReshapeFunc(ChangeSize);
    glutDisplayFunc(RenderScene);
    glutSpecialFunc(SpecialKeys);
    glutKeyboardFunc(Keyboard);
    SetupRC();
    glutTimerFunc(33, TimerFunction, 1);
    glutMainLoop();
    ShutdownRC();
    return 0;
}