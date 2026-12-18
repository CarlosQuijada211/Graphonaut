#ifndef CAMERA2D_H
#define CAMERA2D_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera2D
{
public:
    glm::vec2 position = glm::vec2(0.0f);   // Camera center
    float zoom = 1.0f;                      // Zoom factor (1 = normal)
    float minZoom = 0.2f;
    float maxZoom = 10.0f;

    // Dragging
    bool dragging = false;
    glm::vec2 lastMouse;

    Camera2D() {}

    // -------------------------------
    // NEW: Clamp function
    // -------------------------------
    void ClampToWorld(float worldMin, float worldMax, float screenWidth, float screenHeight)
    {
        float halfW = (screenWidth * 0.5f) * zoom;
        float halfH = (screenHeight * 0.5f) * zoom;

        if (position.x < worldMin + halfW) position.x = worldMin + halfW;
        if (position.x > worldMax - halfW) position.x = worldMax - halfW;

        if (position.y < worldMin + halfH) position.y = worldMin + halfH;
        if (position.y > worldMax - halfH) position.y = worldMax - halfH;
    }

    // Called when mouse button pressed
    void StartDrag(float mouseX, float mouseY)
    {

        if (mouseX < 800.0f)
        {
            dragging = true;
            lastMouse = glm::vec2(mouseX, mouseY);
        }
    }

    // Called when mouse button released
    void EndDrag()
    {
        dragging = false;
    }

    // Called every mouse movement
    void Drag(float mouseX, float mouseY, float screenWidth, float screenHeight)
    {
        if (!dragging) return;

        glm::vec2 newMouse(mouseX, mouseY);
        glm::vec2 delta = (newMouse - lastMouse);

        // Move camera opposite the drag movement (classic panning)
        position -= delta * zoom;

        float worldMin = -4000;
        float worldMax = 4000;

        // NEW: Clamp using view size
        ClampToWorld(worldMin, worldMax, screenWidth, screenHeight);

        lastMouse = newMouse;
    }

    // Called every scroll event
    void Zoom(float yoffset, float screenWidth, float screenHeight)
    {
        zoom -= yoffset * zoom * 0.1f;
        if (zoom < minZoom) zoom = minZoom;
        if (zoom > maxZoom) zoom = maxZoom;

        float worldMin = -4000;
        float worldMax = 4000;

        // NEW: Clamp after zoom change
        ClampToWorld(worldMin, worldMax, screenWidth, screenHeight);
    }

    float GetZoom()
    {
        return zoom;
    }

    // Build orthographic projection centered on camera
    glm::mat4 GetProjection(float screenWidth, float screenHeight)
    {
        float halfW = (screenWidth * 0.5f) * zoom;
        float halfH = (screenHeight * 0.5f) * zoom;

        return glm::ortho(
            -halfW + position.x,  // left
            halfW + position.x,   // right
            -halfH + -position.y, // bottom
            halfH + -position.y,  // top
            -1.0f,
            1.0f
        );
    }

    glm::mat4 GetView()
    {
        return glm::mat4(1.0f);
    }
};

#endif
