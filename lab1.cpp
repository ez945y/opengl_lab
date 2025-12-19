#include <stdio.h>
#include <stdlib.h>
#include <GL/freeglut.h>
#include <math.h>

float r = 2.0f;
float rotateX = 0.0f;
float rotateY = 0.0f;
float rotateZ = 0.0f;
float translateX = 0.0f;
float translateY = 0.0f;
float translateZ = 0.0f;
float scaleX = 1.0f;
float scaleY = 1.0f;
float scaleZ = 1.0f;
float vectorX1, vectorY1, vectorZ1, vectorX2, vectorY2, vectorZ2;
float orbitAngle = 0.0f; // 公轉角度

void drawAxes() {
    glLineWidth(2.0);
    
    // X軸 (紅色)
    glBegin(GL_LINES);
    glColor3f(1.0, 0.0, 0.0);
    glVertex3f(-10.0, 0.0, 0.0);
    glVertex3f(10.0, 0.0, 0.0);
    glEnd();
    
    // Y軸 (綠色)
    glBegin(GL_LINES);
    glColor3f(0.0, 1.0, 0.0);
    glVertex3f(0.0, -10.0, 0.0);
    glVertex3f(0.0, 10.0, 0.0);
    glEnd();
    
    // Z軸 (藍色)
    glBegin(GL_LINES);
    glColor3f(0.0, 0.0, 1.0);
    glVertex3f(0.0, 0.0, -10.0);
    glVertex3f(0.0, 0.0, 10.0);
    glEnd();
}

void drawCube() {
    // 繪製立方體的六個面，每個面用兩個三角形
    glBegin(GL_TRIANGLES);

    glColor3f(1.0f, 0.0f, 0.0f); // 紅色
    glVertex3f(-r, -r, r);
    glVertex3f(r, -r, r);
    glVertex3f(r, r, r);

    glVertex3f(-r, -r, r);
    glVertex3f(r, r, r);
    glVertex3f(-r, r, r);

    glColor3f(0.0f, 1.0f, 0.0f); // 綠色
    glVertex3f(-r, -r, -r);
    glVertex3f(-r, r, -r);
    glVertex3f(r, r, -r);

    glVertex3f(-r, -r, -r);
    glVertex3f(r, r, -r);
    glVertex3f(r, -r, -r);

    glColor3f(0.0f, 0.0f, 1.0f); // 藍色
    glVertex3f(-r, r, -r);
    glVertex3f(-r, r, r);
    glVertex3f(r, r, r);

    glVertex3f(-r, r, -r);
    glVertex3f(r, r, r);
    glVertex3f(r, r, -r);

    glColor3f(1.0f, 1.0f, 0.0f); // 黃色
    glVertex3f(-r, -r, -r);
    glVertex3f(r, -r, -r);
    glVertex3f(r, -r, r);

    glVertex3f(-r, -r, -r);
    glVertex3f(r, -r, r);
    glVertex3f(-r, -r, r);

    glColor3f(1.0f, 0.0f, 1.0f); // 紫色
    glVertex3f(r, -r, -r);
    glVertex3f(r, r, -r);
    glVertex3f(r, r, r);

    glVertex3f(r, -r, -r);
    glVertex3f(r, r, r);
    glVertex3f(r, -r, r);

    glColor3f(0.0f, 1.0f, 1.0f); // 青色
    glVertex3f(-r, -r, -r);
    glVertex3f(-r, -r, r);
    glVertex3f(-r, r, r);

    glVertex3f(-r, -r, -r);
    glVertex3f(-r, r, r);
    glVertex3f(-r, r, -r);

    glEnd();
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 'w':
            rotateX += 5.0f;
            break;
        case 's':
            rotateX -= 5.0f;
            break;
        case 'a':
            rotateY += 5.0f;
            break;
        case 'd':
            rotateY -= 5.0f;
            break;
        case 'q':
            rotateZ += 5.0f;
            break;
        case 'e':
            rotateZ -= 5.0f;
            break;
        case 'j':
            translateX -= 0.5f;
            break;
        case 'l':
            translateX += 0.5f;
            break;
        case 'i':
            translateY += 0.5f;
            break;
        case 'k':
            translateY -= 0.5f;
            break;
        case 't':
            scaleX += 0.1f;
            scaleY += 0.1f;
            scaleZ += 0.1f;
            break;
        case 'g':
            scaleX -= 0.1f;
            scaleY -= 0.1f;
            scaleZ -= 0.1f;
            break;
        case 'b':
            rotateX = 0.0f;
            rotateY = 0.0f;
            rotateZ = 0.0f;
            translateX = 0.0f;
            translateY = 0.0f;
            translateZ = 0.0f;
            scaleX = 1.0f;
            scaleY = 1.0f;
            scaleZ = 1.0f;
            orbitAngle = 0.0f;
            break;
        case 'u':
            translateZ += 0.5f;
            break;
        case 'o':
            translateZ -= 0.5f;
            break;
        case 'c': // 沿著輸入軸逆時針旋轉
            orbitAngle += 5.0f;
            break;
        case 'v': // 沿著輸入軸順時針旋轉
            orbitAngle -= 5.0f;
            break;
        default:
            break;
        
    }
    glutPostRedisplay();
}

// 旋轉矩陣
void rotateMatrix(float angle, float x, float y, float z, float matrix[16]) {
  float radians = angle * M_PI / 180.0f;
  float c = cos(radians);
  float s = sin(radians);
  float one_minus_c = 1.0f - c;

  matrix[0] = x * x * one_minus_c + c;
  matrix[1] = x * y * one_minus_c + z * s;
  matrix[2] = x * z * one_minus_c - y * s;
  matrix[3] = 0.0f;

  matrix[4] = y * x * one_minus_c - z * s;
  matrix[5] = y * y * one_minus_c + c;
  matrix[6] = y * z * one_minus_c + x * s;
  matrix[7] = 0.0f;

  matrix[8] = z * x * one_minus_c + y * s;
  matrix[9] = z * y * one_minus_c - x * s;
  matrix[10] = z * z * one_minus_c + c;
  matrix[11] = 0.0f;

  matrix[12] = 0.0f;
  matrix[13] = 0.0f;
  matrix[14] = 0.0f;
  matrix[15] = 1.0f;
}

// 平移矩陣
void translateMatrix(float x, float y, float z, float matrix[16]) {
  matrix[0] = 1.0f;
  matrix[1] = 0.0f;
  matrix[2] = 0.0f;
  matrix[3] = 0.0f;

  matrix[4] = 0.0f;
  matrix[5] = 1.0f;
  matrix[6] = 0.0f;
  matrix[7] = 0.0f;

  matrix[8] = 0.0f;
  matrix[9] = 0.0f;
  matrix[10] = 1.0f;
  matrix[11] = 0.0f;

  matrix[12] = x;
  matrix[13] = y;
  matrix[14] = z;
  matrix[15] = 1.0f;
}

// 縮放矩陣
void scaleMatrix(float x, float y, float z, float matrix[16]) {
  matrix[0] = x;
  matrix[1] = 0.0f;
  matrix[2] = 0.0f;
  matrix[3] = 0.0f;

  matrix[4] = 0.0f;
  matrix[5] = y;
  matrix[6] = 0.0f;
  matrix[7] = 0.0f;

  matrix[8] = 0.0f;
  matrix[9] = 0.0f;
  matrix[10] = z;
  matrix[11] = 0.0f;

  matrix[12] = 0.0f;
  matrix[13] = 0.0f;
  matrix[14] = 0.0f;
  matrix[15] = 1.0f;
}

void RenderScene(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    
    gluLookAt(5.0, 5.0, 5.0,    // 攝影機位置
              0.0, 0.0, 0.0,    // 觀看目標
              0.0, 1.0, 0.0);   // 上方向
    
    drawAxes();
    
    // 繪製任意輸入的軸
    glBegin(GL_LINES);
    glColor3f(1.0, 1.0, 0.0);
    glVertex3f(vectorX1, vectorY1, vectorZ1);
    glVertex3f(vectorX2, vectorY2, vectorZ2);
    glEnd();
    
    // 計算旋轉軸的單位向量（用於公轉）
    float axisX = vectorX2 - vectorX1;
    float axisY = vectorY2 - vectorY1;
    float axisZ = vectorZ2 - vectorZ1;
    float axisLength = sqrt(axisX * axisX + axisY * axisY + axisZ * axisZ);
    if (axisLength > 0) {  // 避免除以0
        axisX /= axisLength;
        axisY /= axisLength;
        axisZ /= axisLength;
    } else {
        axisX = 0.0f;
        axisY = 1.0f;  // 預設Y軸，避免無效軸
        axisZ = 0.0f;
    }
 
    float rotationMatrixX[16];
    float rotationMatrixY[16];
    float rotationMatrixZ[16];
    float translationMatrix[16];
    float scaleMatrixValues[16];
    float orbitMatrix[16];

    // 公轉變換
    // 1. 將坐標系移到公轉軸起點
    translateMatrix(vectorX1, vectorY1, vectorZ1, translationMatrix);
    glMultMatrixf(translationMatrix);
    
    // 2. 沿著指定軸公轉
    rotateMatrix(orbitAngle, axisX, axisY, axisZ, orbitMatrix);
    glMultMatrixf(orbitMatrix);
    
    // 3. 將坐標系移回原位
    translateMatrix(-vectorX1, -vectorY1, -vectorZ1, translationMatrix);
    glMultMatrixf(translationMatrix);

    // 局部變換：先平移，再縮放和旋轉
    translateMatrix(translateX, translateY, translateZ, translationMatrix);
    glMultMatrixf(translationMatrix);

    scaleMatrix(scaleX, scaleY, scaleZ, scaleMatrixValues);
    glMultMatrixf(scaleMatrixValues);

    // 應用世界座標系下的旋轉
    rotateMatrix(rotateX, 1.0f, 0.0f, 0.0f, rotationMatrixX);
    rotateMatrix(rotateY, 0.0f, 1.0f, 0.0f, rotationMatrixY);
    rotateMatrix(rotateZ, 0.0f, 0.0f, 1.0f, rotationMatrixZ);
    
    // 按照 Z -> Y -> X 的順序應用旋轉（世界座標系）
    glMultMatrixf(rotationMatrixZ);
    glMultMatrixf(rotationMatrixY);
    glMultMatrixf(rotationMatrixX);

    // 繪製立方體
    drawCube();

    glutSwapBuffers();
}



void init() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);
}

void ChangeSize(int w, int h) {
    printf("Window Size= %d X %d\n", w, h);
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-10, 10, -10, 10, -20, 20);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    if (argc == 7) {
        vectorX1 = float(atof(argv[1]));
        vectorY1 = float(atof(argv[2]));
        vectorZ1 = float(atof(argv[3]));
        vectorX2 = float(atof(argv[4]));
        vectorY2 = float(atof(argv[5]));
        vectorZ2 = float(atof(argv[6]));
        printf("vectorX1: %f\n", vectorX1);
        printf("vectorY1: %f\n", vectorY1);
        printf("vectorZ1: %f\n", vectorZ1);
        printf("vectorX2: %f\n", vectorX2);
        printf("vectorY2: %f\n", vectorY2);
        printf("vectorZ2: %f\n", vectorZ2);
    }
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(400, 400);
    glutInitWindowPosition(600, 80);
    glutCreateWindow("Lab4");
    glEnable(GL_CULL_FACE);
    glDepthFunc(GL_LESS);

    glutReshapeFunc(ChangeSize);
    glutKeyboardFunc(keyboard);
    glutDisplayFunc(RenderScene);
    glutMainLoop();
    return 0;
}
