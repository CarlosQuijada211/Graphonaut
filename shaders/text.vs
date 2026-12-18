uniform mat4 view;
uniform mat4 projection;

layout (location = 0) in vec4 vertex; // (pos.x, pos.y, tex.x, tex.y)

out vec2 TexCoords;

void main()
{
    gl_Position = projection * view * vec4(vertex.xy, 0.0, 1.0);
    TexCoords = vertex.zw;
}