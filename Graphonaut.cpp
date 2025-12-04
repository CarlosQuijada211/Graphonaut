#include <GLFW/glfw3.h>
#include <iostream>
#include "stb_easy_font.h"

// Simple wrapper so we can use const char*
int stb_easy_font_print_const(float x, float y,
    const char* text,
    unsigned char* color,
    void* buffer,
    int buffer_size)
{
    return stb_easy_font_print(x, y,
        const_cast<char*>(text),
        color, buffer, buffer_size);
}

// Draw text at a given coordinate in screen space
void drawText(float x, float y, const char* text)
{
    static char buffer[99999]; // enough for ~1000 chars
    int num_quads = stb_easy_font_print_const(x, y, text, nullptr, buffer, sizeof(buffer));

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 16, buffer);
    glDrawArrays(GL_QUADS, 0, num_quads * 4);
    glDisableClientState(GL_VERTEX_ARRAY);
}

int main()
{
    if (!glfwInit()) {
        std::cout << "Failed to init GLFW\n";
        return -1;
    }

    GLFWwindow* window = glfwCreateWindow(800, 600, "STB Easy Font Example", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Set up 2D orthographic projection
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 800, 600, 0, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // simple text
        drawText(50, 50, "Hello world!");
        drawText(50, 90, "STB Easy Font in OpenGL");
        drawText(50, 130, "Works!");

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
