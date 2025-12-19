#define _USE_MATH_DEFINES
#define GL_MULTISAMPLE   0x809D
#define GL_CLAMP_TO_EDGE 0x812F

#include <iostream>
#include <cstdlib>
#include <math.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>
#include ".\GL\freeglut.h"
#include <opencv2/opencv.hpp>

using namespace std;
using namespace cv;

typedef struct Vertex {
    float x, y, z;
    float u = 0.0f, v = 0.0f;
    float nx = 0.0f, ny = 0.0f, nz = 0.0f;

    bool operator==(const Vertex& other) const 
    {
        float eps = 1e-5f;
        return fabs(x - other.x) < eps &&
               fabs(y - other.y) < eps &&
               fabs(z - other.z) < eps &&
               fabs(u - other.u) < eps &&
               fabs(v - other.v) < eps &&
               fabs(nx - other.nx) < eps &&
               fabs(ny - other.ny) < eps &&
               fabs(nz - other.nz) < eps;
    }
}Vertex;

typedef struct TessData {
    vector<Vertex> vertexPool;
    vector<int> currentFace;
}TessData;

typedef struct OBJData {
    vector<Vertex> vertices;
    vector<vector<int>> faces;
}OBJData;

typedef float	Vector3f[3];
typedef float	Vector4f[4];
typedef float   Matrix44f[16];

namespace std {
    template<>
    struct hash<Vertex> 
    {
        size_t operator()(const Vertex& v) const 
        {
            size_t h1 = hash<float>()(v.x);
            size_t h2 = hash<float>()(v.y);
            size_t h3 = hash<float>()(v.z);
            size_t h4 = hash<float>()(v.u);
            size_t h5 = hash<float>()(v.v);
            size_t h6 = hash<float>()(v.nx);
            size_t h7 = hash<float>()(v.ny);
            size_t h8 = hash<float>()(v.nz);
            return (((((h1 ^ (h2 << 1)) ^ (h3 << 2)) ^ (h4 << 3)) ^ (h5 << 4)) ^ (h6 << 5)) ^ (h7 << 6) ^ (h8 << 7);
        }
    };
}

void ChangeSize(int, int);
void RenderScene(void);
void Idle();
void SetupRC();
void TimerFunction(int value);
void initialize();
void getAllFileNames(const string& folderPath, vector<string>& fileNames);
bool LoadOBJ(string filename, OBJData& objData);
GLuint loadTextureFromFile(const string folderPath);
void drawOBJ(const OBJData& obj);

vector<string> OBJFileNames, textureFileNames;
vector<OBJData> allOBJData;
vector<GLuint> textures;
vector<vector<Vertex>> triangulatedFaces;
vector<vector<int>> tessellatedIndices;
vector<Vertex> persistentVertices;
vector<int> currentFan;
OBJData* activeModel = nullptr;
TessData* activeTessData = nullptr;
Matrix44f mShadowMatrix;

// Light and material Data
GLfloat fLightPos[4] = { -100.0f, 100.0f, 50.0f, 1.0f };
GLfloat fNoLight[] = { 0.0f, 0.0f, 0.0f, 0.0f };
GLfloat fLowLight[] = { 0.25f, 0.25f, 0.25f, 1.0f };
GLfloat fBrightLight[] = { 1.0f, 1.0f, 1.0f, 1.0f };

int windowW = 800, windowH = 600;
float angle = 0, yRot = 0;

int main(int argc, char* argv[])
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL | GLUT_MULTISAMPLE);
    glutInitWindowSize(windowW, windowH);
    glutCreateWindow("Final");
    glutReshapeFunc(ChangeSize);
    glutDisplayFunc(RenderScene);
    glutIdleFunc(Idle);
    //glutSpecialFunc(SpecialKeys);
    //glutKeyboardFunc(Keyboard);

    SetupRC();
    glutTimerFunc(33, TimerFunction, 1);

    // important!! this funiction is going to find .obj file and texture
    // need to set path
    initialize();
    glutMainLoop();

    return 0;
}

void ChangeSize(int w, int h)
{
    GLfloat fAspect;
    glViewport(0, 0, w, h);

    if (h == 0)
        h = 1;

    windowH = h;
    windowW = w;
    fAspect = (GLfloat)w / (GLfloat)h;

    // Reset the coordinate system before modifying
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    // Set the clipping volume
    gluPerspective(45.0f, fAspect, 0.1f, 1000.0f);
    gluLookAt(0.0, 0.0, 10.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Idle() 
{
    angle += 0.5; // 每幀更新時間
    yRot += 0.01;
    glutPostRedisplay();
}

vector<float> viperRotation(float centerX, float centerY, float centerZ, float radius, 
    float waveHeight, float waveFrequency, float waveAmplitude)
{
    vector<float> result;
    float rad = angle * M_PI / 180.0f;

    result.push_back(centerX + radius * cos(rad));              // x
    result.push_back(centerZ + radius * sin(rad));              // z
    result.push_back(centerY + waveHeight * cos(rad * waveFrequency)); // z

    result.push_back(waveAmplitude * sin(rad * waveFrequency)); // pitch
    result.push_back(atan2(centerZ + radius * sin(rad) - centerZ, centerX + radius * cos(rad) - centerX) * 180.0f / M_PI); // lookAtAngle
    return result;
}

void rotateAroundVector(float angle, float x, float y, float z)
{
    float length = 0, a = 0, b = 0;
    length = sqrt(x * x + y * y + z * z);
    x = x / length; y = y / length;  z= z / length;

    float c = cos(angle);
    float s = sin(angle);
    float t = 1 - c;

    GLfloat RotationMatrix[16] = {
        t * x * x + c,    t * x * y - s * z,  t * x * z + s * y,  0,
        t * x * y + s * z,  t * y * y + c,    t * y * z - s * x,  0,
        t * x * z - s * y,  t * y * z + s * x,  t * z * z + c,    0,
        0,            0,            0,            1
    };

    glMultMatrixf(RotationMatrix);
}

void drawBackground()
{
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
        glLoadIdentity();
        glOrtho(0, windowW, 0, windowH, -1, 1);

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
            glLoadIdentity();

            glDisable(GL_DEPTH_TEST);
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, textures[0]);

            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(0, 0);
            glTexCoord2f(1, 0); glVertex2f(windowW, 0);
            glTexCoord2f(1, 1); glVertex2f(windowW, windowH);
            glTexCoord2f(0, 1); glVertex2f(0, windowH);
            glEnd();

            glDisable(GL_TEXTURE_2D);
            glEnable(GL_DEPTH_TEST);

        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glMatrixMode(GL_PROJECTION);
}


void DrawInhabitants(int shadow)
{
    if (shadow == 0)
    {
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    }
    else
        glColor4f(0.00f, 0.00f, 0.00f, .6f);  // Shadow color

    // fish
    glPushMatrix();
        glEnable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, textures[1]);
        glRotatef(2.5, 0, -1, 0);
        glTranslatef(2.5, 1.5, 4);
        glScalef(2.5, 2.5, 2.5);
        drawOBJ(allOBJData[1]);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
    glPopMatrix();

    // human 1
    glPushMatrix();
        glEnable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, textures[1]);
        glRotatef(2.5, 0, -1, 0);
        glTranslatef(3.5, 2.5, 0);
        glScalef(0.09, 0.09, 0.09);
        drawOBJ(allOBJData[3]);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
    glPopMatrix();

    // half moon revolves on its own axis --objectA
    glPushMatrix();
        glEnable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, textures[1]);
        rotateAroundVector(yRot, 1.5, 2, 0);
        glScalef(0.8, 0.8, 0.8);
        drawOBJ(allOBJData[2]);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
    glPopMatrix();

    // future theme -viper & cos-wave moving --objectB
    glPushMatrix();
        glEnable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, textures[4]);

        vector<float> viperRot = viperRotation(0.5, 0.25, -0.5, 1, 1, 1, 20);

        glTranslatef(viperRot[0], viperRot[1], viperRot[2]);
        glRotatef(-viperRot[4], 0, 1, 0);
        glRotatef(viperRot[3], 1, 0, 0);

        glScalef(0.11, 0.11, 0.11);
        drawOBJ(allOBJData[7]);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
    glPopMatrix();

    // whale --objectC
    glPushMatrix();
        glEnable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, textures[4]);
        glTranslatef(-2.0f, 0.5 +  1.25 * cos(yRot), 1.25 * sin(yRot));
        glRotatef(sin(yRot) * 30.0f, 1.0f, 0.0f, 0.0f);

        glScalef(0.0009, 0.0009, 0.0009);
        drawOBJ(allOBJData[8]);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
    glPopMatrix();
}

void RenderScene(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    
    // background
    drawBackground();

    // castle
    glPushMatrix();
        glEnable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, textures[5]);
        glRotatef(10, 1, 0, 0);
        glRotatef(2.5, 0, -1, 0);
        //glScalef(0.008, 0.008, 0.008);
        glTranslatef(1.5, -1.25, 0);
        glScalef(0.65, 0.65, 0.65);
        drawOBJ(allOBJData[0]);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
    glPopMatrix();

    // Draw shadows first
    /*glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_STENCIL_TEST);
    glPushMatrix();
        glMultMatrixf(mShadowMatrix);
        DrawInhabitants(1);
    glPopMatrix();
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);*/

    // object has shadow
    DrawInhabitants(0);

    glutPostRedisplay();
    glutSwapBuffers();
}

void CrossProduct(Vector3f result, const Vector3f u, const Vector3f v)
{
    result[0] = u[1] * v[2] - v[1] * u[2];
    result[1] = -u[0] * v[2] + v[0] * u[2];
    result[2] = u[0] * v[1] - v[0] * u[1];
}

void NormalizeVector(Vector3f u)
{
    float scale = sqrtf(u[0] * u[0]) + (u[1] * u[1]) + (u[2] * u[2]);
    u[0] *= scale; u[1] *= scale; u[2] *= scale;
}

void GetPlaneEquation(Vector4f planeEq, const Vector3f p1, const Vector3f p2, const Vector3f p3)
{
    // Get two vectors... do the cross product
    Vector3f v1, v2;

    // V1 = p3 - p1
    v1[0] = p3[0] - p1[0];
    v1[1] = p3[1] - p1[1];
    v1[2] = p3[2] - p1[2];

    // V2 = P2 - p1
    v2[0] = p2[0] - p1[0];
    v2[1] = p2[1] - p1[1];
    v2[2] = p2[2] - p1[2];

    // Unit normal to plane - Not sure which is the best way here
    CrossProduct(planeEq, v1, v2);
    NormalizeVector(planeEq);
    // Back substitute to get D
    planeEq[3] = -(planeEq[0] * p3[0] + planeEq[1] * p3[1] + planeEq[2] * p3[2]);
}

void MakePlanarShadowMatrix(Matrix44f proj, const Vector4f planeEq, const Vector3f vLightPos)
{
    // These just make the code below easier to read. They will be 
    // removed by the optimizer.	
    float a = planeEq[0];
    float b = planeEq[1];
    float c = planeEq[2];
    float d = planeEq[3];

    float dx = -vLightPos[0];
    float dy = -vLightPos[1];
    float dz = -vLightPos[2];

    // Now build the projection matrix
    proj[0] = b * dy + c * dz;
    proj[1] = -a * dy;
    proj[2] = -a * dz;
    proj[3] = 0.0;

    proj[4] = -b * dx;
    proj[5] = a * dx + c * dz;
    proj[6] = -b * dz;
    proj[7] = 0.0;

    proj[8] = -c * dx;
    proj[9] = -c * dy;
    proj[10] = a * dx + b * dy;
    proj[11] = 0.0;

    proj[12] = -d * dx;
    proj[13] = -d * dy;
    proj[14] = -d * dz;
    proj[15] = a * dx + b * dy + c * dz;
    // Shadow matrix ready
}

void SetupRC()
{
    Vector3f vPoints[3] = { { 0.0f, -0.4f, 0.0f },
                          { 10.0f, -0.4f, 0.0f },
                          { 5.0f, -0.4f, -5.0f } };

    // Clear stencil buffer with zero, increment by one whenever anybody
    // draws into it. When stencil function is enabled, only write where
    // stencil value is zero. This prevents the transparent shadow from drawing
    // over itself
    glStencilOp(GL_INCR, GL_INCR, GL_INCR);
    glClearStencil(0);
    glStencilFunc(GL_EQUAL, 0x0, 0x01);

    // Cull backs of polygons
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // Setup light parameters
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, fNoLight);
    glLightfv(GL_LIGHT0, GL_AMBIENT, fLowLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, fBrightLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, fBrightLight);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    // Calculate shadow matrix
    Vector4f pPlane;
    GetPlaneEquation(pPlane, vPoints[0], vPoints[1], vPoints[2]);
    MakePlanarShadowMatrix(mShadowMatrix, pPlane, fLightPos);

    // Mostly use material tracking
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glMaterialfv(GL_FRONT, GL_SPECULAR, fBrightLight);
    glMateriali(GL_FRONT, GL_SHININESS, 128);

}

void TimerFunction(int value)
{
    glutPostRedisplay();
    glutTimerFunc(3, TimerFunction, 1);
}

// let all OBJ file in the same folder
void initialize()
{
    string folder = "final/model";
    getAllFileNames(folder, OBJFileNames);
    for (const auto& name : OBJFileNames)
    {
        if (name.ends_with(".obj")) 
        {
            OBJData model;
            if (LoadOBJ(folder + "/" + name, model))
            {
                allOBJData.push_back(model);
                cout << "Loaded: " << name << endl;
            }
        }
    }

    // Set up texture maps
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    folder = "final/texture";
    getAllFileNames(folder, textureFileNames);
    for (const auto& name : textureFileNames)
    {
        GLuint texID = loadTextureFromFile(folder + "/" + name);
        if (texID != 0) 
        {
            textures.push_back(texID);
            cout << "Loaded texture: " << name << " → ID: " << texID << endl;
        }
    }
}

void getAllFileNames(const string& folderPath, vector<string>& fileNames) 
{
    for (const auto& entry : filesystem::directory_iterator(folderPath))
        if (entry.is_regular_file())
            fileNames.push_back(entry.path().filename().string());
}

void CALLBACK vertexCallback(void* vertexData) 
{
    Vertex* v = static_cast<Vertex*>(vertexData);
    int index = static_cast<int>(activeModel->vertices.size());
    activeModel->vertices.push_back(*v);
    currentFan.push_back(index);

    if (currentFan.size() >= 3) 
    {
        vector<int> tri = { currentFan[0], currentFan[currentFan.size() - 2], currentFan[currentFan.size() - 1] };
        activeModel->faces.push_back(tri);
    }
}

void CALLBACK combineCallback(GLdouble coords[3], void* vertex_data[4], GLfloat weight[4], void** outData) 
{
    Vertex* v = new Vertex();
    v->x = static_cast<float>(coords[0]);
    v->y = static_cast<float>(coords[1]);
    v->z = static_cast<float>(coords[2]);

    v->u = v->v = 0;
    v->nx = v->ny = v->nz = 0;

    *outData = v;
}

void CALLBACK errorCallback(GLenum errorCode)
{
    const GLubyte* estring = gluErrorString(errorCode);
    cerr << "Tessellation Error: " << estring << endl;
}

void triangulateFace(const vector<Vertex*>& faceVertices, OBJData& model)
{
    tessellatedIndices.clear();
    currentFan.clear();
    GLUtesselator* tess = gluNewTess();
    gluTessCallback(tess, GLU_TESS_VERTEX, (void(CALLBACK*)())vertexCallback);
    gluTessCallback(tess, GLU_TESS_ERROR, (void(CALLBACK*)())errorCallback);
    gluTessCallback(tess, GLU_TESS_COMBINE, (void(CALLBACK*)())combineCallback);

    TessData tessData;
    activeTessData = &tessData;
    activeModel = &model;

    vector<GLdouble*> coordsAllocated;

    gluTessBeginPolygon(tess, nullptr);
    gluTessBeginContour(tess);

    for (const Vertex* v : faceVertices)
    {
        GLdouble* coord = new GLdouble[3]{ v->x, v->y, v->z };
        coordsAllocated.push_back(coord);
        gluTessVertex(tess, coord, const_cast<Vertex*>(v));
    }

    gluTessEndContour(tess);
    gluTessEndPolygon(tess);
    gluDeleteTess(tess);

    for (auto* coord : coordsAllocated)
        delete[] coord;

    for (const auto& tri : tessellatedIndices)
        model.faces.push_back(tri);
}

bool LoadOBJ(const string filename, OBJData& model) 
{
    ifstream file(filename);
    if (!file) 
    {
        cerr << "Cannot open " << filename << endl;
        return false;
    }

    vector<vector<float>> vlist, vtlist, vnlist;

    string line;
    while (getline(file, line)) 
    {
        istringstream iss(line);
        string prefix;
        iss >> prefix;

        if (prefix == "v") 
        {
            float x, y, z;
            iss >> x >> y >> z;
            vlist.push_back({ x, y, z });
        }
        else if (prefix == "vt") 
        {
            float u, v;
            iss >> u >> v;
            vtlist.push_back({ u, v });
        }
        else if (prefix == "vn") {
            float nx, ny, nz;
            iss >> nx >> ny >> nz;
            vnlist.push_back({ nx, ny, nz });
        }
        else if (prefix == "f") 
        {
            persistentVertices.clear();
            vector<Vertex*> faceVertices;
            string vert;

            while (iss >> vert) 
            {
                istringstream vs(vert);
                string i1, i2, i3;
                int vi = 0, vti = 0, vni = 0;

                size_t first = vert.find('/');
                size_t second = vert.find('/', first + 1);

                if (first == string::npos)
                    vi = stoi(vert);
                else if (second == string::npos) 
                {
                    vi = stoi(vert.substr(0, first));
                    vti = stoi(vert.substr(first + 1));
                }
                else 
                {
                    vi = stoi(vert.substr(0, first));
                    string mid = vert.substr(first + 1, second - first - 1);
                    if (!mid.empty()) vti = stoi(mid);
                    vni = stoi(vert.substr(second + 1));
                }

                Vertex temp;
                if (vi) { auto& p = vlist[vi - 1];  temp.x = p[0]; temp.y = p[1]; temp.z = p[2]; }
                if (vti) { auto& t = vtlist[vti - 1]; temp.u = t[0]; temp.v = t[1]; }
                if (vni) { auto& n = vnlist[vni - 1]; temp.nx = n[0]; temp.ny = n[1]; temp.nz = n[2]; }

                persistentVertices.push_back(temp);
                faceVertices.push_back(&persistentVertices.back());
            }

            triangulateFace(faceVertices, model);
        }
    }

    return true;
}

GLuint loadTextureFromFile(const string folderPath)
{
    Mat image = imread(folderPath, IMREAD_UNCHANGED);
    if (image.empty()) 
    {
        cerr << "Failed to load image: " << folderPath << endl;
        return 0;
    }

    if (image.channels() == 3)
        cvtColor(image, image, COLOR_BGR2RGB);
    else if (image.channels() == 4)
        cvtColor(image, image, COLOR_BGRA2RGBA);
    flip(image, image, 0);

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0,
        (image.channels() == 4 ? GL_RGBA : GL_RGB),
        image.cols, image.rows, 0,
        (image.channels() == 4 ? GL_RGBA : GL_RGB),
        GL_UNSIGNED_BYTE, image.data);

    return texID;
}

void drawOBJ(const OBJData& model) 
{
    glBegin(GL_TRIANGLES);
    for (const auto& face : model.faces) 
    {
        for (int idx : face) 
        {
            if (idx < 0 || idx >= model.vertices.size()) 
            {
                cerr << "Draw error: invalid vertex index " << idx << endl;
                continue;
            }
            const Vertex& v = model.vertices[idx];
            glNormal3f(v.nx, v.ny, v.nz);
            glTexCoord2f(v.u, v.v);
            glVertex3f(v.x, v.y, v.z);
        }
    }
    glEnd();
}