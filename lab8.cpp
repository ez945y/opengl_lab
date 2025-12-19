#define GL_SILENCE_DEPRECATION // 靜默 macOS OpenGL 棄用警告
#include <GLUT/glut.h> // macOS
#include <cstdio>      // For printf
#include <cstdlib>     // For exit
#include <cmath>       // For sqrt
// OpenCV 和紋理相關內容已被移除

// 二十面體數據
#define X .525731112119133606
#define Z .850650808352039932

static GLfloat vdata[12][3] = {
   {-X, 0.0, Z}, {X, 0.0, Z}, {-X, 0.0, -Z}, {X, 0.0, -Z},
   {0.0, Z, X}, {0.0, Z, -X}, {0.0, -Z, X}, {0.0, -Z, -X},
   {Z, X, 0.0}, {-Z, X, 0.0}, {Z, -X, 0.0}, {-Z, -X, 0.0}
};

static GLuint tindices[20][3] = {
   {1,4,0}, {4,9,0}, {4,5,9}, {8,5,4}, {1,8,4},
   {1,10,8}, {10,3,8}, {8,3,5}, {3,2,5}, {3,7,2},
   {3,10,7}, {10,6,7}, {6,11,7}, {6,0,11}, {6,1,0},
   {10,1,6}, {11,0,9}, {2,11,9}, {5,2,9}, {11,2,7}
};

// 全局控制變量
int subdivisionLevel = 1; // 初始細分級別稍微降低一些，避免初始過於平滑
GLfloat rotX = 0.0f;
GLfloat rotY = 0.0f;
GLenum currentPolygonMode = GL_FILL;

// 選單項 ID
#define MENU_LINE 1
#define MENU_FILL 2
#define MENU_EXIT 3

// 向量歸一化
void normalize(GLfloat v[3]) {
    GLfloat d = sqrt(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
    if (d == 0.0) {
        // 可以選擇報錯或設置為某個默認值，這裡避免除零
        v[0] = v[1] = v[2] = 0; 
        return;
    }
    v[0] /= d; v[1] /= d; v[2] /= d;
}

// 遞歸繪製細分三角形
void drawTriangleSubdivided(GLfloat* v1, GLfloat* v2, GLfloat* v3, int depth) {
    if (depth == 0) {
        glNormal3fv(v1); glVertex3fv(v1);
        glNormal3fv(v2); glVertex3fv(v2);
        glNormal3fv(v3); glVertex3fv(v3);
        return;
    }

    GLfloat v12[3], v23[3], v31[3];
    for (int i=0; i<3; i++) {
        v12[i] = v1[i]+v2[i];
        v23[i] = v2[i]+v3[i];
        v31[i] = v3[i]+v1[i];
    }
    normalize(v12);
    normalize(v23);
    normalize(v31);

    drawTriangleSubdivided(v1, v12, v31, depth-1);
    drawTriangleSubdivided(v2, v23, v12, depth-1);
    drawTriangleSubdivided(v3, v31, v23, depth-1);
    drawTriangleSubdivided(v12, v23, v31, depth-1);
}

// 繪製二十面體函數
void drawIcosahedron(GLenum shade_mode, int depth) {
    glShadeModel(shade_mode);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 20; i++) {
        if (shade_mode == GL_FLAT) {
            GLfloat v_1[3], v_2[3], face_normal[3];
            for(int k=0; k<3; k++) v_1[k] = vdata[tindices[i][1]][k] - vdata[tindices[i][0]][k];
            for(int k=0; k<3; k++) v_2[k] = vdata[tindices[i][2]][k] - vdata[tindices[i][0]][k];
            face_normal[0] = v_1[1]*v_2[2] - v_1[2]*v_2[1];
            face_normal[1] = v_1[2]*v_2[0] - v_1[0]*v_2[2];
            face_normal[2] = v_1[0]*v_2[1] - v_1[1]*v_2[0];
            normalize(face_normal);
            glNormal3fv(face_normal);
            glVertex3fv(vdata[tindices[i][0]]);
            glVertex3fv(vdata[tindices[i][1]]);
            glVertex3fv(vdata[tindices[i][2]]);
        } else if (shade_mode == GL_SMOOTH) {
            if (depth == 0) { // 非細分的平滑著色
                 for (int j = 0; j < 3; j++) {
                    GLfloat vertex_normal[3]; 
                    vertex_normal[0] = vdata[tindices[i][j]][0];
                    vertex_normal[1] = vdata[tindices[i][j]][1];
                    vertex_normal[2] = vdata[tindices[i][j]][2];
                    normalize(vertex_normal);
                    glNormal3fv(vertex_normal);
                    glVertex3fv(vdata[tindices[i][j]]);
                }
            } else { // 細分模式 (本身就是 GL_SMOOTH)
                GLfloat v1[3], v2[3], v3[3];
                for(int k=0; k<3; k++) v1[k] = vdata[tindices[i][0]][k];
                for(int k=0; k<3; k++) v2[k] = vdata[tindices[i][1]][k];
                for(int k=0; k<3; k++) v3[k] = vdata[tindices[i][2]][k];
                // 初始頂點已經是歸一化的
                drawTriangleSubdivided(v1, v2, v3, depth);
            }
        }
    }
    glEnd();
}

// 繪製底部長方體
void drawThickerFloor() {
    // 內容暫時移除或稍後根據需求調整
}

// 繪製 Cube
void drawCube() {
    // 內容暫時移除或稍後根據需求調整
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glPolygonMode(GL_FRONT_AND_BACK, currentPolygonMode);

    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);
    int viewportWidth = w / 3;
    int viewportHeight = h;

    // Viewport 1: Flat Shading
    glViewport(0, 0, viewportWidth, viewportHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)viewportWidth / (GLfloat)viewportHeight, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(2.5, 2.0, 3.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0);
    glRotatef(rotX, 1.0, 0.0, 0.0);
    glRotatef(rotY, 0.0, 1.0, 0.0);
    drawIcosahedron(GL_FLAT, 0);

    // Viewport 2: Interpolate (Smooth) Shading
    glViewport(viewportWidth, 0, viewportWidth, viewportHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)viewportWidth / (GLfloat)viewportHeight, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0);
    glRotatef(rotX, 1.0, 0.0, 0.0);
    glRotatef(rotY, 0.0, 1.0, 0.0);
    drawIcosahedron(GL_SMOOTH, 0);

    // Viewport 3: Subdivision
    glViewport(viewportWidth * 2, 0, viewportWidth, viewportHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)viewportWidth / (GLfloat)viewportHeight, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0); // 與中間視圖使用相同的LookAt，更容易比較細分效果
    glRotatef(rotX, 1.0, 0.0, 0.0);
    glRotatef(rotY, 0.0, 1.0, 0.0);
    drawIcosahedron(GL_SMOOTH, subdivisionLevel);

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    // Reshape不再負責設置單個viewport，display函數會處理多個viewport
    // glViewport(0, 0, (GLsizei)w, (GLsizei)h);
    // glMatrixMode(GL_PROJECTION);
    // glLoadIdentity();
    // gluPerspective(60.0, (GLfloat)w / (GLfloat)h, 1.0, 100.0);
    // glMatrixMode(GL_MODELVIEW);
    // glLoadIdentity(); // 確保ModelView也被重置
    glutPostRedisplay(); // 窗口大小改變時重繪
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case '=':
            if (subdivisionLevel < 5) subdivisionLevel++;
            break;
        case '-':
            if (subdivisionLevel > 0) subdivisionLevel--;
            break;
        case 27: // ESCAPE key
            exit(0);
            break;
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_UP:    rotX -= 5.0f; break;
        case GLUT_KEY_DOWN:  rotX += 5.0f; break;
        case GLUT_KEY_LEFT:  rotY -= 5.0f; break;
        case GLUT_KEY_RIGHT: rotY += 5.0f; break;
    }
    glutPostRedisplay();
}

void processMenuEvents(int option) {
    switch (option) {
        case MENU_LINE: currentPolygonMode = GL_LINE; break;
        case MENU_FILL: currentPolygonMode = GL_FILL; break;
        case MENU_EXIT: exit(0); break;
    }
    glutPostRedisplay();
}

void createGLUTMenus() {
    int menu = glutCreateMenu(processMenuEvents);
    glutAddMenuEntry("Line Mode", MENU_LINE);
    glutAddMenuEntry("Fill Mode", MENU_FILL);
    glutAddMenuEntry("Exit", MENU_EXIT);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}

// Main 函數
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(900, 300); // 調整窗口大小以更好地容納3個視口
    glutCreateWindow("Icosahedron Viewer: Flat | Smooth | Subdivided");

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f); // 深色背景
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    // 如果使用 normalize(vertex_normal) 則需要啟用 GL_NORMALIZE 或 GL_RESCALE_NORMAL
    // 否則變換可能導致法線不再是單位長度。對於此處的實現，我們在CPU端歸一化，所以可能不是嚴格必須
    // 但開啟通常是個好習慣，除非有性能瓶頸
    glEnable(GL_NORMALIZE); 

    GLfloat light_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat light_diffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f }; // 稍微降低漫反射，避免過曝
    GLfloat light_specular[] = { 0.6f, 0.6f, 0.6f, 1.0f }; // 降低高光
    GLfloat light_position[] = { 5.0f, 5.0f, 10.0f, 0.0f }; // 光源放遠一些

    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);

    GLfloat mat_ambient[] = { 0.3f, 0.2f, 0.2f, 1.0f }; // 稍微給點顏色
    GLfloat mat_diffuse[] = { 0.8f, 0.7f, 0.7f, 1.0f }; // 主要顏色
    GLfloat mat_specular[] = { 0.9f, 0.9f, 0.9f, 1.0f }; // 高光顏色
    GLfloat mat_shininess[] = { 50.0f }; // 高光強度

    glMaterialfv(GL_FRONT, GL_AMBIENT, mat_ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, mat_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    createGLUTMenus();

    glutMainLoop();
    return 0;
}