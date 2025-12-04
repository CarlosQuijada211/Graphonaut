// Graphonaut.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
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

// Camera variables
Camera2D camera2D;
float lastX = 800.0f / 2.0f;  // your window width / 2
float lastY = 800.0f / 2.0f;
bool firstMouse = true;
float deltaTime = 0.0f;
float lastFrame = 0.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void cursor_position_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);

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
    int span = 300000;
    float previous = 0.0f;

    for (long long k = -span; k <= span; k++) {
        x = k * 0.001;
        double y = expression.value();

        if (k == 0)
            std::cout << y << std::endl;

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
        -11000.0f, 0.0f, 0.0f,
        11000.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 11000.0f, 0.0f,
        0.0f, -11000.0f, 0.0f,
        0.0f, 0.0f, 0.0f
    };

    // GRID
    const float range = 10500.0f;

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
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // -------------------- AXIS VAO --------------------
    glBindVertexArray(Axis_VAO);

    // Axis VBO
    glBindBuffer(GL_ARRAY_BUFFER, Axis_VBO);
    glBufferData(GL_ARRAY_BUFFER, axis.size() * sizeof(float), axis.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // ----------------- GRID VAO -----------------------
    glBindVertexArray(Grid_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, Grid_VBO);
    glBufferData(GL_ARRAY_BUFFER, gridVertices.size() * sizeof(float), gridVertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Grid_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, gridIndices.size() * sizeof(float), gridIndices.data(), GL_STATIC_DRAW);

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
        glDrawArrays(GL_LINE_STRIP, 0, vertices.size() / 3);

        // Draw Function
        glLineWidth(3.0f);
        glBindVertexArray(Function_VAO);
        glDrawArrays(GL_LINE_STRIP, 0, vertices.size() / 6);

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
    camera2D.Drag((float)xpos, (float)ypos);
}


void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera2D.Zoom((float)yoffset);
}


// TODO:
// Handle uncertainties and asymptotes
// Parse custom expressions
// Expand function reach and set up camera system
//




