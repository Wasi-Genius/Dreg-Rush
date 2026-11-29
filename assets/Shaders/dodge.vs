#version 330

// Inputs provided automatically by Raylib for each vertex
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;

uniform mat4 mvp;

// Outputs passed to the fragment shader and interpolated across every pixel
out vec2 fragTexCoord;
out vec4 fragColor;
out vec2 fragPosition;

void main()
{
    // Forward UV texture coordinates and vertex tint straight to the fragment shader
    fragTexCoord = vertexTexCoord;
    fragColor    = vertexColor;

    // Save the vertex's 2D position so the fragment shader can measure real pixel distances from the player and the dodge starting point
    fragPosition = vertexPosition.xy;

    // Transform the 3D vertex into clip space so the GPU knows where to draw it on screen
    gl_Position  = mvp * vec4(vertexPosition, 1.0);
}
