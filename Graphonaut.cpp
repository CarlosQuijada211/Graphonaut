// Graphonaut.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <string>
#include <sstream>

#include <glad/glad.h>
#include <GLFW\glfw3.h>
#include <shader.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <camera.h>
#include <vector>
#include "exprtk.hpp"
#include <limits>

#include <ft2build.h>
#include FT_FREETYPE_H

// Structure for text rendering
struct Character {
    unsigned int TextureID; // ID handle of the glyph texture
    glm::ivec2 Size; // Size of glyph
    glm::ivec2 Bearing; // Offset from baseline to left/top of glyph
    unsigned int Advance; // Offset to advance to next glyph
};
std::map<char, Character> Characters;

unsigned int VAO, VBO;

// Camera variables
Camera2D camera2D;
float lastX = 800.0f / 2.0f;  // your window width / 2
float lastY = 800.0f / 2.0f;
bool firstMouse = true;
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Number drawing variables
float number_span = 1.0f;
float font_size = 0;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void cursor_position_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void RenderText(Shader& s, std::string text, float x, float y, float scale, glm::vec3 color);
void drawNumbers(Shader textShader);
std::string trimFloat(float value);
float nearestMultiple(float x, float z);

int main()
{
    // Ask for expression
    std::string expr_str;
    std::cout << "Enter an expression in terms of x (e.g. 3*sin(x)+2/x): ";
    std::getline(std::cin, expr_str);

    // Set up window
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 800, "Graphonaut", NULL, NULL);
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

    glViewport(0, 0, 800, 800);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // Initialize our Shader Program
	Shader ourShader("shader.vs", "shader.fs");
    Shader textShader("text.vs", "text.fs");

    // Initialize Freetype
    FT_Library ft;
    if (FT_Init_FreeType(&ft))
        std::cout << "ERROR::FREETYPE: Could not init FreeType Library" <<
        std::endl;
    FT_Face face;
    if (FT_New_Face(ft, "fonts/ARIAL.ttf", 0, &face))
        std::cout << "ERROR::FREETYPE: Failed to load font" << std::endl;

    FT_Set_Pixel_Sizes(face, 0, 16);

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
        face->glyph->advance.x
        };
        Characters.insert(std::pair<char, Character>(c, character));
    }

    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    // Set up VAO and VBO
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    //--------------------------------------------------------------------------
    // LINES

    // Set up parser
        // Value storage for variable x
    double x = 0.0;

        // Set up symbol table
    exprtk::symbol_table<double> symbols;
    symbols.add_variable("x", x);
    symbols.add_constants();

        // Set up expression holder
    exprtk::expression<double> expression;
    expression.register_symbol_table(symbols);
        
        // Parser
    exprtk::parser<double> parser;

    if (!parser.compile(expr_str, expression))
    {
        std::cerr << "Error: failed to parse expression." << std::endl;
        return 1;
    }

    //40px per unit
    std::vector<float> vertices;

    const float scale = 40.0f;
    int span = 120000;
    float previous = 0.0f;

    for (long long k = -span; k <= span; k++) {
        x = k * 0.001;
        double y = expression.value();

        // Turn from mathematical realm to digital
        x = (float)x * scale;
        y = (float)y * scale;

        if (k != -span && !std::isinf(previous)) {
            if (abs(y - previous) > 10000)
                y = std::numeric_limits<double>::infinity();
        }

        previous = y;

        // Coordinates
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f);

        // Colors
        vertices.push_back(1.0f);
        vertices.push_back(0.0f);
        vertices.push_back(0.0f);
    }

    // AXIS
    std::vector<float> axis = {
        -11000.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        11000.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 11000.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, -11000.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
    };

    // GRID
    const float range = 4020.0f;

    std::vector<float> gridVertices;
    std::vector<unsigned int> gridIndices;

    int index = 0;

    // Vertical lines (parallel to Y axis)
    for (float x = -range; x <= range; x += scale) {
        gridVertices.push_back(x + 20); gridVertices.push_back(-range + 20); gridVertices.push_back(0.0f);

        // Add colors
        gridVertices.push_back(220.0f / 255.0f);
        gridVertices.push_back(222.0f / 255.0f);
        gridVertices.push_back(220.0f / 255.0f);

        gridVertices.push_back(x + 20); gridVertices.push_back(range + 20); gridVertices.push_back(0.0f);

        // Add colors
        gridVertices.push_back(220.0f / 255.0f);
        gridVertices.push_back(222.0f / 255.0f);
        gridVertices.push_back(220.0f / 255.0f);

        gridIndices.push_back(index);
        gridIndices.push_back(index + 1);
        index += 2;
    }

    // Horizontal lines (parallel to X axis)
    for (float y = -range; y <= range; y += scale) {
        gridVertices.push_back(-range + 20); gridVertices.push_back(y + 20); gridVertices.push_back(0.0f);

        // Add colors
        gridVertices.push_back(220.0f / 255.0f);
        gridVertices.push_back(222.0f / 255.0f);
        gridVertices.push_back(220.0f / 255.0f);

        gridVertices.push_back(range + 20); gridVertices.push_back(y + 20); gridVertices.push_back(0.0f);

        // Add colors
        gridVertices.push_back(220.0f / 255.0f);
        gridVertices.push_back(222.0f / 255.0f);
        gridVertices.push_back(220.0f / 255.0f);

        gridIndices.push_back(index);
        gridIndices.push_back(index + 1);
        index += 2;

    }


    unsigned int Function_VBO, Function_VAO, Axis_VBO, Axis_VAO, Grid_VBO, Grid_VAO, Grid_EBO;

    glGenVertexArrays(1, &Function_VAO);
    glGenVertexArrays(1, &Axis_VAO);
    glGenVertexArrays(1, &Grid_VAO);
    glGenBuffers(1, &Function_VBO);
    glGenBuffers(1, &Axis_VBO);
    glGenBuffers(1, &Grid_VBO);
    glGenBuffers(1, &Grid_EBO);

    // -------------------- CURVE VAO --------------------
    glBindVertexArray(Function_VAO);

    // Curve VBO
    glBindBuffer(GL_ARRAY_BUFFER, Function_VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // -------------------- AXIS VAO --------------------
    glBindVertexArray(Axis_VAO);

    // Axis VBO
    glBindBuffer(GL_ARRAY_BUFFER, Axis_VBO);
    glBufferData(GL_ARRAY_BUFFER, axis.size() * sizeof(float), axis.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // ----------------- GRID VAO -----------------------
    glBindVertexArray(Grid_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, Grid_VBO);
    glBufferData(GL_ARRAY_BUFFER, gridVertices.size() * sizeof(float), gridVertices.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Grid_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, gridIndices.size() * sizeof(unsigned int), gridIndices.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);



    while (!glfwWindowShouldClose(window))
    {
        // Inputs
        processInput(window);

        // Rendering
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Movement
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Coordinate systems
            // Model Matrix
        glm::mat4 model = glm::mat4(1.0f);

            // View Matrix
        glm::mat4 view = camera2D.GetView();

            // Projection Matrix
        glm::mat4 projection = camera2D.GetProjection(800, 800);

        // Draw lines
        ourShader.use();

        // Pass matrices to shaders
        int modelLoc = glGetUniformLocation(ourShader.ID, "model");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

        int viewLoc = glGetUniformLocation(ourShader.ID, "view");
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

        int projectionLoc = glGetUniformLocation(ourShader.ID, "projection");
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

        // Draw Grid
        glLineWidth(1.0f);
        glBindVertexArray(Grid_VAO);
        glDrawElements(GL_LINES, gridIndices.size(), GL_UNSIGNED_INT, 0);

        // Draw Axis
        glLineWidth(2.0f);
        glBindVertexArray(Axis_VAO);
        glDrawArrays(GL_LINE_STRIP, 0, axis.size() / 3);

        // Draw Function
        glLineWidth(1.0f);
        glBindVertexArray(Function_VAO);
        glDrawArrays(GL_LINE_STRIP, 0, vertices.size() / 6);

        // Draw Text
        textShader.use();
        textShader.setMat4("view", view);
        textShader.setMat4("projection", projection);

        drawNumbers(textShader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    double x, y;
    glfwGetCursorPos(window, &x, &y);

    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        if (action == GLFW_PRESS)
            camera2D.StartDrag((float)x, (float)y);

        if (action == GLFW_RELEASE)
            camera2D.EndDrag();
    }
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    camera2D.Drag((float)xpos, (float)ypos, 800.0, 800.0);
}


void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera2D.Zoom((float)yoffset, 800.0, 800.0);
}

void RenderText(Shader& s, std::string text, float x, float y, float scale,
    glm::vec3 color)
{
    // activate corresponding render state
    s.use();
    glUniform3f(glGetUniformLocation(s.ID, "textColor"),
        color.x, color.y, color.z);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(VAO);
    // iterate through all characters
    std::string::const_iterator c;
    for (c = text.begin(); c != text.end(); c++)
    {
        Character ch = Characters[*c];
        float xpos = x + ch.Bearing.x * scale;
        float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;
        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;
        // update VBO for each character
        float vertices[6][4] = {
        { xpos, ypos + h, 0.0f, 0.0f },
        { xpos, ypos, 0.0f, 1.0f },
        { xpos + w, ypos, 1.0f, 1.0f },
        { xpos, ypos + h, 0.0f, 0.0f },
        { xpos + w, ypos, 1.0f, 1.0f },
        { xpos + w, ypos + h, 1.0f, 0.0f }
        };
        // render glyph texture over quad
        glBindTexture(GL_TEXTURE_2D, ch.TextureID);
        // update content of VBO memory
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        // render quad
        glDrawArrays(GL_TRIANGLES, 0, 6);
        // advance cursors for next glyph (advance is 1/64 pixels)
        x += (ch.Advance >> 6) * scale; // bitshift by 6 (2^6 = 64)
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void drawNumbers(Shader textShader)
{
    float zoom = camera2D.GetZoom();

    // ------------------------------
    // OPTION 3: Automatic scaling
    // ------------------------------
    float scales[] = {0.5f, 1.0f, 2.0f, 5.0f, 10.0f };
    int count = sizeof(scales) / sizeof(*scales);

    // Default in case zoom is larger than last scale
    number_span = scales[count - 1];

    // Pick the smallest scale that is >= zoom
    for (int i = 0; i < count; i++)
    {
        if (zoom < scales[i])
        {
            number_span = scales[i];
            break;
        }
    }

    font_size = (zoom);

    // --------------------------------------------------------------------------------

    float numbers_range_x[2], numbers_range_y[2], reach;

    reach = (zoom * 10);

    numbers_range_x[0] = nearestMultiple((camera2D.position.x / 40.0) - reach, number_span);
    numbers_range_x[1] = nearestMultiple((camera2D.position.x / 40.0) + reach, number_span);

    numbers_range_y[0] = nearestMultiple((-camera2D.position.y / 40.0) - reach, number_span);
    numbers_range_y[1] = nearestMultiple((- camera2D.position.y / 40.0) + reach, number_span);

    // --------------------------------------------------------------------------------

    for (float i = numbers_range_x[0]; i <= numbers_range_x[1]; i += number_span)
    {
        std::string text = trimFloat(i);
        if (i == 0)
            continue;

        if (number_span >= 1.0) {
            RenderText(textShader, text, (i * 40.0) - (5.0f * text.length()), 5.0f, font_size, glm::vec3(0, 0, 0));
        }
        else {
            RenderText(textShader, text, (i * 40.0) - 1.0f, 5.0f, font_size, glm::vec3(0, 0, 0));
        }
     }

    for (float i = numbers_range_y[0]; i <= numbers_range_y[1]; i += number_span)
    {
        std::string text = trimFloat(i);
        if (i == 0)
            continue;

        if (number_span >= 1.0) {

            RenderText(textShader, text, 5.0f, (float)(i * 40) - 5.0f, font_size, glm::vec3(0, 0, 0));
        }
        else {
            RenderText(textShader, text, 5.0f, (float)(i * 40) - 1.0f, font_size, glm::vec3(0, 0, 0));
        }
    }

}

std::string trimFloat(float value)
{
    std::ostringstream oss;
    oss << std::noshowpoint << std::defaultfloat << value;
    return oss.str();
}

float nearestMultiple(float x, float z)
{
    return z * std::ceil(x / z);
}