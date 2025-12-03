// Graphonaut.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <glad/glad.h>
#include <GLFW\glfw3.h>
#include <shader.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);

int main()
{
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

    // Initialize our Shader Program
	Shader ourShader("shader.vs", "shader.fs");

    //--------------------------------------------------------------------------
    // LINES

    // axis goes from -20 to 20, so 40px per unit
    const int samples = 800;
    float vertices[samples * 3]; // 3 units per vector point (x, y, z)
    float scale = 40.0f;

    for (int i = -(samples / 2); i < (samples / 2); i++) { // Correctly simulate -10 to 10

        float x = (float)(i / (samples / scale)); // samples / scale allows to correctly handle multiple points per mathematical unit
        float y = (float)x * x * x;

        // Turn from mathematical realm to digital
        x = x * scale;
        y = y * scale;

        int position = (i + (samples / 2)) * 3;

        // Normalize for openGL
        vertices[position] = x / 800.0f;;
        vertices[position + 1] = y / 800.0f;;
        vertices[position + 2] = 0.0f;
    }

    float axis[] = {
        -1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, -1.0f, 0.0f
    };

    unsigned int indices[] = {
        0, 1,
        2, 3
    };

    unsigned int Function_VBO, Function_VAO, Axis_VBO, Axis_VAO, Axis_EBO;

    glGenVertexArrays(1, &Function_VAO);
    glGenVertexArrays(1, &Axis_VAO);
    glGenBuffers(1, &Function_VBO);
    glGenBuffers(1, &Axis_VBO);
    glGenBuffers(1, &Axis_EBO);

    // -------------------- CURVE VAO --------------------
    glBindVertexArray(Function_VAO);

    // Curve VBO
    glBindBuffer(GL_ARRAY_BUFFER, Function_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // -------------------- AXIS VAO --------------------
    glBindVertexArray(Axis_VAO);

    // Axis VBO
    glBindBuffer(GL_ARRAY_BUFFER, Axis_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(axis), axis, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Bind EBO to VAO1
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Axis_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);


    while (!glfwWindowShouldClose(window))
    {
        // Inputs
        processInput(window);

        // Rendering
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

            // Draw lines
        ourShader.use();

        // Draw Function
        glBindVertexArray(Function_VAO);
        glDrawArrays(GL_LINE_STRIP, 0, (sizeof(vertices) / sizeof(vertices[0])) / 3);

        // Draw Axis
        glBindVertexArray(Axis_VAO);
        glDrawElements(GL_LINES, 4, GL_UNSIGNED_INT, 0);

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

// TODO:
// Handle uncertainties and asymptotes
// Parse custom expressions
// Expand function reach and set up camera system
//




