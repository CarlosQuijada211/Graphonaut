
/*
Graphonaut: OpenGL based graphing calculator.

Sections: 
    Imports
    Structures
    Global Variables
    Initiate Functions
    OpenGl Setup (window, glfw, glad, shaders)
    Setup Text Rendering
    Calculate Function 
    Calculate Axis and Grid
    Setup VBOs, VAOs, EBOs for function,axis and grid
    GameLoop
        Inputs, window, shader's matrices
        Draw grid, axis, function, and numbers
        Handle Text input
    Window and Input Functions
    Draw and Calculate Functions
    Helper Functions
*/

// ----------------------------------------------------------------------------------------------------------------------------------------------------------------
// IMPORTS

    // General
#include <iostream>
#include <string>
#include <sstream>
#include <vector>

    // OpenGl
#include <glad/glad.h>
#include <GLFW\glfw3.h>

    // GLM (for matrix handling)
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

    // Custom classes
#include <camera.h>
#include <shader.h>

    // Math
#include "exprtk.hpp"
#include <limits>
#include <cmath>

    // Text rendering
#include <ft2build.h>
#include FT_FREETYPE_H

// ----------------------------------------------------------------------------------------------------------------------------------------------------------------
// STRUCTURES

    // Structure for text rendering
struct Character {
    unsigned int TextureID; // ID handle of the glyph texture
    glm::ivec2 Size; // Size of glyph
    glm::ivec2 Bearing; // Offset from baseline to left/top of glyph
    unsigned int Advance; // Offset to advance to next glyph
};
std::map<char, Character> Characters;

    // Structure for handling grid vertices and indices
struct Grid {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
};

// ----------------------------------------------------------------------------------------------------------------------------------------------------------------
// GLOBAL VARIABLES

    // Text rendering (graph numbers)
unsigned int Text_VAO, Text_VBO;
float number_span = 1.0f;
float font_size = 0;

    // Camera variables
Camera2D camera2D;
float lastX = 800.0f / 2.0f;
float lastY = 800.0f / 2.0f;
bool firstMouse = true;
float deltaTime = 0.0f;
float lastFrame = 0.0f;

    // Graphing variables
const float scale = 40.0f;

    // User input
std::string Equation_0 = "";
std::string Calc_equation_0 = "";

std::string Equation_1 = "";
std::string Calc_equation_1 = "";

std::string Equation_2 = "";
std::string Calc_equation_2 = "";

int change_0 = 0;
int change_1 = 0;
int change_2 = 0;

int Active = -1;

// ----------------------------------------------------------------------------------------------------------------------------------------------------------------
// INITIATE FUNCTIONS

    // Window / Input
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void cursor_position_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void charCallback(GLFWwindow* window, unsigned int codepoint);
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

    // Draw / Calculate
void RenderText(Shader& s, std::string text, float x, float y, float scale, glm::vec3 color);
void drawNumbers(Shader textShader);
Grid calculate_grid(float scale);
std::vector<float> calculateFunction(std::string expr_str, float scale, int color);

    // Helper Functions
std::string trimFloat(float value);
float nearestMultiple(float x, float z);

// ----------------------------------------------------------------------------------------------------------------------------------------------------------------
// OPENGL SETUP

int main()
{
    // Ask for expression
    std::string expr_str_0 = "101";
    std::string prev_str_0 = "none";

    std::string expr_str_1 = "101";
    std::string prev_str_1 = "none";

    std::string expr_str_2 = "101";
    std::string prev_str_2 = "none";

    // Set up window
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1400, 800, "Graphonaut", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetCharCallback(window, charCallback);
    glfwSetKeyCallback(window, keyCallback);

    // Initialize our Shader Program
	Shader ourShader("shader.vs", "shader.fs");
    Shader textShader("text.vs", "text.fs");
    Shader boxShader("box.vs", "box.fs");

    // ----------------------------------------------------------------------------------------------------------------------------------------------------------------
    // SETUP TEXT RENDERING

        // Initialize Freetype
    FT_Library ft;
    if (FT_Init_FreeType(&ft))
        std::cout << "ERROR::FREETYPE: Could not init FreeType Library" <<
        std::endl;
    FT_Face face;
    if (FT_New_Face(ft, "fonts/ARIAL.ttf", 0, &face))
        std::cout << "ERROR::FREETYPE: Failed to load font" << std::endl;

    FT_Set_Pixel_Sizes(face, 0, 64);

    if (FT_Load_Char(face, 'X', FT_LOAD_RENDER))
        std::cout << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;

        // Load first 128 ASCII Characters 
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // no byte-alignment restriction
    for (unsigned char c = 0; c < 128; c++)
    {
        // load character glyph
        if (FT_Load_Char(face, c, FT_LOAD_RENDER))
        {
            std::cout << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;
            continue;
        }
        // generate texture
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RED,
            face->glyph->bitmap.width,
            face->glyph->bitmap.rows,
            0,
            GL_RED,
            GL_UNSIGNED_BYTE,
            face->glyph->bitmap.buffer
        );
        // set texture options
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // now store character for later use
        Character character = {
        texture,
        glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
        glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
        static_cast<unsigned int>(face->glyph->advance.x)
        };
        Characters.insert(std::pair<char, Character>(c, character));
    }

    FT_Done_Face(face);
    FT_Done_FreeType(ft);

        // Set up VAO and VBO
    glGenVertexArrays(1, &Text_VAO);
    glGenBuffers(1, &Text_VBO);
    glBindVertexArray(Text_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, Text_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    // ----------------------------------------------------------------------------------------------------------------------------------------------------------------
    std::vector<float>vertices_0 = calculateFunction(expr_str_0, scale, 0);

    std::vector<float>vertices_1 = calculateFunction(expr_str_1, scale, 2);

    std::vector<float>vertices_2 = calculateFunction(expr_str_1, scale, 1);

    // ----------------------------------------------------------------------------------------------------------------------------------------------------------------
    // CALCULATE AXIS AND GRID

    // Axis vertices
    std::vector<float> axis = {
        -4000.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        4000.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 4000.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, -4000.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
    };

    // Call function to calculate grid values (vertices and indices)
    Grid grid = calculate_grid(scale);

    // Calculate Text Box
    std::vector<float> box = {
        // x, y
       120.0f, 690.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // bottom-left
       570.0f,690.0f, 0.0f, 0.0f, 0.0f, 0.0f,    // bottom-right
       570.0f, 730.0f, 0.0f, 0.0f, 0.0f, 0.0f,    // top-right
       120.0f, 730.0f, 0.0f, 0.0f, 0.0f, 0.0f    // top-left
    };

    // ----------------------------------------------------------------------------------------------------------------------------------------------------------------
    // SETUP VBOs, VAOs, EBOs FOR FUNCTION, AXIS AND GRID

    unsigned int Function_VBO_0, Function_VAO_0, Function_VBO_1, Function_VAO_1, Function_VBO_2, Function_VAO_2;
    unsigned int Axis_VBO, Axis_VAO, Grid_VBO, Grid_VAO, Grid_EBO, Box_VBO, Box_VAO;

    glGenVertexArrays(1, &Function_VAO_0);
    glGenVertexArrays(1, &Function_VAO_1);
    glGenVertexArrays(1, &Function_VAO_2);
    glGenVertexArrays(1, &Axis_VAO);
    glGenVertexArrays(1, &Grid_VAO);
    glGenVertexArrays(1, &Box_VAO);
    glGenBuffers(1, &Function_VBO_0);
    glGenBuffers(1, &Function_VBO_1);
    glGenBuffers(1, &Function_VBO_2);
    glGenBuffers(1, &Axis_VBO);
    glGenBuffers(1, &Grid_VBO);
    glGenBuffers(1, &Grid_EBO);
    glGenBuffers(1, &Box_VBO);

        // -------------------- GRAPH VAO --------------------

        //------ Function 0
    glBindVertexArray(Function_VAO_0);

    // Curve VBO
    glBindBuffer(GL_ARRAY_BUFFER, Function_VBO_0);
    glBufferData(GL_ARRAY_BUFFER, vertices_0.size() * sizeof(float), vertices_0.data(), GL_DYNAMIC_DRAW);

        // Vertices
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

        // Colors
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

        //------ Function 1
    glBindVertexArray(Function_VAO_1);

    // Curve VBO
    glBindBuffer(GL_ARRAY_BUFFER, Function_VBO_1);
    glBufferData(GL_ARRAY_BUFFER, vertices_1.size() * sizeof(float), vertices_1.data(), GL_DYNAMIC_DRAW);

    // Vertices
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Colors
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    //------ Function 2
    glBindVertexArray(Function_VAO_2);

    // Curve VBO
    glBindBuffer(GL_ARRAY_BUFFER, Function_VBO_2);
    glBufferData(GL_ARRAY_BUFFER, vertices_1.size() * sizeof(float), vertices_2.data(), GL_DYNAMIC_DRAW);

    // Vertices
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Colors
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

        // -------------------- AXIS VAO --------------------
    glBindVertexArray(Axis_VAO);

    // Axis VBO
    glBindBuffer(GL_ARRAY_BUFFER, Axis_VBO);
    glBufferData(GL_ARRAY_BUFFER, axis.size() * sizeof(float), axis.data(), GL_DYNAMIC_DRAW);

        // Vertices
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

        // Colors
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

        // ----------------- GRID VAO -----------------------
    glBindVertexArray(Grid_VAO);

    // Grid VBO
    glBindBuffer(GL_ARRAY_BUFFER, Grid_VBO);
    glBufferData(GL_ARRAY_BUFFER, grid.vertices.size() * sizeof(float), grid.vertices.data(), GL_DYNAMIC_DRAW);

    // Grid EBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Grid_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, grid.indices.size() * sizeof(unsigned int), grid.indices.data(), GL_DYNAMIC_DRAW);

        // Vertices
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

        // Colors
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // ----------------- TEXT BOX -----------------------
    
    glBindVertexArray(Box_VAO);

    // Box VBO
    glBindBuffer(GL_ARRAY_BUFFER, Box_VBO);
    glBufferData(GL_ARRAY_BUFFER, box.size() * sizeof(float), box.data(), GL_DYNAMIC_DRAW);

    // Vertices
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // ----------------------------------------------------------------------------------------------------------------------------------------------------------------
    // GAMELOOP

    while (!glfwWindowShouldClose(window))
    {
        // ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
        // Inputs, window, shader's matrices

        glViewport(0, 0, 800, 800);

        // Inputs
        processInput(window);

        // Rendering
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Movement
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Coordinate systems
            // Model Matrix
        glm::mat4 model = glm::mat4(1.0f);

        // View Matrix
        glm::mat4 view = camera2D.GetView();

        // Projection Matrix
        glm::mat4 projection = camera2D.GetProjection(800, 800);

        // Setup Shader
        ourShader.use();

        // Pass matrices to shaders
        int modelLoc = glGetUniformLocation(ourShader.ID, "model");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

        int viewLoc = glGetUniformLocation(ourShader.ID, "view");
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

        int projectionLoc = glGetUniformLocation(ourShader.ID, "projection");
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

        // ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
        // Draw grid, axis, function, and numbers

        // Draw Grid
        grid = calculate_grid(scale); // Dynamically generate grid vertices 

        glBindBuffer(GL_ARRAY_BUFFER, Grid_VBO);
        glBufferData(GL_ARRAY_BUFFER, (GLsizei)grid.vertices.size() * sizeof(float), grid.vertices.data(), GL_DYNAMIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Grid_EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizei)grid.indices.size() * sizeof(unsigned int), grid.indices.data(), GL_DYNAMIC_DRAW);

        glLineWidth(1.0f);
        glBindVertexArray(Grid_VAO);
        glDrawElements(GL_LINES, (GLsizei)grid.indices.size(), GL_UNSIGNED_INT, 0);

        // Draw Axis
        glLineWidth(2.0f);
        glBindVertexArray(Axis_VAO);
        glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)axis.size() / 6);

        // Draw Function

        if (change_0 == 1)
        {

            Calc_equation_0 = Equation_0;

            if (Equation_0.empty())
                Calc_equation_0 = "101";

            vertices_0 = calculateFunction(Calc_equation_0, scale, 0);
            if (!vertices_0.empty())
            {
                glBindBuffer(GL_ARRAY_BUFFER, Function_VBO_0);
                glBufferData(GL_ARRAY_BUFFER, (GLsizei)vertices_0.size() * sizeof(float), vertices_0.data(), GL_DYNAMIC_DRAW);
            }
            change_0 = 0;
        }

        glLineWidth(1.0f);
        glBindVertexArray(Function_VAO_0);
        glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)vertices_0.size() / 6);

        if (change_1 == 1)
        {

            Calc_equation_1 = Equation_1;

            if (Equation_1.empty())
                Calc_equation_1 = "101";

            vertices_1 = calculateFunction(Calc_equation_1, scale, 2);
            if (!vertices_1.empty())
            {
                glBindBuffer(GL_ARRAY_BUFFER, Function_VBO_1);
                glBufferData(GL_ARRAY_BUFFER, (GLsizei)vertices_1.size() * sizeof(float), vertices_1.data(), GL_DYNAMIC_DRAW);
            }
            change_1 = 0;
        }

        glLineWidth(1.0f);
        glBindVertexArray(Function_VAO_1);
        glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)vertices_1.size() / 6);

        if (change_2 == 1)
        {

            Calc_equation_2 = Equation_2;

            if (Equation_2.empty())
                Calc_equation_2 = "101";

            vertices_2 = calculateFunction(Calc_equation_2, scale, 1);
            if (!vertices_2.empty())
            {
                glBindBuffer(GL_ARRAY_BUFFER, Function_VBO_2);
                glBufferData(GL_ARRAY_BUFFER, (GLsizei)vertices_2.size() * sizeof(float), vertices_2.data(), GL_DYNAMIC_DRAW);
            }
            change_2 = 0;
        }

        glLineWidth(1.0f);
        glBindVertexArray(Function_VAO_2);
        glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)vertices_2.size() / 6);

        // Draw Text
        textShader.use();
        textShader.setMat4("view", view);
        textShader.setMat4("projection", projection);

        drawNumbers(textShader);


        // ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
        // Handle Text Input

        // Set viewport for the UI text area (right side of the screen)
        glViewport(800, 0, 600, 800);

        // Activate text shader and set orthographic projection for 2D text
        textShader.use();
        glm::mat4 textProj = glm::ortho(0.0f, 600.0f, 0.0f, 800.0f);
        textShader.setMat4("projection", textProj);

        // Cache previous equation (used to detect edits)
        std::string prev_equation_0 = Equation_0;
        std::string prev_equation_1 = Equation_1;
        std::string prev_equation_2 = Equation_2;

        // Process keyboard / mouse input
        glfwPollEvents();

        // Detect if the equation string changed this frame
        if (prev_equation_0 != Equation_0)
            change_0 = 1;   // Equation modified → re-evaluate
        else
            change_0 = 0;   // No change this frame

        if (prev_equation_1 != Equation_1)
            change_1 = 1;   // Equation modified → re-evaluate
        else
            change_1 = 0;   // No change this frame

        if (prev_equation_2 != Equation_2)
            change_2 = 1;   // Equation modified → re-evaluate
        else
            change_2 = 0;   // No change this frame

        // Current time (for blinking cursor)
        double t = glfwGetTime();

        // ===================== Function 0 =====================

        float x = 30.0f;
        float y = 700.0f;
        font_size = 0.5f;

        // Draw "f(x)" in RED
        RenderText(textShader, "f(x)", x, y, font_size, glm::vec3(1.0f, 0.0f, 0.0f));
        x += 50.0f;

        // Draw " = " in BLACK
        RenderText(textShader, " = ", x, y, font_size, glm::vec3(0.0f));
        x += 45.0f;

        // Build equation + cursor (BLACK)
        std::string equationStr = Equation_0;
        if (fmod(t, 1.0) < 0.5 && Active == 0)
            equationStr.push_back('|');

        // Draw equation text (BLACK)
        RenderText(textShader, equationStr, x, y, font_size, glm::vec3(0.0f));


        // ===================== Function 1 =====================

        x = 30.0f;
        y = 600.0f;

        // Draw "g(x)" in BLUE
        RenderText(textShader, "g(x)", x, y, font_size, glm::vec3(0.0f, 0.0f, 1.0f));
        x += 50.0f;

        // Draw " = " in BLACK
        RenderText(textShader, " = ", x, y, font_size, glm::vec3(0.0f));
        x += 45.0f;

        // Build equation + cursor (BLACK)
        equationStr = Equation_1;
        if (fmod(t, 1.0) < 0.5 && Active == 1)
            equationStr.push_back('|');

        // Draw equation text (BLACK)
        RenderText(textShader, equationStr, x, y, font_size, glm::vec3(0.0f));

        // ===================== Function 1 =====================

        x = 30.0f;
        y = 500.0f;

        // Draw "g(x)" in BLUE
        RenderText(textShader, "h(x)", x, y, font_size, glm::vec3(0.0f, 0.7f, 0.0f));
        x += 50.0f;

        // Draw " = " in BLACK
        RenderText(textShader, " = ", x, y, font_size, glm::vec3(0.0f));
        x += 45.0f;

        // Build equation + cursor (BLACK)
        equationStr = Equation_2;
        if (fmod(t, 1.0) < 0.5 && Active == 2)
            equationStr.push_back('|');

        // Draw equation text (BLACK)
        RenderText(textShader, equationStr, x, y, font_size, glm::vec3(0.0f));


        // Switch to the box shader for UI box rendering
        boxShader.use();

        // Set orthographic projection for UI shapes (same space as text)
        glm::mat4 uiProjection = glm::ortho(0.0f, 600.0f, 0.0f, 800.0f);
        ourShader.setMat4("projection", uiProjection);
        ourShader.setMat4("view", glm::mat4(1.0f));
        ourShader.setMat4("model", glm::mat4(1.0f));

        if (Active == 0)
            boxShader.setVec3("uColor", 1.0f, 0.0f, 0.0f);
        else
            boxShader.setVec3("uColor", 0.0f, 0.0f, 0.0f);

        // Draw the input box outline
        glBindVertexArray(Box_VAO);
        glDrawArrays(GL_LINE_LOOP, 0, 4);

        // Second box (100px below)
        model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -100.0f, 0.0f));
        boxShader.setMat4("model", model);

        if (Active == 1)
            boxShader.setVec3("uColor", 0.0f, 0.0f, 1.0f);
        else
            boxShader.setVec3("uColor", 0.0f, 0.0f, 0.0f);

        glDrawArrays(GL_LINE_LOOP, 0, 4);

        // Third box (200px below)
        model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -200.0f, 0.0f));
        boxShader.setMat4("model", model);

        if (Active == 2)
            boxShader.setVec3("uColor", 0.0f, 0.7f, 0.0f);
        else
            boxShader.setVec3("uColor", 0.0f, 0.0f, 0.0f);

        glDrawArrays(GL_LINE_LOOP, 0, 4);

        // End loop → display rendered frame
        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}


// ----------------------------------------------------------------------------------------------------------------------------------------------------------------
// WINDOW AND INPUT FUNCTIONS

    // Adjusts the OpenGL viewport when the window is resized.
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

    // Handles keyboard input
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

    // Starts or ends camera dragging based on left mouse button press/release.
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    double x, y;
    glfwGetCursorPos(window, &x, &y);

    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        if (action == GLFW_PRESS)
        {
            camera2D.StartDrag((float)x, (float)y);

            if ((x > 910 && x < 1370) && (y > 70 && y < 110))
                Active = 0;

            else if ((x > 910 && x < 1370) && (y > 170 && y < 210))
                Active = 1;

            else if ((x > 910 && x < 1370) && (y > 270 && y < 310))
                Active = 2;

            else
                Active = -1;

            std::cout << Active << std::endl;
        }
            

        if (action == GLFW_RELEASE)
            camera2D.EndDrag();
    }
}

    // Updates camera position while dragging the mouse.
void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    camera2D.Drag((float)xpos, (float)ypos, 800.0, 800.0);
}

    // Zooms the camera in or out using the scroll wheel.
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera2D.Zoom((float)yoffset, 800.0, 800.0);
}

void charCallback(GLFWwindow* window, unsigned int codepoint)
{
    // Only handle standard ASCII range
    if (codepoint > 255)
        return;

    if (Active == -1)
        return;

    char c = static_cast<char>(codepoint);

    // --- Digits ---
    if (c >= '0' && c <= '9')
    {
        if (Active == 0)
        {
            Equation_0.push_back(c);
            return;
        }
        else if (Active == 1)
        {
            Equation_1.push_back(c);
            return;
        }
        else if (Active == 2)
        {
            Equation_2.push_back(c);
            return;
        }
    }

    // --- Letters (A–Z, a–z) ---
    if ((c >= 'a' && c <= 'z') ||
        (c >= 'A' && c <= 'Z'))
    {
        if (Active == 0)
        {
            Equation_0.push_back(c);
            return;
        }
        else if (Active == 1)
        {
            Equation_1.push_back(c);
            return;
        }
        else if (Active == 2)
        {
            Equation_2.push_back(c);
            return;
        }
    }

    // --- Math symbols + space ---
    const std::string allowed = "+-*/().^%x ";
    if (allowed.find(c) != std::string::npos)
    {
        if (Active == 0)
        {
            Equation_0.push_back(c);
            return;
        }
        else if (Active == 1)
        {
            Equation_1.push_back(c);
            return;
        }
        else if (Active == 2)
        {
            Equation_2.push_back(c);
            return;
        }
    }
}



void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_BACKSPACE && (action == GLFW_PRESS || action == GLFW_REPEAT))
    {
        if (Active == 0) {
            if (!Equation_0.empty())
                Equation_0.pop_back();
        }
        else if (Active == 1) {
            if (!Equation_1.empty())
                Equation_1.pop_back();
        }
        else if (Active == 2) {
            if (!Equation_2.empty())
                Equation_2.pop_back();
        }
    }
}


// ----------------------------------------------------------------------------------------------------------------------------------------------------------------
// CALCULATE AND DRAW FUNCTIONS

    // Renders a text string at a given screen position using the loaded font glyphs.
void RenderText(Shader& s, std::string text, float x, float y, float scale,
    glm::vec3 color)
{
    // activate corresponding render state
    s.use();
    glUniform3f(glGetUniformLocation(s.ID, "textColor"),
        color.x, color.y, color.z);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(Text_VAO);

    // iterate through all characters in the string
    std::string::const_iterator c;
    for (c = text.begin(); c != text.end(); c++)
    {
        Character ch = Characters[*c];

        // calculate glyph quad position and size
        float xpos = x + ch.Bearing.x * scale;
        float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;
        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;

        // update VBO with the quad for this character
        float vertices[6][4] = {
        { xpos, ypos + h, 0.0f, 0.0f },
        { xpos, ypos, 0.0f, 1.0f },
        { xpos + w, ypos, 1.0f, 1.0f },
        { xpos, ypos + h, 0.0f, 0.0f },
        { xpos + w, ypos, 1.0f, 1.0f },
        { xpos + w, ypos + h, 1.0f, 0.0f }
        };

        // bind glyph texture
        glBindTexture(GL_TEXTURE_2D, ch.TextureID);

        // upload vertex data for this glyph
        glBindBuffer(GL_ARRAY_BUFFER, Text_VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // draw the character quad
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // move to next character based on glyph advance (in pixels)
        x += (ch.Advance >> 6) * scale;
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

// Draws numeric labels along the grid axes based on zoom level and camera position.
void drawNumbers(Shader textShader)
{
    float zoom = camera2D.GetZoom();

    // List of possible numeric spacings. The code will pick one depending on zoom.
    float scales[] = { 0.5f, 1.0f, 2.0f, 5.0f, 10.0f };
    int count = sizeof(scales) / sizeof(*scales);

    // Fallback spacing if zoom is larger than the highest entry.
    number_span = scales[count - 1];

    // Select the smallest spacing that is still >= the current zoom level.
    for (int i = 0; i < count; i++)
    {
        if (zoom < scales[i])
        {
            number_span = scales[i];
            break;
        }
    }

    // Scale the font in proportion to zoom level.
    font_size = (zoom);
    font_size = font_size / 4; // Adjust to higher text resolution

    float numbers_range_x[2], numbers_range_y[2], reach;

    // Determine how far from the camera center to draw labels (in grid units).
    reach = (zoom * 10);

    // Compute the first and last X-axis numbers to draw (aligned to nearest multiples).
    numbers_range_x[0] = nearestMultiple((camera2D.position.x / 40.0f) - reach, number_span);
    numbers_range_x[1] = nearestMultiple((camera2D.position.x / 40.0f) + reach, number_span);

    // Compute the Y-axis range similarly (note: screen Y is inverted).
    numbers_range_y[0] = nearestMultiple((-camera2D.position.y / 40.0f) - reach, number_span);
    numbers_range_y[1] = nearestMultiple((-camera2D.position.y / 40.0f) + reach, number_span);

    // Determine where to place numbers when the corresponding axis is off-screen.
    // perp_axis_x → Y position for X-axis numbers
    // perp_axis_y → X position for Y-axis numbers
    float perp_axis_x, perp_axis_y;

    // If X-axis is above or below screen, adjust placement accordingly.
    if (camera2D.position.y > 380.0f * zoom)
    {
        perp_axis_x = -camera2D.position.y + (350.0f * zoom) + 5.0f;
    }
    else if (camera2D.position.y < -380.0f * zoom)
    {
        perp_axis_x = -camera2D.position.y - (390.0f * zoom) + 5.0f;
    }
    else {
        // X-axis visible → draw numbers on the x axis
        perp_axis_x = 5.0f;
    }

    // Same logic for Y-axis (left or right off-screen).
    if (camera2D.position.x > 380.0f * zoom)
    {
        perp_axis_y = camera2D.position.x - (390.0f * zoom) + 5.0f;
    }
    else if (camera2D.position.x < -380.0f * zoom)
    {
        perp_axis_y = camera2D.position.x + 350.0f * zoom + 5.0f;
    }
    else {
        // Y-axis visible → draw numbers on the y axis
        perp_axis_y = 5.0f;
    }

    // --------------------------------------
    // Draw numerical labels for the X-axis
    // --------------------------------------
    for (float i = numbers_range_x[0]; i <= numbers_range_x[1]; i += number_span)
    {
        std::string text = trimFloat(i);
        if (i == 0)
            continue; // Skip zero since it's drawn separately at the origin.

        // For integer spacing, center text more precisely.
        if (number_span >= 1.0) {
            RenderText(textShader, text, (i * 40.0f) - (5.0f * text.length()), perp_axis_x, font_size, glm::vec3(0, 0, 0));
        }
        else {
            // For fractional spacing, use a simpler offset.
            RenderText(textShader, text, (i * 40.0f) - 1.0f, perp_axis_x, font_size, glm::vec3(0, 0, 0));
        }
    }

    // --------------------------------------
    // Draw numerical labels for the Y-axis
    // --------------------------------------
    for (float i = numbers_range_y[0]; i <= numbers_range_y[1]; i += number_span)
    {
        std::string text = trimFloat(i);
        if (i == 0)
            continue; // Skip zero at origin.

        float y_pos = ((float)(i * 40) - 5.0f);

        // Prevent labels from drawing over hidden parts of the axis.
        if ((y_pos > -camera2D.position.y + 340.0f * zoom) && (camera2D.position.y > 380.0f * zoom))
            continue; // Below visible region.
        else if ((y_pos < -camera2D.position.y - 340.0f * zoom) && (camera2D.position.y < -380.0f * zoom))
            continue; // Above visible region.

        // Same spacing logic as X-axis numbers.
        if (number_span >= 1.0) {
            RenderText(textShader, text, perp_axis_y, y_pos, font_size, glm::vec3(0, 0, 0));
        }
        else {
            RenderText(textShader, text, perp_axis_y, (float)(i * 40) - 1.0f, font_size, glm::vec3(0, 0, 0));
        }
    }
}

    // Generates the grid line vertices and indices based on zoom and camera position.
Grid calculate_grid(float scale)
{
    // GRID
    float zoom = camera2D.GetZoom();

    float range[4];
    float grid_span = zoom * 400;

    // Compute the visible grid range aligned to nearest multiples.
    range[0] = nearestMultiple(camera2D.position.x - grid_span, 40) - 20;
    range[1] = nearestMultiple(camera2D.position.x + grid_span, 40) + 20;
    range[2] = nearestMultiple(-camera2D.position.y - grid_span, 40) - 20;
    range[3] = nearestMultiple(-camera2D.position.y + grid_span, 40) + 20;

    std::vector<float> gridVertices;
    std::vector<unsigned int> gridIndices;

    int index = 0;

    // Vertical grid lines
    for (float x = range[0]; x <= range[1]; x += scale) {
        gridVertices.push_back(x + 20); gridVertices.push_back(range[2]); gridVertices.push_back(0.0f);
        // Add colors
        gridVertices.push_back(220.0f / 255.0f);
        gridVertices.push_back(222.0f / 255.0f);
        gridVertices.push_back(220.0f / 255.0f);

        gridVertices.push_back(x + 20); gridVertices.push_back(range[3]); gridVertices.push_back(0.0f);
        // Add colors
        gridVertices.push_back(220.0f / 255.0f);
        gridVertices.push_back(222.0f / 255.0f);
        gridVertices.push_back(220.0f / 255.0f);

        gridIndices.push_back(index);
        gridIndices.push_back(index + 1);
        index += 2;
    }

    // Horizontal grid lines
    for (float y = range[2]; y <= range[3]; y += scale) {
        gridVertices.push_back(range[0]); gridVertices.push_back(y + 20); gridVertices.push_back(0.0f);
        // Add colors
        gridVertices.push_back(220.0f / 255.0f);
        gridVertices.push_back(222.0f / 255.0f);
        gridVertices.push_back(220.0f / 255.0f);

        gridVertices.push_back(range[1]); gridVertices.push_back(y + 20); gridVertices.push_back(0.0f);
        // Add colors
        gridVertices.push_back(220.0f / 255.0f);
        gridVertices.push_back(222.0f / 255.0f);
        gridVertices.push_back(220.0f / 255.0f);

        gridIndices.push_back(index);
        gridIndices.push_back(index + 1);
        index += 2;
    }

    return { gridVertices, gridIndices };
}

std::vector<float> calculateFunction(std::string expr_str, float scale, int color)
{

    std::vector<float> vertices;

    // RGB color array, initialized to black
    float colors[3] = { 0.0f, 0.0f, 0.0f };

    // Select which color channel (R, G, or B) is active
    colors[color] = 1.0f;

    if (color == 1)
        colors[color] = 0.7f;

    // Variable used by the expression parser (represents x)
    double x = 0.0;

    // Create and configure the symbol table for exprtk
    exprtk::symbol_table<double> symbols;
    symbols.add_variable("x", x);     // Bind variable "x" to C++ variable x
    symbols.add_constants();          // Add built-in constants (pi, e, etc.)

    // Expression object that will hold the parsed function
    exprtk::expression<double> expression;
    expression.register_symbol_table(symbols);

    // Parser used to compile the expression string
    exprtk::parser<double> parser;

    // Compile the expression; return error if parsing fails
    if (!parser.compile(expr_str, expression))
    {
        return {};
    }

    // Starting x-value for evaluation
    double k = -110.0;

    // Current and next y-values of the function
    double current_y;
    double next_y;

    // Step size for x (changes dynamically near asymptotes)
    double local_cut = 0.01; // Normal resolution

    // Store previous y-value to detect sudden jumps
    float previous = 0.0f;

    // Flag to ignore invalid initial values until function becomes visible
    int start = 0;

    // Iterate through the x-range
    while (k <= 100.0)
    {
        // Evaluate function at current x
        x = k;
        current_y = expression.value();

        // Evaluate function slightly ahead to detect sharp changes
        x = k + 0.01;
        next_y = expression.value();

        // Skip points far outside the visible range before the function starts
        if ((current_y < -125 || current_y > 125) && start == 0)
        {
            local_cut = 0.01;
            k += local_cut;
            continue;
        }
        else
        {
            // Mark that a valid portion of the function has started
            start = 1;
        }

        // Detect very large jumps between consecutive points (possible asymptote)
        if (!std::isinf(previous))
        {
            if (fabs(current_y - previous) > 1000.0f)
                current_y = std::numeric_limits<float>::infinity();
        }

        // Handle NaN results explicitly
        if (std::isnan(current_y))
        {
            k += local_cut;
            current_y = std::numeric_limits<float>::quiet_NaN();
        }

        // Scale x and y for rendering
        float xf = static_cast<float>(k * scale);
        float yf = static_cast<float>(current_y * scale);

        // If the function changes smoothly, use normal resolution
        if (std::abs(current_y - next_y) <= 50)
        {
            local_cut = 0.01;

            // Push vertex position (x, y, z)
            vertices.push_back(xf);
            vertices.push_back(yf);
            vertices.push_back(0.0f);

            // Push vertex color (R, G, B)
            vertices.push_back(colors[0]);
            vertices.push_back(colors[1]);
            vertices.push_back(colors[2]);
        }
        else
        {
            // Near a steep change or asymptote, increase resolution
            local_cut = 0.0001;

            // Push vertex position (x, y, z)
            vertices.push_back(xf);
            vertices.push_back(yf);
            vertices.push_back(0.0f);

            // Push vertex color (R, G, B)
            vertices.push_back(colors[0]);
            vertices.push_back(colors[1]);
            vertices.push_back(colors[2]);
        }

        // Advance x by the current step size
        k += local_cut;

        // Store current y for the next iteration
        previous = current_y;
    }

    // Indicate successful computation
    return vertices;
}


// ----------------------------------------------------------------------------------------------------------------------------------------------------------------
// HELPER FUNCTIONS

    // Convert a float to the shortest possible string without unnecessary trailing zeros
std::string trimFloat(float value)
{
    std::ostringstream oss;
    oss << std::noshowpoint << std::defaultfloat << value;
    return oss.str();
}

    // Return the nearest upper multiple of z that is >= x
float nearestMultiple(float x, float z)
{
    return z * std::ceil(x / z);
}