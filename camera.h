#ifndef CAMERA2D_H
#define CAMERA2D_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera2D
{
public:
    glm::vec2 position = glm::vec2(0.0f);   // Camera center
    float zoom = 1.0f;                      // Zoom factor (1 = normal)
    float minZoom = 0.05f;
    float maxZoom = 10.0f;

    // Dragging
    bool dragging = false;
    glm::vec2 lastMouse;

    Camera2D() {}

    // Called when mouse button pressed
    void StartDrag(float mouseX, float mouseY)
    {
        dragging = true;
        lastMouse = glm::vec2(mouseX, mouseY);
    }

    // Called when mouse button released
    void EndDrag()
    {
        dragging = false;
    }

    // Called every mouse movement
    void Drag(float mouseX, float mouseY)
    {
        if (!dragging) return;

        glm::vec2 newMouse(mouseX, mouseY);
        glm::vec2 delta = (newMouse - lastMouse);

        // Move camera opposite the drag movement (classic panning)
        position -= delta * zoom;

        std::cout << position.x <<  " -- " << position.y << std::endl;

        float min = -7000;
        float max = 7000;

        // Set world limits
        if (position.x > max)
            position.x = max;
        if (position.x < min)
            position.x = min;
        if (position.y > max)
            position.y = max;
        if (position.y < min)
            position.y = min;

        lastMouse = newMouse;
    }

    // Called every scroll event
    void Zoom(float yoffset)
    {
        zoom -= yoffset * zoom * 0.1f; // Zoom speed proportional to current zoom
        if (zoom < minZoom) zoom = minZoom;
        if (zoom > maxZoom) zoom = maxZoom;
    }

    // Build orthographic projection centered on camera
    glm::mat4 GetProjection(float screenWidth, float screenHeight)
    {
        float halfW = (screenWidth * 0.5f) * zoom;
        float halfH = (screenHeight * 0.5f) * zoom;

        return glm::ortho(
            -halfW + position.x,  // left
            halfW + position.x,  // right
            -halfH + -position.y,  // bottom
            halfH + -position.y,  // top
            -1.0f,
            1.0f
        );
    }

    // 2D View (identity — unused but provided for completeness)
    glm::mat4 GetView()
    {
        return glm::mat4(1.0f);
    }
};

#endif
