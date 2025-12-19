#include <stdio.h>
#include <stdlib.h>
#include <GL/freeglut.h>
#include <math.h>
#include <vector>
#include <map>        // NEW INCLUDE for std::map
#include <algorithm>  // NEW INCLUDE for std::sort, std::remove_if, std::min, std::max
#include <cmath>      // NEW INCLUDE for std::round

// 定義維度選項
#define DIM_10 123
#define DIM_13 124
#define DIM_15 125

// 存儲點的結構
struct Point {
    int x;
    int y;
    float r, g, b;      // NEW: Direct color storage
    bool hasDirectColor; // NEW: Flag to indicate if r,g,b should be used

    // Constructor for points with direct color (e.g., gradient-filled interior)
    Point(int _x, int _y, float _r, float _g, float _b)
        : x(_x), y(_y), r(_r), g(_g), b(_b), hasDirectColor(true) {}

    // Constructor for points without direct color (e.g., initial boundaries, now always grey)
    Point(int _x, int _y)
        : x(_x), y(_y), r(0.0f), g(0.0f), b(0.0f), hasDirectColor(false) {}
};

// NEW: Structure for Scanline Algorithm Edges
struct ScanlineEdge {
    int y_max;          // Maximum y-coordinate of the edge
    float x_intersect;  // x-coordinate of the intersection with the current scanline
    float inv_slope;    // Inverse slope (dx/dy)

    // Constructor
    ScanlineEdge(int ymax, float xintersect, float invslope)
        : y_max(ymax), x_intersect(xintersect), inv_slope(invslope) {}

    // For sorting in AET
    bool operator<(const ScanlineEdge& other) const {
        if (x_intersect != other.x_intersect) {
            return x_intersect < other.x_intersect;
        }
        // Optional: secondary sort key if x_intersects are equal, e.g., by inv_slope
        // This can help resolve ambiguities if multiple edges share an x_intersect.
        return inv_slope < other.inv_slope;
    }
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
int highlighted_scanline_y = -1;    // NEW: Y-coordinate of the currently highlighted scanline, init to invalid
bool g_isActivePolygonClosed = false; // NEW: Tracks if the current points form a closed polygon

// NEW: Globals for highlighting extreme cells of the current scanline
std::map<int, std::pair<int, int>> g_scanline_extremes_map;
int g_highlight_extreme_y = -1;
int g_highlight_extreme_min_x = 0;
int g_highlight_extreme_max_x = 0;
bool g_draw_extreme_highlights = false;

// NEW Animation function
void animateFill(int value) {
    if (!isFillingAnimated || currentFillIndex >= pointsToFill.size()) {
        isFillingAnimated = false;
        pointsToFill.clear(); 
        currentFillIndex = 0;
        highlighted_scanline_y = -coordRange -1; 
        g_draw_extreme_highlights = false; // ADDED: Clear highlight flag
        if (value != 1) { 
            printf("動畫完成或已停止。\n");
        }
        glutPostRedisplay();
        return;
    }

    if (!pointsToFill.empty() && currentFillIndex < pointsToFill.size()) {
        highlighted_scanline_y = pointsToFill[currentFillIndex].y;
        // NEW: Set up data for extreme cell highlighting
        if (g_scanline_extremes_map.count(highlighted_scanline_y)) {
            const auto& extremes = g_scanline_extremes_map.at(highlighted_scanline_y);
            g_highlight_extreme_y = highlighted_scanline_y;
            g_highlight_extreme_min_x = extremes.first;
            g_highlight_extreme_max_x = extremes.second;
            g_draw_extreme_highlights = true;
        } else {
            g_draw_extreme_highlights = false; // Should not happen if map is populated correctly
        }
    }

    filledCells.push_back(pointsToFill[currentFillIndex]);
    currentFillIndex++;
    
    glutPostRedisplay();
    
    if (currentFillIndex < pointsToFill.size() && isFillingAnimated) {
        glutTimerFunc(FILL_ANIMATION_DELAY, animateFill, 0);
    } else {
        isFillingAnimated = false;
        highlighted_scanline_y = -coordRange -1; 
        g_draw_extreme_highlights = false; // ADDED: Clear highlight flag
        printf("動畫填充完成！\n");
        pointsToFill.clear(); 
        currentFillIndex = 0;
        glutPostRedisplay(); 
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
        float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
        float xPos = static_cast<float>(point.x) * gridSpacing;
        float yPos = static_cast<float>(point.y) * gridSpacing;

        if (point.hasDirectColor) {
            glColor3f(point.r, point.g, point.b);
        } else {
            // This point is an initial boundary point.
            // Draw it as grey.
            glColor3f(0.5f, 0.5f, 0.5f); // Grey color for initial boundaries
        }
            
        glBegin(GL_QUADS);
        glVertex2f(xPos, yPos);
        glVertex2f(xPos + gridSpacing, yPos);
        glVertex2f(xPos + gridSpacing, yPos + gridSpacing);
        glVertex2f(xPos, yPos + gridSpacing);
        glEnd();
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
        highlighted_scanline_y = -coordRange -1; // NEW: Reset highlight
        // We could also try to explicitly cancel the timer if GLUT supports it,
        // but letting it expire once without rescheduling is usually sufficient.
        printf("動畫已因座標更改而停止。\n");
    }

    printf("座標系範圍已更改為: (-%d, %d)\n", coordRange, coordRange);
    glutPostRedisplay();
}

// 使用掃描線算法填充多邊形 (NEW IMPLEMENTATION)
void fillPolygon(const std::vector<std::pair<int, int>>& vertices) {
    if (vertices.size() < 3) {
        printf("多邊形頂點少於3個，無法填充。\n");
        return;
    }
    
    if (isFillingAnimated) {
        printf("動畫正在進行中，請稍候。\n");
        return;
    }

    pointsToFill.clear(); 
    currentFillIndex = 0; 

    printf("開始準備填充多邊形 (掃描線算法)\n");

    int global_y_min = vertices[0].second;
    int global_y_max = vertices[0].second;
    int global_x_min = vertices[0].first;
    int global_x_max = vertices[0].first;

    for (size_t i = 1; i < vertices.size(); ++i) {
        global_y_min = std::min(global_y_min, vertices[i].second);
        global_y_max = std::max(global_y_max, vertices[i].second);
        global_x_min = std::min(global_x_min, vertices[i].first);
        global_x_max = std::max(global_x_max, vertices[i].first);
    }
    
    if (global_y_min == global_y_max) { 
        printf("多邊形所有頂點在同一水平線上，無面積可填充。\n");
        return;
    }

    // Pre-calculate local y-max status for each vertex
    std::vector<bool> is_vertex_local_ymax(vertices.size());
    for (size_t v_idx = 0; v_idx < vertices.size(); ++v_idx) {
        const auto& current_v = vertices[v_idx];
        const auto& prev_v = vertices[(v_idx + vertices.size() - 1) % vertices.size()];
        const auto& next_v = vertices[(v_idx + 1) % vertices.size()];
        is_vertex_local_ymax[v_idx] = (current_v.second > prev_v.second && current_v.second > next_v.second);
    }

    std::map<int, std::vector<ScanlineEdge>> edgeTable;
    for (size_t i = 0; i < vertices.size(); ++i) {
        const auto& p1_vertex_pair = vertices[i];
        const auto& p2_vertex_pair = vertices[(i + 1) % vertices.size()];
        size_t p1_original_idx = i;
        size_t p2_original_idx = (i + 1) % vertices.size();

        int y1_coord = p1_vertex_pair.second;
        int x1_coord = p1_vertex_pair.first;
        int y2_coord = p2_vertex_pair.second;
        int x2_coord = p2_vertex_pair.first;

        if (y1_coord == y2_coord) continue; // 忽略水平邊

        int y_min_val = std::min(y1_coord, y2_coord);
        int y_max_val = std::max(y1_coord, y2_coord);
        float x_at_y_min_val;
        size_t upper_vertex_original_idx;

        if (y1_coord < y2_coord) { // p1 is lower, p2 is upper
            x_at_y_min_val = static_cast<float>(x1_coord);
            upper_vertex_original_idx = p2_original_idx;
        } else { // p2 is lower, p1 is upper
            x_at_y_min_val = static_cast<float>(x2_coord);
            upper_vertex_original_idx = p1_original_idx;
        }
        
        int final_edge_y_max = y_max_val;
        if (!is_vertex_local_ymax[upper_vertex_original_idx]) {
            final_edge_y_max = y_max_val - 1;
        }

        if (y_min_val <= final_edge_y_max) { // Ensure edge is still valid
            float inv_slope_val = (y2_coord - y1_coord == 0) ? 0.0f : static_cast<float>(x2_coord - x1_coord) / static_cast<float>(y2_coord - y1_coord);
            edgeTable[y_min_val].emplace_back(final_edge_y_max, x_at_y_min_val, inv_slope_val);
        }
    }

    std::vector<ScanlineEdge> activeEdgeTable;

    // 4. 掃描線循環: MODIFIED to go up to and include global_y_max
    for (int current_y = global_y_min; current_y <= global_y_max; ++current_y) {
        // a. 將 ET 中 current_y 對應的新邊移入 AET
        if (edgeTable.count(current_y)) {
            for (const auto& edge_to_add : edgeTable.at(current_y)) {
                activeEdgeTable.push_back(edge_to_add);
            }
        }

        // b. 從 AET 中移除 y_max == current_y 的邊 (these edges end *before* this scanline)
        // An edge from (y_min_edge) to (y_max_edge) is active for scanlines y_min_edge, ..., y_max_edge - 1.
        // So if edge.y_max == current_y, it's no longer active for scanline current_y.
        activeEdgeTable.erase(
            std::remove_if(activeEdgeTable.begin(), activeEdgeTable.end(),
                           [current_y](const ScanlineEdge& edge) {
                               // MODIFIED: Edge is removed if its y_max is strictly less than current_y
                               // This ensures edges contribute to the scanline at their y_max.
                               return edge.y_max < current_y; 
                           }),
            activeEdgeTable.end());


        // c. 排序 AET (根據 x_intersect)
        std::sort(activeEdgeTable.begin(), activeEdgeTable.end());

        // ========= TEMPORARY DEBUG PRINTING START =========
        // 您可以根據觀察到的現象，限定只在特定的 current_y 值或附近打印
        // if (current_y > Y_INTEREST_START && current_y < Y_INTEREST_END) { // 例如
        printf("[DEBUG] Scanline Y=%d, AET size=%zu\n", current_y, activeEdgeTable.size());
        for (size_t k = 0; k < activeEdgeTable.size(); ++k) {
            printf("  AET[%zu]: x_intersect=%.4f, y_max=%d, inv_slope=%.4f\n",
                   k, activeEdgeTable[k].x_intersect, activeEdgeTable[k].y_max, activeEdgeTable[k].inv_slope);
        }

        if (activeEdgeTable.size() >= 2) {
            printf("  Pairs for filling (raw x_intersect values):\n");
            for (size_t j_dbg = 0; (j_dbg + 1) < activeEdgeTable.size(); j_dbg += 2) {
                float xs_dbg = activeEdgeTable[j_dbg].x_intersect;
                float xe_dbg = activeEdgeTable[j_dbg + 1].x_intersect;
                int x_fill_s_dbg = static_cast<int>(std::round(xs_dbg));
                int x_fill_e_dbg = static_cast<int>(std::round(xe_dbg));
                printf("    Pair %zu: (%.4f, %.4f) -> rounded_indices [%d, %d]\n",
                       j_dbg/2, xs_dbg, xe_dbg, x_fill_s_dbg, x_fill_e_dbg);
            }
        }
        // ========= TEMPORARY DEBUG PRINTING END ===========

        // d. 填充像素對
        for (size_t j = 0; (j + 1) < activeEdgeTable.size(); j += 2) {
            float x_start_float = activeEdgeTable[j].x_intersect;
            float x_end_float = activeEdgeTable[j + 1].x_intersect;

            // Fill pixels for the current scanline current_y
            // Standard practice: fill from ceil(x_start) to floor(x_end-epsilon) or similar
            // For integer grids, often rounding is used carefully.
            // Let's fill from round(x_start_float) up to, and including, round(x_end_float)
            int x_fill_start_inclusive = static_cast<int>(std::round(x_start_float));
            int x_fill_end_inclusive   = static_cast<int>(std::round(x_end_float));

            // Define gradient colors
            const float color_x_start_r = 1.0f, color_x_start_g = 0.0f, color_x_start_b = 0.0f; // Red (left)
            const float color_x_end_r   = 0.0f, color_x_end_g   = 1.0f, color_x_end_b = 0.0f; // Green (right)
            const float color_y_start_r = 0.0f, color_y_start_g = 0.0f, color_y_start_b = 1.0f; // Blue (bottom)
            const float color_y_end_r   = 1.0f, color_y_end_g   = 1.0f, color_y_end_b = 0.0f; // Yellow (top)

            float delta_x_range = static_cast<float>(global_x_max - global_x_min);
            float delta_y_range = static_cast<float>(global_y_max - global_y_min);

            for (int x_pixel = x_fill_start_inclusive; x_pixel <= x_fill_end_inclusive; ++x_pixel) {
                // Ensure the loop doesn't run if start > end (can happen with rounding on very thin sections)
                if (x_fill_start_inclusive > x_fill_end_inclusive) break; 
                
                // Ensure point is within coordRange (optional, but good for safety)
                if (x_pixel >= -coordRange && x_pixel <= coordRange && 
                    current_y >= -coordRange && current_y <= coordRange) {
                    
                    // Calculate normalized coordinates for gradient
                    float norm_x = 0.0f;
                    if (delta_x_range != 0) {
                        norm_x = (static_cast<float>(x_pixel - global_x_min) / delta_x_range);
                    }
                    norm_x = std::max(0.0f, std::min(1.0f, norm_x)); // Clamp to [0,1]

                    float norm_y = 0.0f;
                    if (delta_y_range != 0) {
                        norm_y = (static_cast<float>(current_y - global_y_min) / delta_y_range);
                    }
                    norm_y = std::max(0.0f, std::min(1.0f, norm_y)); // Clamp to [0,1]

                    // Interpolate X-gradient color
                    float r_x = color_x_start_r * (1.0f - norm_x) + color_x_end_r * norm_x;
                    float g_x = color_x_start_g * (1.0f - norm_x) + color_x_end_g * norm_x;
                    float b_x = color_x_start_b * (1.0f - norm_x) + color_x_end_b * norm_x;

                    // Interpolate Y-gradient color
                    float r_y = color_y_start_r * (1.0f - norm_y) + color_y_end_r * norm_y;
                    float g_y = color_y_start_g * (1.0f - norm_y) + color_y_end_g * norm_y;
                    float b_y = color_y_start_b * (1.0f - norm_y) + color_y_end_b * norm_y;

                    // Combine gradients (averaging)
                    float final_r = std::max(0.0f, std::min(1.0f, (r_x + r_y) / 2.0f));
                    float final_g = std::max(0.0f, std::min(1.0f, (g_x + g_y) / 2.0f));
                    float final_b = std::max(0.0f, std::min(1.0f, (b_x + b_y) / 2.0f));

                    pointsToFill.push_back(Point(x_pixel, current_y, final_r, final_g, final_b)); 
                }
            }
        }

        // e. 更新 AET 中所有邊的 x_intersect (for the next scanline: current_y + 1)
        for (auto& edge : activeEdgeTable) {
            edge.x_intersect += edge.inv_slope;
        }
    }
    
    printf("準備好的填充點數量 (掃描線): %zu\n", pointsToFill.size());

    // NEW: Populate g_scanline_extremes_map
    g_scanline_extremes_map.clear();
    if (!pointsToFill.empty()) {
        for (const auto& pt : pointsToFill) {
            if (g_scanline_extremes_map.find(pt.y) == g_scanline_extremes_map.end()) {
                g_scanline_extremes_map[pt.y] = {pt.x, pt.x};
            } else {
                g_scanline_extremes_map[pt.y].first = std::min(g_scanline_extremes_map[pt.y].first, pt.x);
                g_scanline_extremes_map[pt.y].second = std::max(g_scanline_extremes_map[pt.y].second, pt.x);
            }
        }
    }

    if (!pointsToFill.empty()) {
        isFillingAnimated = true;
        glutTimerFunc(FILL_ANIMATION_DELAY, animateFill, 0); // 啟動動畫
    } else {
        printf("沒有需要填充的點 (掃描線)。\n");
        // points.clear(); // This is handled in mouse up after fillPolygon attempts to fill
    }
}

// 中點畫線算法 (Reinstated)
void midpoint_line_all_slopes(int x0_orig, int y0_orig, int x1_orig, int y1_orig) {
    int x0 = x0_orig, y0 = y0_orig, x1 = x1_orig, y1 = y1_orig;
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    
    int current_iter_x = x0; // Tracks current point for iteration in the dominant axis system
    int current_iter_y = y0; // Tracks current point for iteration in the dominant axis system

    bool steep = dy > dx;
    int dominant_axis_endpoint;

    if (steep) {
        std::swap(current_iter_x, current_iter_y);
        std::swap(dx, dy); // dx is now major axis delta
        std::swap(sx, sy); // sx is step for major axis (original y), sy for minor (original x)
        dominant_axis_endpoint = y1; // Loop along original y-axis
    } else {
        dominant_axis_endpoint = x1; // Loop along original x-axis
    }

    int d = 2 * dy - dx; // dy is minor axis delta, dx is major axis delta
    int delE = 2 * dy;
    int delNE = 2 * (dy - dx);

    // Add initial point using original coordinates
    filledCells.push_back(Point(x0_orig, y0_orig)); 

    // Loop until the current iterating x (dominant axis) reaches its endpoint
    // Note: loop dx times (number of segments). Total points = dx + 1.
    // The first point is added before loop, loop adds dx more points.
    for (int i = 0; i < dx; ++i) { // Iterate dx times (dx is the length of the major axis projection)
        if (d <= 0) {
            d += delE;
            current_iter_x += sx; // Step in dominant axis
        } else {
            d += delNE;
            current_iter_x += sx; // Step in dominant axis
            current_iter_y += sy; // Step in minor axis
        }

        if (steep) {
            // current_iter_y is original x, current_iter_x is original y
            filledCells.push_back(Point(current_iter_y, current_iter_x)); 
        } else {
            // current_iter_x is original x, current_iter_y is original y
            filledCells.push_back(Point(current_iter_x, current_iter_y)); 
        }
    }
}

// 修改鼠标点击回调函数
void mouse(int button, int state, int x, int y) {
    if (isFillingAnimated && button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        printf("動畫填充進行中，請等待動畫完成後再操作。\n");
        return; // 動畫時鎖定操作
    }

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        // NEW: If previous polygon was closed, next click starts a new one.
        if (g_isActivePolygonClosed) {
            printf("先前多邊形已閉合。開始新的多邊形。\n");
            points.clear();
            filledCells.clear(); // Clear old polygon's fill and thick border
            g_isActivePolygonClosed = false;

            // Stop and clear any ongoing/pending animation
            if (isFillingAnimated) {
                isFillingAnimated = false; 
            }
            pointsToFill.clear();
            currentFillIndex = 0;
            highlighted_scanline_y = -coordRange - 1; 
            // glutPostRedisplay(); // Will be called later anyway
        }

        int windowWidth = glutGet(GLUT_WINDOW_WIDTH);
        int windowHeight = glutGet(GLUT_WINDOW_HEIGHT);
        
        float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
        float actualHalfWidth = TOTAL_WIDTH / 2.0f + (LINE_WIDTH / 2.0f);

        float glX = (static_cast<float>(x) / windowWidth * 2.0f - 1.0f) * actualHalfWidth;
        float glY = -(static_cast<float>(y) / windowHeight * 2.0f - 1.0f) * actualHalfWidth;
        
        // MODIFIED: Use floor to get cell index. Cell (cx,cy) spans [cx*gs, (cx+1)*gs] and [cy*gs, (cy+1)*gs]
        int cellX = static_cast<int>(std::floor(glX / gridSpacing));
        int cellY = static_cast<int>(std::floor(glY / gridSpacing));
        
        // Range check for cell indices: from -coordRange to coordRange
        // Example: if coordRange = 10, lines at -10*gs,...,0,...,11*gs. Cells are indexed -10 to 10.
        // Cell -10 from -10*gs to -9*gs. Cell 10 from 10*gs to 11*gs.
        if(cellX >= -coordRange && cellX <= coordRange && 
           cellY >= -coordRange && cellY <= coordRange) {
            
            if (points.empty()) { 
                g_isActivePolygonClosed = false; 
                points.push_back({cellX, cellY});
                printf("第一個頂點 (格子索引): (%d, %d)\n", cellX, cellY);

            } else { 
                const auto& firstPoint = points[0];
                const auto& prevPoint = points.back();

                if (cellX == firstPoint.first && cellY == firstPoint.second) { 
                    if (points.size() >= 3) { 
                        g_isActivePolygonClosed = true;
                        printf("多邊形已閉合 (%zu 頂點)。準備開始動畫填充。\n", points.size());
                        
                        fillPolygon(points); // This will prepare pointsToFill for animation
                                           // filledCells will be populated by animateFill with gradient colors
                    } else { 
                        g_isActivePolygonClosed = true; 
                        printf("多邊形已點擊起始點關閉，但頂點數 (%zu) 少於3，無法填充面積。\n", points.size());
                    }
                } else { 
                    if (cellX == prevPoint.first && cellY == prevPoint.second) {
                        printf("新頂點與前一個頂點相同，已忽略。\n");
                    } else {
                        g_isActivePolygonClosed = false; 
                        points.push_back({cellX, cellY});
                        printf("已添加頂點 (格子索引): (%d, %d)\n", cellX, cellY);
                    }
                }
            }
            glutPostRedisplay();
        }
    } else if (button == GLUT_LEFT_BUTTON && state == GLUT_UP) {
    }
}

// NEW Function to draw the scanline highlight
void drawScanlineHighlight() {
    if (!isFillingAnimated || highlighted_scanline_y < -coordRange || highlighted_scanline_y > coordRange) {
        return; // Not animating or highlighted_scanline_y is invalid
    }

    float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
    // Y position for the highlight line, centered in the cell row
    float y_center_of_cell_row = static_cast<float>(highlighted_scanline_y) * gridSpacing + gridSpacing * 0.5f;

    // Grid's horizontal extent matching drawGrid
    float x_start_grid = -static_cast<float>(coordRange) * gridSpacing;
    float x_end_grid = (static_cast<float>(coordRange + 1)) * gridSpacing;

    glColor3f(1.0f, 1.0f, 1.0f); // White color for highlight
    glLineWidth(2.0f);          // Make it a bit thicker

    glBegin(GL_LINES);
    glVertex2f(x_start_grid, y_center_of_cell_row);
    glVertex2f(x_end_grid, y_center_of_cell_row);
    glEnd();

    glLineWidth(LINE_WIDTH); // Reset line width to default
}

// NEW Function to draw polygon outline being formed
void drawPolygonOutline() {
    if (points.empty()) return;

    float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
    glColor3f(0.5f, 0.5f, 0.5f); // Grey color for outline

    // Draw points themselves to mark vertices
    glPointSize(5.0f); 
    glBegin(GL_POINTS);
    for (const auto& p : points) {
        // MODIFIED: Draw at cell center: (index + 0.5) * spacing
        float xPos = (static_cast<float>(p.first) + 0.5f) * gridSpacing;
        float yPos = (static_cast<float>(p.second) + 0.5f) * gridSpacing;
        glVertex2f(xPos, yPos);
    }
    glEnd();

    // Draw lines connecting points
    if (points.size() >= 2) {
        glLineWidth(LINE_WIDTH); 
        if (g_isActivePolygonClosed) { 
            glBegin(GL_LINE_LOOP);
        } else {
            glBegin(GL_LINE_STRIP);
        }
        for (const auto& p : points) {
            // MODIFIED: Draw at cell center: (index + 0.5) * spacing
            float xPos = (static_cast<float>(p.first) + 0.5f) * gridSpacing;
            float yPos = (static_cast<float>(p.second) + 0.5f) * gridSpacing;
            glVertex2f(xPos, yPos);
        }
        glEnd();
    }
}

// NEW Function to draw extreme cell highlights for the current animated scanline
void drawExtremeCellHighlights() {
    if (!g_draw_extreme_highlights || !isFillingAnimated) {
        return;
    }

    float gridSpacing = TOTAL_WIDTH / (coordRange * 2 + 1);
    glColor3f(1.0f, 0.843f, 0.0f); // Gold color

    // Draw min_x cell
    float xPosMin = (static_cast<float>(g_highlight_extreme_min_x) + 0.5f) * gridSpacing;
    float yPos = (static_cast<float>(g_highlight_extreme_y) + 0.5f) * gridSpacing;
    
    // Adjust to draw the quad, not just its center. Cell is from (index*gs) to ((index+1)*gs)
    float actualXMin = static_cast<float>(g_highlight_extreme_min_x) * gridSpacing;
    float actualY = static_cast<float>(g_highlight_extreme_y) * gridSpacing;

    glBegin(GL_QUADS);
    glVertex2f(actualXMin, actualY);
    glVertex2f(actualXMin + gridSpacing, actualY);
    glVertex2f(actualXMin + gridSpacing, actualY + gridSpacing);
    glVertex2f(actualXMin, actualY + gridSpacing);
    glEnd();

    // Draw max_x cell if different from min_x cell
    if (g_highlight_extreme_min_x != g_highlight_extreme_max_x) {
        float actualXMax = static_cast<float>(g_highlight_extreme_max_x) * gridSpacing;
        glBegin(GL_QUADS);
        glVertex2f(actualXMax, actualY);
        glVertex2f(actualXMax + gridSpacing, actualY);
        glVertex2f(actualXMax + gridSpacing, actualY + gridSpacing);
        glVertex2f(actualXMax, actualY + gridSpacing);
        glEnd();
    }
}

void RenderScene(void) {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    
    drawGrid();
    drawPolygonOutline(); 
    drawFilledCells();
    drawScanlineHighlight(); 
    drawExtremeCellHighlights(); // NEW: Call to draw gold highlights
    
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