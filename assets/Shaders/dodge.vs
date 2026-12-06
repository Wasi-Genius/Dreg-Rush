#version 330

// Inputs provided automatically by Raylib for each vertex
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;

//mvp: Model View Projection 
uniform mat4 mvp;

// Outputs passed to the fragment shader and interpolated across every pixel
out vec2 fragTexCoord;
out vec4 fragColor;
out vec2 fragPosition;

void main()
{
    // Forward texture coordinates and vertex tint straight to the fragment shader
    fragTexCoord = vertexTexCoord;
    fragColor    = vertexColor;

    // Pass world position to the fragment shader for dash-distance checks
    fragPosition = vertexPosition.xy;

    // Transform the 3D vertex into clip space so the GPU knows where to draw it on screen
    gl_Position  = mvp * vec4(vertexPosition, 1.0);
}
