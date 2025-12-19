#include <stdio.h>
#include <stdlib.h>
#include <GL/freeglut.h>
#include <math.h>
#include <vector>

// 定義維度選項
#define DIM_10 123
#define DIM_13 124
#define DIM_15 125

// 定義點的類型
enum PointType {
    START_END_POINT,  // 起點或終點
    EAST_POINT,      // 東方點（右方）
    NORTHEAST_POINT  // 東北方點（右上方）
};

// 定義區域類型
enum Region {
    REGION_1 = 1,    // 第一象限 0° ~ 45°
    REGION_2,        // 第一象限 45° ~ 90°
    REGION_3,        // 第二象限 90° ~ 135°
    REGION_4,        // 第二象限 135° ~ 180°
    REGION_5,        // 第三象限 180° ~ 225°
    REGION_6,        // 第三象限 225° ~ 270°
    REGION_7,        // 第四象限 270° ~ 315°
    REGION_8         // 第四象限 315° ~ 360°
};

// 存儲點的結構
struct Point {
    int x;
    int y;
    PointType type;
    Region region;
    Point(int _x, int _y, PointType _type, Region _region) : x(_x), y(_y), type(_type), region(_region) {}
};

// 全域變數
int coordRange = 10; // 預設座標範圍為(-10,10)
std::vector<std::pair<int, int> > points; // 儲存所有點的座標
std::vector<Point> filledCells; // 儲存已填充的格子座標
const float LINE_WIDTH = 1.0f; // 線寬
const float TOTAL_WIDTH = 20.0f; // 總寬度固定為20

// NEW Global variables for animation
std::vector<Point> pointsToFill;      // Points to be filled by animation
unsigned int currentFillIndex = 0;   // Index for pointsToFill
const int FILL_ANIMATION_DELAY = 50; // Milliseconds between filling each cell
bool isFillingAnimated = false;      // Flag to indicate if animation is active

// 判斷線段所在的區域
Region determineRegion(int x0, int y0, int x1, int y1) {
    int dx = x1 - x0;
    int dy = y1 - y0;
    
    // 計算角度（弧度）
    double angle = atan2(dy, dx) * 180.0 / M_PI;
    
    // 確保角度在 0-360 度之間
    if (angle < 0) {
        angle += 360.0;
    }
    
    // 根據角度判斷區域
    if (angle >= 0 && angle < 45) return REGION_1;
    else if (angle >= 45 && angle < 90) return REGION_2;
    else if (angle >= 90 && angle < 135) return REGION_3;
    else if (angle >= 135 && angle < 180) return REGION_4;
    else if (angle >= 180 && angle < 225) return REGION_5;
    else if (angle >= 225 && angle < 270) return REGION_6;
    else if (angle >= 270 && angle < 315) return REGION_7;
    else return REGION_8;
}

// NEW Animation function
void animateFill(int value) {
    if (!isFillingAnimated || currentFillIndex >= pointsToFill.size()) {
        isFillingAnimated = false;
        pointsToFill.clear(); 
        currentFillIndex = 0;
        // Animation finished or stopped
        if (value != 1) { // value == 1 can be used for explicit stop without message
            printf("動畫完成或已停止。\n");
        }
        glutPostRedisplay();
        return;
    }

    filledCells.push_back(pointsToFill[currentFillIndex]);
    currentFillIndex++;
    
    glutPostRedisplay();
    
    if (currentFillIndex < pointsToFill.size() && isFillingAnimated) {
        glutTimerFunc(FILL_ANIMATION_DELAY, animateFill, 0);
    } else {
        // Animation finished
        isFillingAnimated = false;
        printf("動畫填充完成！\n");
        pointsToFill.clear(); 
        currentFillIndex = 0;
    }
}

// 填充格子（帶顏色）
void fillCell(int x, int y, PointType type, Region region) {
    float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
    float xPos = x * gridSpacing;
    float yPos = y * gridSpacing;
    
    // 根據點類型和區域設置顏色
    switch(region) {
        case REGION_1:
            // Region1 保持使用藍色和綠色
            switch(type) {
                case START_END_POINT:
                    glColor3f(1.0, 0.0, 0.0); // 紅色 - 起點和終點
                    break;
                case EAST_POINT:
                    glColor3f(0.0, 1.0, 0.0); // 綠色 - 東方點
                    break;
                case NORTHEAST_POINT:
                    glColor3f(0.0, 0.0, 1.0); // 藍色 - 東北方點
                    break;
            }
            break;
        case REGION_2:
            // Region2 使用黃色和橙色
            switch(type) {
                case START_END_POINT:
                    glColor3f(1.0, 0.0, 0.0); // 紅色 - 起點和終點
                    break;
                case EAST_POINT:
                    glColor3f(1.0, 1.0, 0.0); // 淺黃色 - 東方點
                    break;
                case NORTHEAST_POINT:
                    glColor3f(1.0, 0.5, 0.0); // 深橙色 - 東北方點
                    break;
            }
            break;
        case REGION_3:
            // Region3 使用青色
            switch(type) {
                case START_END_POINT:
                    glColor3f(1.0, 0.0, 0.0); // 紅色 - 起點和終點
                    break;
                case EAST_POINT:
                    glColor3f(0.0, 1.0, 1.0); // 淺青色 - 東方點
                    break;
                case NORTHEAST_POINT:
                    glColor3f(0.0, 0.5, 0.5); // 深青色 - 東北方點
                    break;
            }
            break;
        case REGION_4:
            // Region4 使用紫色
            switch(type) {
                case START_END_POINT:
                    glColor3f(1.0, 0.0, 0.0); // 紅色 - 起點和終點
                    break;
                case EAST_POINT:
                    glColor3f(0.5, 0.0, 0.5); // 淺紫色 - 東方點
                    break;
                case NORTHEAST_POINT:
                    glColor3f(0.3, 0.0, 0.3); // 深紫色 - 東北方點
                    break;
            }
            break;
        case REGION_5:
            // Region5 使用粉色
            switch(type) {
                case START_END_POINT:
                    glColor3f(1.0, 0.0, 0.0); // 紅色 - 起點和終點
                    break;
                case EAST_POINT:
                    glColor3f(1.0, 0.7, 0.7); // 淺粉色 - 東方點
                    break;
                case NORTHEAST_POINT:
                    glColor3f(1.0, 0.4, 0.4); // 深粉色 - 東北方點
                    break;
            }
            break;
        case REGION_6:
            // Region6 使用灰色
            switch(type) {
                case START_END_POINT:
                    glColor3f(1.0, 0.0, 0.0); // 紅色 - 起點和終點
                    break;
                case EAST_POINT:
                    glColor3f(0.8, 0.8, 0.8); // 淺灰色 - 東方點
                    break;
                case NORTHEAST_POINT:
                    glColor3f(0.4, 0.4, 0.4); // 深灰色 - 東北方點
                    break;
            }
            break;
        case REGION_7:
            // Region7 使用棕色
            switch(type) {
                case START_END_POINT:
                    glColor3f(1.0, 0.0, 0.0); // 紅色 - 起點和終點
                    break;
                case EAST_POINT:
                    glColor3f(0.8, 0.6, 0.4); // 淺棕色 - 東方點
                    break;
                case NORTHEAST_POINT:
                    glColor3f(0.5, 0.3, 0.1); // 深棕色 - 東北方點
                    break;
            }
            break;
        case REGION_8:
            // Region8 使用綠色
            switch(type) {
                case START_END_POINT:
                    glColor3f(1.0, 0.0, 0.0); // 紅色 - 起點和終點
                    break;
                case EAST_POINT:
                    glColor3f(0.5, 1.0, 0.5); // 淺綠色 - 東方點
                    break;
                case NORTHEAST_POINT:
                    glColor3f(0.0, 0.5, 0.0); // 深綠色 - 東北方點
                    break;
            }
            break;
    }
    
    glBegin(GL_QUADS);
    glVertex2f(xPos, yPos);
    glVertex2f(xPos + gridSpacing, yPos);
    glVertex2f(xPos + gridSpacing, yPos + gridSpacing);
    glVertex2f(xPos, yPos + gridSpacing);
    glEnd();
}

// 中點畫線算法
void midpoint_line_all_slopes(int x0, int y0, int x1, int y1) {
    // 判斷並輸出區域
    Region region = determineRegion(x0, y0, x1, y1);
    printf("線段位於第 %d 區域\n", region);
    
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int x = x0;
    int y = y0;

    bool steep = dy > dx;

    if (steep) {
        std::swap(x, y);
        std::swap(dx, dy);
        std::swap(x0, y0);
        std::swap(x1, y1);
        std::swap(sx, sy);
    }

    int d = 2 * dy - dx;
    int delE = 2 * dy;
    int delNE = 2 * (dy - dx);

    // 添加起點
    if (steep) {
        filledCells.push_back(Point(y, x, START_END_POINT, region));
    } else {
        filledCells.push_back(Point(x, y, START_END_POINT, region));
    }

    while (true) {
        PointType currentType;
        
        if (d <= 0) {
            d += delE;
            x += sx;
            currentType = EAST_POINT;  // d < 0，選擇 E 點（藍色）
        } else {
            d += delNE;
            x += sx;
            y += sy;
            currentType = NORTHEAST_POINT;  // d >= 0，選擇 NE 點（綠色）
        }

        int currentX = steep ? y : x;
        int currentY = steep ? x : y;
        
        // 如果是起點或終點，使用紅色
        if ((currentX == x1 && currentY == y1) || (currentX == x0 && currentY == y0)) {
            currentType = START_END_POINT;
        }
        
        filledCells.push_back(Point(currentX, currentY, currentType, region));

        if ((sx > 0 && x >= x1) || (sx < 0 && x <= x1)) {
            // 確保終點被標記為紅色
            if (steep) {
                filledCells.push_back(Point(y1, x1, START_END_POINT, region));
            } else {
                filledCells.push_back(Point(x1, y1, START_END_POINT, region));
            }
            break;
        }
    }
}

// 繪製網格
void drawGrid() {
    glLineWidth(LINE_WIDTH);
    glColor3f(1.0, 0.0, 0.0); // 紅色線

    // 計算網格間距
    float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
    float margin = LINE_WIDTH/2;

    // 繪製垂直線
    glBegin(GL_LINES);
    for(int x = -coordRange; x <= coordRange + 1; x++) {
        float xPos = x * gridSpacing;
        glVertex2f(xPos, -coordRange * gridSpacing);
        glVertex2f(xPos, (coordRange + 1) * gridSpacing);
    }
    glEnd();

    // 繪製水平線
    glBegin(GL_LINES);
    for(int y = -coordRange; y <= coordRange + 1; y++) {
        float yPos = y * gridSpacing;
        glVertex2f(-coordRange * gridSpacing, yPos);
        glVertex2f((coordRange + 1) * gridSpacing, yPos);
    }
    glEnd();
    
    // 繪製原點標記和周圍格子
    glColor3f(0.0, 1.0, 0.0); // 綠色原點
    glPointSize(5.0);
    glBegin(GL_POINTS);
    glVertex2f(0.0, 0.0);
    glVertex2f(0.0, gridSpacing);
    glVertex2f(gridSpacing, 0.0);
    glVertex2f(gridSpacing, gridSpacing);
    glEnd();
}

// 繪制已填充的格子
void drawFilledCells() {
    for(size_t i = 0; i < filledCells.size(); ++i) {
        const Point& point = filledCells[i];
        fillCell(point.x, point.y, point.type, point.region);
    }
}

// 右鍵選單回調函數
void processMenu(int value) {
    switch(value) {
        case DIM_10:
            coordRange = 10;
            break;
        case DIM_13:
            coordRange = 13;
            break;
        case DIM_15:
            coordRange = 15;
            break;
    }
    filledCells.clear(); // 清空已填充的格子
    points.clear();      // 清空當前繪製的點
    
    // NEW: Clear animation state
    pointsToFill.clear();
    currentFillIndex = 0;
    if (isFillingAnimated) {
        isFillingAnimated = false; // This will cause the current timer event to stop rescheduling
        // We could also try to explicitly cancel the timer if GLUT supports it,
        // but letting it expire once without rescheduling is usually sufficient.
        printf("動畫已因座標更改而停止。\n");
    }

    printf("座標系範圍已更改為: (-%d, %d)\n", coordRange, coordRange);
    glutPostRedisplay();
}

// 判斷點是否在邊的內側（使用向量叉積）
bool isInside(int x, int y, int x1, int y1, int x2, int y2) {
    // 計算向量叉積
    // 使用逆時針方向，如果點在邊的左側（內側），叉積為正
    return (x2 - x1) * (y - y1) - (y2 - y1) * (x - x1) > 0;
}

// 使用半空間方法填充多邊形
void fillPolygon(const std::vector<std::pair<int, int>>& vertices) {
    if(vertices.size() < 3) return;
    
    if (isFillingAnimated) {
        printf("動畫正在進行中，請稍候。\n");
        return;
    }

    pointsToFill.clear(); // 清空先前的待填充點
    currentFillIndex = 0; // 重置索引

    printf("開始準備填充多邊形 (動畫)\n");
    
    // 找到多邊形的邊界框
    int minX = vertices[0].first;
    int maxX = vertices[0].first;
    int minY = vertices[0].second;
    int maxY = vertices[0].second;
    
    for(const auto& vertex : vertices) {
        minX = std::min(minX, vertex.first);
        maxX = std::max(maxX, vertex.first);
        minY = std::min(minY, vertex.second);
        maxY = std::max(maxY, vertex.second);
    }
    
    printf("邊界框：X[%d,%d], Y[%d,%d]\n", minX, maxX, minY, maxY);
    
    // 限制在網格範圍內
    minX = std::max(minX - 1, -coordRange);
    maxX = std::min(maxX + 1, coordRange);
    minY = std::max(minY - 1, -coordRange);
    maxY = std::min(maxY + 1, coordRange);
    
    // 計算多邊形的面積符號，用於確定頂點的順序
    int area = 0;
    for(size_t i = 0; i < vertices.size(); i++) {
        size_t j = (i + 1) % vertices.size();
        area += vertices[i].first * vertices[j].second - 
                vertices[j].first * vertices[i].second;
    }
    
    // 如果面積為負，說明頂點順序為順時針，需要反轉判斷條件
    bool clockwise = area < 0;
    printf("多邊形方向：%s\n", clockwise ? "順時針" : "逆時針");
    
    // 對邊界框中的每個點進行檢查
    for(int y = minY; y <= maxY; y++) {
        for(int x = minX; x <= maxX; x++) {
            bool inside = true;
            
            // 檢查點是否在所有邊的內側
            for(size_t i = 0; i < vertices.size() && inside; i++) {
                size_t j = (i + 1) % vertices.size();
                int x1 = vertices[i].first;
                int y1 = vertices[i].second;
                int x2 = vertices[j].first;
                int y2 = vertices[j].second;
                
                bool pointInside = isInside(x, y, x1, y1, x2, y2);
                if(clockwise) pointInside = !pointInside;
                
                if(!pointInside) {
                    inside = false;
                }
            }
            
            // 如果點在多邊形內部，檢查是否已經被填充過
            if(inside) {
                bool alreadyFilledByBoundary = false;
                for(const auto& cell : filledCells) { // 檢查是否已為邊界點
                    if(cell.x == x && cell.y == y) {
                        alreadyFilledByBoundary = true;
                        break;
                    }
                }
                
                // 如果沒有被填充過（即不是邊界點），則加入待填充列表
                if(!alreadyFilledByBoundary) {
                    // 使用 START_END_POINT 和 REGION_1 填充內部，顏色將是紅色
                    pointsToFill.push_back(Point(x, y, START_END_POINT, REGION_1));
                }
            }
        }
    }
    
    printf("準備好的填充點數量: %zu\n", pointsToFill.size());
    if (!pointsToFill.empty()) {
        isFillingAnimated = true;
        glutTimerFunc(FILL_ANIMATION_DELAY, animateFill, 0); // 啟動動畫
    } else {
        printf("沒有需要填充的點。\n");
        // points.clear(); // This is handled in mouse up after fillPolygon
    }
}

// 修改鼠标点击回调函数
void mouse(int button, int state, int x, int y) {
    if (isFillingAnimated && button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        printf("動畫填充進行中，請等待動畫完成後再操作。\n");
        return; // 動畫時鎖定操作
    }

    if(button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        int windowWidth = glutGet(GLUT_WINDOW_WIDTH);
        int windowHeight = glutGet(GLUT_WINDOW_HEIGHT);
        
        float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
        float margin = LINE_WIDTH/2;
        float totalWidth = TOTAL_WIDTH + 2 * margin;
        
        float glX = (2.0f * x / windowWidth - 1.0f) * (totalWidth / 2.0f) - margin;
        float glY = -(2.0f * y / windowHeight - 1.0f) * (totalWidth / 2.0f) - margin;
        
        int gridX = round(glX / gridSpacing);
        int gridY = round(glY / gridSpacing);
        
        if(gridX >= -coordRange && gridX <= coordRange && 
           gridY >= -coordRange && gridY <= coordRange) {
            
            // 如果是第一個點，清除之前的圖形和動畫狀態
            if (points.size() == 0) {
                filledCells.clear();
                // NEW: Clear animation states
                pointsToFill.clear();
                currentFillIndex = 0;
                if (isFillingAnimated) {
                    isFillingAnimated = false; // 停止任何可能正在運行的動畫
                    printf("先前的動畫已停止。\n");
                }
            }
            
            points.push_back(std::make_pair(gridX, gridY));
            
            if (points.size() > 1) {
                const std::pair<int, int>& prevPoint = points[points.size() - 2];
                midpoint_line_all_slopes(prevPoint.first, prevPoint.second, gridX, gridY);
                
                // 如果是第3個點，連回第一個點形成閉合四邊形
                if (points.size() == 3) {
                    const std::pair<int, int>& firstPoint = points[0];
                    printf("點擊的格子座標: (%d, %d)\n", gridX, gridY);
                    midpoint_line_all_slopes(gridX, gridY, firstPoint.first, firstPoint.second);
                    
                    // 等待下一次點擊來填充多邊形
                    printf("三角形已形成。請釋放鼠標左鍵以開始動畫填充。\n"); // New message
                } else {
                    printf("點擊的格子座標: (%d, %d)\n", gridX, gridY);
                }
            } else {
                filledCells.push_back(Point(gridX, gridY, START_END_POINT, determineRegion(gridX, gridY, gridX, gridY)));
                printf("點擊的格子座標: (%d, %d)\n", gridX, gridY);
            }
            
            glutPostRedisplay();
        }
    } else if(button == GLUT_LEFT_BUTTON && state == GLUT_UP && points.size() == 3) {
        // 在釋放左鍵時，如果已經有3個點，並且動畫未運行，則進行填充
        if (!isFillingAnimated) {
            fillPolygon(points); // 這將準備 pointsToFill 並啟動計時器
            points.clear();      // 清空點列表，準備下一次繪製
            glutPostRedisplay();
        }
    }
}

void RenderScene(void) {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    
    drawGrid();
    drawFilledCells();
    
    glutSwapBuffers();
}

void init() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // 黑色背景
}

void ChangeSize(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
    float margin = LINE_WIDTH/2; // 添加邊距以顯示最外層的線
    float halfWidth = TOTAL_WIDTH / 2.0f + margin;
    glOrtho(-halfWidth, halfWidth, -halfWidth, halfWidth, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(600, 600);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Grid System");

    // 創建右鍵選單
    int menu = glutCreateMenu(processMenu);
    glutAddMenuEntry("10 x 10", DIM_10);
    glutAddMenuEntry("13 x 13", DIM_13);
    glutAddMenuEntry("15 x 15", DIM_15);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    init();
    glutReshapeFunc(ChangeSize);
    glutDisplayFunc(RenderScene);
    glutMouseFunc(mouse);
    glutMainLoop();
    return 0;
} 