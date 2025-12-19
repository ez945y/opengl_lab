#include <stdio.h>
#include <stdlib.h>
#include <GL/freeglut.h>
#include <math.h>
#include <string.h>
#include <float.h>

#ifndef M_PI // Define M_PI if not defined (e.g., on Windows with MSVC)
#define M_PI 3.14159265358979323846
#endif

// NEW: Help text reflecting new controls
const char* helpText = "Model Rotate: WASDQE | Model Translate: IJKLUO | Camera Pan: FHTGRY | Camera Look: Arrow Keys | Zoom: +/- | Reset: B | Files: NP | Quit: ESC";

// --- NEW: Simple Vector Math ---
typedef struct {
    float x, y, z;
} Vector3;

Vector3 vec3_subtract(Vector3 a, Vector3 b) {
    return (Vector3){a.x - b.x, a.y - b.y, a.z - b.z};
}

Vector3 vec3_add(Vector3 a, Vector3 b) {
    return (Vector3){a.x + b.x, a.y + b.y, a.z + b.z};
}

Vector3 vec3_scale(Vector3 v, float s) {
    return (Vector3){v.x * s, v.y * s, v.z * s};
}

float vec3_magnitude(Vector3 v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

Vector3 vec3_normalize(Vector3 v) {
    float mag = vec3_magnitude(v);
    if (mag > 0.00001f) {
        return vec3_scale(v, 1.0f / mag);
    }
    return (Vector3){0, 0, 0}; // Return zero vector if magnitude is too small
}

Vector3 vec3_cross(Vector3 a, Vector3 b) {
    return (Vector3){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}
// --- End Vector Math ---


// Structure to hold model data
typedef struct {
    float* vertices;
    float* normals; // Note: Normals are not loaded/used in this version, calculated per-face in rendering
    int* faces;
    int numVertices;
    int numFaces;
    float minX, maxX, minY, maxY, minZ, maxZ;  // Bounding box
} Model;

// Global variables
Model model;
float rotateX = 0.0f;
float rotateY = 0.0f;
float rotateZ = 0.0f;
float translateX = 0.0f;
float translateY = 0.0f;
float translateZ = 0.0f;
float scaleX = 1.0f;
float scaleY = 1.0f;
float scaleZ = 1.0f;

// Camera position and look-at point
Vector3 cameraPos = {0.0f, 0.0f, 10.0f}; // Use Vector3
Vector3 lookAtPos = {0.0f, 0.0f, 0.0f}; // Use Vector3
Vector3 worldUp = {0.0f, 1.0f, 0.0f};   // World Up direction

// REMOVED: cameraDistance, cameraTheta, cameraPhi

float axisLength = 10.0f; // Global variable for axis length

// Render and color mode options
enum RenderMode { POINT, LINE, FACE } renderMode = FACE;
enum ColorMode { SINGLE, RANDOM } colorMode = SINGLE;

// Default color
float singleColor[3] = {0.7f, 0.7f, 0.7f}; // Gray

// Available OBJ files (Fallback if no command line arg)
const char* objFiles[] = {
    "teddy.obj",
    "gourd.obj",
    "octahedron.obj",
    "teapot.obj",
    // "dragon.obj", // Example large file
};
int currentObjFile = 0; // Index for the fallback list
const int numObjFiles = sizeof(objFiles) / sizeof(objFiles[0]);

// Menu IDs
int mainMenuId, renderModeMenuId, colorModeMenuId, fileMenuId;

// REMOVED: updateCameraPosition() function

// Function to calculate the bounding box of the model
void calculateBoundingBox() {
    if (model.numVertices == 0) {
        model.minX = model.maxX = model.minY = model.maxY = model.minZ = model.maxZ = 0.0f;
        return;
    }
    model.minX = model.minY = model.minZ = FLT_MAX;
    model.maxX = model.maxY = model.maxZ = -FLT_MAX;
    for (int i = 0; i < model.numVertices; i++) {
        float x = model.vertices[i*3];
        float y = model.vertices[i*3+1];
        float z = model.vertices[i*3+2];
        if (x < model.minX) model.minX = x;
        if (x > model.maxX) model.maxX = x;
        if (y < model.minY) model.minY = y;
        if (y > model.maxY) model.maxY = y;
        if (z < model.minZ) model.minZ = z;
        if (z > model.maxZ) model.maxZ = z;
    }
     printf("Bounding Box: X[%.2f, %.2f] Y[%.2f, %.2f] Z[%.2f, %.2f]\n",
           model.minX, model.maxX, model.minY, model.maxY, model.minZ, model.maxZ);
}

// Function to adjust the model to fit within view and reset camera
void adjustModelToScreen() {
    calculateBoundingBox();
    // Calculate model dimensions and center
    float modelWidth = model.maxX - model.minX;
    float modelHeight = model.maxY - model.minY;
    float modelDepth = model.maxZ - model.minZ;
    float centerX = (model.minX + model.maxX) / 2.0f;
    float centerY = (model.minY + model.maxY) / 2.0f;
    float centerZ = (model.minZ + model.maxZ) / 2.0f;

    // Center the model by adjusting translation
    translateX = -centerX;
    translateY = -centerY;
    translateZ = -centerZ;

    // Find the maximum dimension of the model
    float maxDimension = fmaxf(modelWidth, fmaxf(modelHeight, modelDepth));
    if (maxDimension <= 0) maxDimension = 1.0f; // Prevent division by zero/issues

    // Calculate initial camera distance based on vertical field of view (45 degrees)
    float fovYRadians = 45.0f * M_PI / 180.0f;
    float targetPercentage = 0.8f; // Aim for model to take up ~80% of vertical view height
    float initialDistance = (maxDimension / 2.0f) / tanf(fovYRadians / 2.0f);
    initialDistance /= targetPercentage; // Pull back further

    // Ensure a minimum reasonable distance
    if (initialDistance < maxDimension * 0.5f) {
         initialDistance = maxDimension * 0.5f;
    }
    if (initialDistance < 0.1f) {
         initialDistance = 0.1f;
    }

    // Reset camera position and look-at point
    lookAtPos = (Vector3){0.0f, 0.0f, 0.0f}; // Look at the (now centered) model origin
    cameraPos = (Vector3){0.0f, 0.0f, initialDistance}; // Place camera on Z-axis

    // Reset scaling and rotation
    scaleX = scaleY = scaleZ = 1.0f;
    rotateX = rotateY = rotateZ = 0.0f;

    // Adjust axis length based on model size
    axisLength = maxDimension * 0.6f;
    if (axisLength < 1.0f) axisLength = 1.0f;

    printf("Adjusted: Center(%.2f, %.2f, %.2f), MaxDim=%.2f, InitCamDist=%.2f, AxisLen=%.2f\n",
           centerX, centerY, centerZ, maxDimension, initialDistance, axisLength);

    // No need to call updateCameraPosition() anymore
}

// Function to free model memory
void freeModel() {
    if (model.vertices) free(model.vertices);
    if (model.faces) free(model.faces);
    // if (model.normals) free(model.normals); // If allocated
    model.vertices = NULL;
    model.faces = NULL;
    // model.normals = NULL;
    model.numVertices = 0;
    model.numFaces = 0;
    model.minX = model.maxX = model.minY = model.maxY = model.minZ = model.maxZ = 0.0f;
}

// Function to parse OBJ file (mostly unchanged, but calls adjustModelToScreen)
int loadOBJ(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file: %s\n", filename);
        return 0;
    }
    printf("Loading OBJ file: %s...\n", filename);
    freeModel(); // Clear previous model data

    char line[256];
    int numVerts = 0, numFcs = 0, lineNum = 0;
    // Pass 1: Count vertices and faces
    while (fgets(line, sizeof(line), file)) {
        lineNum++;
        if (strncmp(line, "v ", 2) == 0) numVerts++;
        else if (strncmp(line, "f ", 2) == 0) numFcs++;
    }
    printf("Pass 1: Found %d vertices and %d faces.\n", numVerts, numFcs);

    if (numVerts == 0 || numFcs == 0) {
         fprintf(stderr, "Warning: No vertices or faces found in %s.\n", filename);
         fclose(file);
         model.numVertices = 0; model.numFaces = 0;
         adjustModelToScreen(); // Reset view even if empty
         return 1; // Handled, though empty
    }

    // Allocate memory
    model.vertices = (float*)malloc(numVerts * 3 * sizeof(float));
    model.faces = (int*)malloc(numFcs * 3 * sizeof(int));
    model.numVertices = numVerts;
    model.numFaces = numFcs;
    if (!model.vertices || !model.faces) {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        fclose(file); freeModel(); return 0;
    }

    // Pass 2: Read data
    rewind(file);
    int vIndex = 0, fIndex = 0;
    lineNum = 0;
    while (fgets(line, sizeof(line), file)) {
        lineNum++;
        if (strncmp(line, "v ", 2) == 0) {
            if (sscanf(line, "v %f %f %f", &model.vertices[vIndex*3], &model.vertices[vIndex*3+1], &model.vertices[vIndex*3+2]) == 3) {
                vIndex++;
            } else { fprintf(stderr, "Warning: Malformed vertex data line %d: %s", lineNum, line); }
        } else if (strncmp(line, "f ", 2) == 0) {
            int v1, v2, v3, vt1, vt2, vt3, vn1, vn2, vn3;
            int matched = sscanf(line, "f %d/%d/%d %d/%d/%d %d/%d/%d", &v1, &vt1, &vn1, &v2, &vt2, &vn2, &v3, &vt3, &vn3);
            if (matched == 9) { /* v/vt/vn */ }
            else {
                matched = sscanf(line, "f %d//%d %d//%d %d//%d", &v1, &vn1, &v2, &vn2, &v3, &vn3);
                if (matched == 6) { /* v//vn */ }
                else {
                    matched = sscanf(line, "f %d/%d %d/%d %d/%d", &v1, &vt1, &v2, &vt2, &v3, &vt3);
                    if (matched == 6) { /* v/vt */ }
                    else {
                        matched = sscanf(line, "f %d %d %d", &v1, &v2, &v3);
                        if (matched == 3) { /* v */ }
                        else {
                            fprintf(stderr, "Warning: Unsupported face format line %d: %s", lineNum, line);
                            continue; // Skip this face format
                        }
                    }
                }
            }
            // Store valid face indices (OBJ is 1-based, C is 0-based)
            if (v1 > 0 && v1 <= numVerts && v2 > 0 && v2 <= numVerts && v3 > 0 && v3 <= numVerts) {
                 model.faces[fIndex*3]   = v1 - 1;
                 model.faces[fIndex*3+1] = v2 - 1;
                 model.faces[fIndex*3+2] = v3 - 1;
                 fIndex++;
            } else {
                 fprintf(stderr, "Warning: Invalid vertex index in face line %d: %s", lineNum, line);
            }

        }
    }
    fclose(file);

    // Adjust actual face count if faces were skipped
    if (fIndex < model.numFaces) {
        printf("Warning: Parsed %d faces, expected %d. Some lines might have been skipped or invalid.\n", fIndex, model.numFaces);
        model.numFaces = fIndex;
        // Optional: realloc faces array
    }

    printf("Loaded model: %s with %d vertices and %d faces\n", filename, model.numVertices, model.numFaces);
    adjustModelToScreen(); // Adjust view AFTER successful load
    return 1;
}

// Function to draw axes (using the dynamic axisLength)
void drawAxes() {
    glPushAttrib(GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2.0);
    glBegin(GL_LINES);
    // X axis (red)
    glColor3f(1.0, 0.0, 0.0); glVertex3f(-axisLength, 0.0, 0.0); glVertex3f(axisLength, 0.0, 0.0);
    // Y axis (green)
    glColor3f(0.0, 1.0, 0.0); glVertex3f(0.0, -axisLength, 0.0); glVertex3f(0.0, axisLength, 0.0);
    // Z axis (blue)
    glColor3f(0.0, 0.0, 1.0); glVertex3f(0.0, 0.0, -axisLength); glVertex3f(0.0, 0.0, axisLength);
    glEnd();
    glPopAttrib();
    glLineWidth(1.0);
}

// Function to render the model according to render mode (mostly unchanged)
void renderModel() {
    if (model.numVertices == 0 || model.numFaces == 0) return;

    switch (renderMode) {
        case POINT:
            glPointSize(2.0f); glBegin(GL_POINTS);
            for (int i = 0; i < model.numVertices; i++) {
                if (colorMode == RANDOM) glColor3f(((i*17)%255)/255.f, ((i*31)%255)/255.f, ((i*43)%255)/255.f);
                else glColor3fv(singleColor);
                glVertex3fv(&model.vertices[i*3]);
            }
            glEnd(); glPointSize(1.0f);
            break;
        case LINE:
             glLineWidth(1.0f); glBegin(GL_LINES);
             for (int i = 0; i < model.numFaces; i++) {
                 int idx1 = model.faces[i*3], idx2 = model.faces[i*3+1], idx3 = model.faces[i*3+2];
                 if (idx1<0 || idx1>=model.numVertices || idx2<0 || idx2>=model.numVertices || idx3<0 || idx3>=model.numVertices) continue;
                 if (colorMode == RANDOM) glColor3f(((i*17)%255)/255.f, ((i*31)%255)/255.f, ((i*43)%255)/255.f);
                 else glColor3fv(singleColor);
                 glVertex3fv(&model.vertices[idx1*3]); glVertex3fv(&model.vertices[idx2*3]);
                 glVertex3fv(&model.vertices[idx2*3]); glVertex3fv(&model.vertices[idx3*3]);
                 glVertex3fv(&model.vertices[idx3*3]); glVertex3fv(&model.vertices[idx1*3]);
             }
             glEnd();
            break;
        case FACE:
            glEnable(GL_LIGHTING); glBegin(GL_TRIANGLES);
            for (int i = 0; i < model.numFaces; i++) {
                int idx1 = model.faces[i*3], idx2 = model.faces[i*3+1], idx3 = model.faces[i*3+2];
                 if (idx1<0 || idx1>=model.numVertices || idx2<0 || idx2>=model.numVertices || idx3<0 || idx3>=model.numVertices) continue;

                float* v1 = &model.vertices[idx1*3]; float* v2 = &model.vertices[idx2*3]; float* v3 = &model.vertices[idx3*3];
                // Calculate flat face normal
                Vector3 edge1 = {v2[0]-v1[0], v2[1]-v1[1], v2[2]-v1[2]};
                Vector3 edge2 = {v3[0]-v1[0], v3[1]-v1[1], v3[2]-v1[2]};
                Vector3 normalV = vec3_cross(edge1, edge2);
                normalV = vec3_normalize(normalV);
                glNormal3f(normalV.x, normalV.y, normalV.z);

                if (colorMode == RANDOM) glColor3f(((i*17)%255)/255.f, ((i*31)%255)/255.f, ((i*43)%255)/255.f);
                else glColor3fv(singleColor);

                glVertex3fv(v1); glVertex3fv(v2); glVertex3fv(v3);
            }
            glEnd();
            break;
    }
}

// NEW: Function to handle special keys (like arrow keys)
void specialKeys(int key, int x, int y) {
    float const LOOK_SPEED = 0.05f * axisLength; // Speed for changing look-at point

    // Calculate camera orientation vectors
    Vector3 forward = vec3_normalize(vec3_subtract(lookAtPos, cameraPos));
    Vector3 right = vec3_normalize(vec3_cross(forward, worldUp));
    // Recalculate 'up' based on actual forward and right to avoid issues when looking straight up/down
    Vector3 up = vec3_normalize(vec3_cross(right, forward));

    switch (key) {
        case GLUT_KEY_UP:    lookAtPos = vec3_add(lookAtPos, vec3_scale(up, LOOK_SPEED)); break;
        case GLUT_KEY_DOWN:  lookAtPos = vec3_add(lookAtPos, vec3_scale(up, -LOOK_SPEED)); break;
        case GLUT_KEY_LEFT:  lookAtPos = vec3_add(lookAtPos, vec3_scale(right, -LOOK_SPEED)); break;
        case GLUT_KEY_RIGHT: lookAtPos = vec3_add(lookAtPos, vec3_scale(right, LOOK_SPEED)); break;
        default: return; // Don't redisplay if key wasn't handled
    }
    glutPostRedisplay();
}

// Function to handle keyboard input (MODIFIED for new camera controls)
void keyboard(unsigned char key, int x, int y) {
    float const MODEL_ROTATE_SPEED = 3.0f;
    float const MODEL_TRANSLATE_SPEED = 0.05f * axisLength;
    float currentCamToLookDist = vec3_magnitude(vec3_subtract(lookAtPos, cameraPos)); // Distance for speed scaling
    float const PAN_SPEED = fmaxf(0.1f, 0.03f * currentCamToLookDist); // Pan faster when further away
    float const ZOOM_SPEED = fmaxf(0.1f, 0.1f * currentCamToLookDist); // Zoom faster when further away


    // Calculate camera orientation vectors (needed for panning)
    Vector3 forward = vec3_normalize(vec3_subtract(lookAtPos, cameraPos));
    Vector3 right = vec3_normalize(vec3_cross(forward, worldUp));
    Vector3 up = vec3_normalize(vec3_cross(right, forward)); // Use actual up

    int redisplay = 1; // Flag to check if redraw is needed

    switch (key) {
        // Model Rotation
        case 'w': rotateX += MODEL_ROTATE_SPEED; break;
        case 's': rotateX -= MODEL_ROTATE_SPEED; break;
        case 'a': rotateY += MODEL_ROTATE_SPEED; break;
        case 'd': rotateY -= MODEL_ROTATE_SPEED; break;
        case 'q': rotateZ += MODEL_ROTATE_SPEED; break;
        case 'e': rotateZ -= MODEL_ROTATE_SPEED; break;

        // Model Translation
        case 'j': translateX -= MODEL_TRANSLATE_SPEED; break;
        case 'l': translateX += MODEL_TRANSLATE_SPEED; break;
        case 'i': translateY += MODEL_TRANSLATE_SPEED; break;
        case 'k': translateY -= MODEL_TRANSLATE_SPEED; break;
        case 'u': translateZ += MODEL_TRANSLATE_SPEED; break;
        case 'o': translateZ -= MODEL_TRANSLATE_SPEED; break;

        // Camera Panning (Moves Camera + LookAt together)
        case 'f': // Pan Left
            cameraPos = vec3_add(cameraPos, vec3_scale(right, -PAN_SPEED));
            lookAtPos = vec3_add(lookAtPos, vec3_scale(right, -PAN_SPEED));
            break;
        case 'h': // Pan Right
            cameraPos = vec3_add(cameraPos, vec3_scale(right, PAN_SPEED));
            lookAtPos = vec3_add(lookAtPos, vec3_scale(right, PAN_SPEED));
            break;
        case 't': // Pan Up
            cameraPos = vec3_add(cameraPos, vec3_scale(up, PAN_SPEED));
            lookAtPos = vec3_add(lookAtPos, vec3_scale(up, PAN_SPEED));
            break;
        case 'g': // Pan Down
            cameraPos = vec3_add(cameraPos, vec3_scale(up, -PAN_SPEED));
            lookAtPos = vec3_add(lookAtPos, vec3_scale(up, -PAN_SPEED));
            break;
        case 'r': // Pan Forward (Dolly in)
             cameraPos = vec3_add(cameraPos, vec3_scale(forward, PAN_SPEED));
             lookAtPos = vec3_add(lookAtPos, vec3_scale(forward, PAN_SPEED));
            break;
        case 'y': // Pan Backward (Dolly out)
             cameraPos = vec3_add(cameraPos, vec3_scale(forward, -PAN_SPEED));
             lookAtPos = vec3_add(lookAtPos, vec3_scale(forward, -PAN_SPEED));
            break;

        // Camera Zoom (Moves Camera only, along forward vector)
        case '+': // Zoom In
        case '=': // Also handle '=' which is often shift+'+'
             cameraPos = vec3_add(cameraPos, vec3_scale(forward, ZOOM_SPEED));
             // Prevent zooming past the look-at point
             if (vec3_magnitude(vec3_subtract(lookAtPos, cameraPos)) < 0.1f) {
                 // Move slightly back if too close
                 cameraPos = vec3_add(lookAtPos, vec3_scale(forward, -0.1f));
             }
            break;
        case '-': // Zoom Out
             cameraPos = vec3_add(cameraPos, vec3_scale(forward, -ZOOM_SPEED));
            break;


        // Reset view
        case 'b':
            adjustModelToScreen();
            break;

        // Render/Color Modes
        case '1': renderMode = POINT; break;
        case '2': renderMode = LINE; break;
        case '3': renderMode = FACE; break;
        case '4': colorMode = SINGLE; break;
        case '5': colorMode = RANDOM; break;

        // File Cycling (Uses fallback list)
        case 'n':
            currentObjFile = (currentObjFile + 1) % numObjFiles;
            loadOBJ(objFiles[currentObjFile]); // adjustModel called inside
            break;
        case 'p':
            currentObjFile = (currentObjFile - 1 + numObjFiles) % numObjFiles;
            loadOBJ(objFiles[currentObjFile]); // adjustModel called inside
            break;

         case 27: // ESC key
             freeModel(); // Clean up memory
             exit(0);
             break;

        default:
            redisplay = 0; // No change, don't redraw
            break;
    }

    // REMOVED: Call to updateCameraPosition()

    if (redisplay) {
        glutPostRedisplay(); // Request redraw
    }
}

// Menu callback functions (mostly unchanged)
void renderModeMenu(int value) { if (value >= POINT && value <= FACE) renderMode = (RenderMode)value; glutPostRedisplay(); }
void colorModeMenu(int value) { if (value >= SINGLE && value <= RANDOM) colorMode = (ColorMode)value; glutPostRedisplay(); }
void fileMenu(int value) {
    if (value >= 0 && value < numObjFiles) {
        currentObjFile = value;
        loadOBJ(objFiles[currentObjFile]); // Calls adjustModelToScreen
        glutPostRedisplay();
        // Ideally, rebuild menu here to update '*' - see original code's rebuildFileMenu (complex with GLUT)
    }
}
void mainMenu(int value) {
    if (value == 0) { // Quit
        freeModel(); exit(0);
    } else if (value == 'b') { // Reset View (if added to menu)
        adjustModelToScreen(); glutPostRedisplay();
    }
}

// Function to create menus (mostly unchanged, file menu shows fallback list)
void createMenus() {
    renderModeMenuId = glutCreateMenu(renderModeMenu);
    glutAddMenuEntry("Point (1)", POINT); glutAddMenuEntry("Line (2)", LINE); glutAddMenuEntry("Face (3)", FACE);
    colorModeMenuId = glutCreateMenu(colorModeMenu);
    glutAddMenuEntry("Single Color (4)", SINGLE); glutAddMenuEntry("Random Colors (5)", RANDOM);
    fileMenuId = glutCreateMenu(fileMenu);
    for (int i = 0; i < numObjFiles; i++) {
        char menuEntry[100];
        snprintf(menuEntry, sizeof(menuEntry), "%s (%c)", objFiles[i], (i == currentObjFile ? '*' : ' '));
        glutAddMenuEntry(menuEntry, i);
    }
    mainMenuId = glutCreateMenu(mainMenu);
    glutAddSubMenu("Render Mode", renderModeMenuId);
    glutAddSubMenu("Color Mode", colorModeMenuId);
    glutAddSubMenu("Select OBJ File (Fallback)", fileMenuId); // Indicate these are fallbacks
    //glutAddMenuEntry("Reset View (B)", 'b'); // Assign unique ID if adding here, e.g., 1
    glutAddMenuEntry("Quit (ESC)", 0);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}


// Display function (MODIFIED for new camera setup and near/far planes)
void renderScene(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    int winW = glutGet(GLUT_WINDOW_WIDTH);
    int winH = glutGet(GLUT_WINDOW_HEIGHT);
    if (winW == 0 || winH == 0) return;
    float aspect = (float)winW / (float)winH;

    // --- MODIFICATION: Robust near/far plane calculation based on current view ---
    float modelWidth = model.maxX - model.minX;
    float modelHeight = model.maxY - model.minY;
    float modelDepth = model.maxZ - model.minZ;
    float maxDimension = fmaxf(modelWidth, fmaxf(modelHeight, modelDepth));
    if (maxDimension <= 0) maxDimension = 1.0f;

    // Calculate distance from camera to look-at point
    float camToLookAtDist = vec3_magnitude(vec3_subtract(lookAtPos, cameraPos));
    if (camToLookAtDist < 0.01f) camToLookAtDist = 0.01f; // Avoid issues if they coincide

    // Set near and far planes based on current distance and model size centered at lookAt
    // Adjust the 0.6 factor as needed, it determines how much space is around the model's max dimension
    float nearPlane = camToLookAtDist - maxDimension * 0.7f; // Pull near plane back slightly less than distance - half_size
    if (nearPlane < 0.01f * camToLookAtDist) nearPlane = 0.01f * camToLookAtDist; // Ensure near is positive and not too close
    if (nearPlane < 0.01f) nearPlane = 0.01f; // Absolute minimum near plane

    float farPlane = camToLookAtDist + maxDimension * 1.0f; // Ensure far plane encompasses model + some space beyond

    // Sanity check: Ensure near < far
    if (nearPlane >= farPlane) {
        nearPlane = camToLookAtDist * 0.1f;
        if (nearPlane < 0.01f) nearPlane = 0.01f;
        farPlane = nearPlane + maxDimension * 2.0f; // Ensure far is well beyond near + model size
    }
    // --- END MODIFICATION ---

    gluPerspective(45.0, aspect, nearPlane, farPlane); // 45 deg vertical FOV

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Set camera position and orientation using vectors
    gluLookAt(cameraPos.x, cameraPos.y, cameraPos.z, // Camera position
              lookAtPos.x, lookAtPos.y, lookAtPos.z, // Look at point
              worldUp.x, worldUp.y, worldUp.z);     // Up vector

    // Setup lighting (e.g., headlight)
    float lightPosition[] = {0.0f, 0.0f, 0.0f, 1.0f}; // At camera origin in eye space
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);

    // Draw coordinate axes
    drawAxes();

    // Apply transformations FOR THE MODEL
    glPushMatrix(); // Save camera view matrix
    glTranslatef(translateX, translateY, translateZ);
    glRotatef(rotateX, 1.0f, 0.0f, 0.0f);
    glRotatef(rotateY, 0.0f, 1.0f, 0.0f);
    glRotatef(rotateZ, 0.0f, 0.0f, 1.0f);
    glScalef(scaleX, scaleY, scaleZ);

    renderModel(); // Render the transformed model

    glPopMatrix(); // Restore camera view matrix

    // --- Draw Status Text (Overlay) ---
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    glOrtho(0, winW, 0, winH, -1, 1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glPushAttrib(GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING);

    glColor3f(1.0f, 1.0f, 1.0f);
    glRasterPos2i(10, 10); // Bottom-left

    // Updated status text
    char statusText[256];
    const char* renderModeStr = renderMode == POINT ? "Point(1)" : (renderMode == LINE ? "Line(2)" : "Face(3)");
    const char* colorModeStr = colorMode == SINGLE ? "Single(4)" : "Random(5)";
    // Get current filename (might be from command line or fallback list)
    const char* currentFile = (currentObjFile >= 0 && currentObjFile < numObjFiles) ? objFiles[currentObjFile] : "Custom"; // Need better way if loaded from argv
    // For simplicity, just show the index if cycling, or "?" if loaded from command line initially.
    // A more robust solution would store the initially loaded filename globally.
    snprintf(statusText, sizeof(statusText), "File: %s (%d/%d) | Render: %s | Color: %s | CamDist: %.1f",
             (currentObjFile >= 0 && currentObjFile < numObjFiles) ? objFiles[currentObjFile] : "CmdLine",
             (currentObjFile >= 0) ? currentObjFile+1: 0, numObjFiles, // Show index if using list
             renderModeStr, colorModeStr, camToLookAtDist); // Show current distance

    for (const char* c = statusText; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);

    // Display help text (updated)
    glRasterPos2i(10, 30);
    for (const char* c = helpText; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);

    glPopAttrib(); // Restore depth/lighting
    glPopMatrix(); // Restore modelview matrix
    glMatrixMode(GL_PROJECTION); glPopMatrix(); // Restore projection matrix
    glMatrixMode(GL_MODELVIEW); // Ensure modelview is current
    // --- End Status Text ---

    glutSwapBuffers();
}

// Window resize function (unchanged)
void changeSize(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    // Projection matrix is handled dynamically in renderScene
    glutPostRedisplay();
    printf("Window resized to %d x %d\n", w, h);
}

// Initialization function (MODIFIED to select initial file)
void init(const char* initialFilename) {
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
    float lightAmbient[] = {0.2f, 0.2f, 0.2f, 1.0f};
    float lightDiffuse[] = {0.8f, 0.8f, 0.8f, 1.0f};
    float lightSpecular[] = {0.5f, 0.5f, 0.5f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
    // Position set in renderScene

    glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    float matSpecular[] = {0.3f, 0.3f, 0.3f, 1.0f};
    float matShininess[] = {32.0f};
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpecular);
    glMaterialfv(GL_FRONT, GL_SHININESS, matShininess);
    glShadeModel(GL_SMOOTH); // Use smooth shading if vertex normals available

    // Load the initial OBJ file (from command line or default)
    if (!loadOBJ(initialFilename)) {
         fprintf(stderr, "Error loading initial model '%s'. Exiting.\n", initialFilename);
         // Maybe try fallback? For now, exit.
         exit(1);
    }
     // Check if the loaded file is in the default list and update index
     currentObjFile = -1; // Assume not in list initially
     for(int i=0; i < numObjFiles; ++i) {
         if (strcmp(initialFilename, objFiles[i]) == 0) {
             currentObjFile = i;
             break;
         }
     }
    // adjustModelToScreen is called within loadOBJ
}

// Main function (MODIFIED for command line argument)
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1000, 800);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Advanced OBJ Viewer (Pan/Look Controls)");

    // --- NEW: Handle Command Line Argument ---
    const char* initialFileToLoad = NULL;
    if (argc > 1) {
        initialFileToLoad = argv[1];
        printf("Attempting to load model from command line: %s\n", initialFileToLoad);
    } else {
        initialFileToLoad = objFiles[0]; // Default fallback
        printf("No command line argument provided. Loading default: %s\n", initialFileToLoad);
    }
    // --- End Command Line Handling ---

    // Initialize OpenGL state and load initial model
    init(initialFileToLoad);

    // Register callback functions
    glutDisplayFunc(renderScene);
    glutReshapeFunc(changeSize);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys); // NEW: Register special key handler
    // Optional: glutMouseFunc, glutMotionFunc

    // Create right-click menus
    createMenus();

    printf("Initialization complete. Starting GLUT main loop.\n");
    printf("----------------------------------------------\n");
    printf("%s\n", "Controls:");
    printf("%s\n", helpText); // Print updated help text
    printf("----------------------------------------------\n");

    glutMainLoop(); // Start event loop

    // Cleanup (usually not reached)
    freeModel();
    return 0;
}