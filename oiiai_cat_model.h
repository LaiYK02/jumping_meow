#ifndef OIIAI_CAT_MODEL_H
#define OIIAI_CAT_MODEL_H

// ==========================================================
// Hardcoded Low Poly Cat Model Data
// Format: X, Y, Z (Position), U, V (Texture Coordinates)
// Structure: Body (Cube), Head (Cube), Ears (Pyramids)
// Total data size is small enough to be embedded directly.
// ==========================================================

float oiiaiCatVertices[] = {
    // --- 1. BODY (Rectangular box) ---
    // Back Face
    -0.3f, -0.3f, -0.5f,  0.0f, 0.0f,
     0.3f, -0.3f, -0.5f,  1.0f, 0.0f,
     0.3f,  0.3f, -0.5f,  1.0f, 1.0f,
     0.3f,  0.3f, -0.5f,  1.0f, 1.0f,
    -0.3f,  0.3f, -0.5f,  0.0f, 1.0f,
    -0.3f, -0.3f, -0.5f,  0.0f, 0.0f,

    // Front Face (Connects to head)
    -0.3f, -0.3f,  0.5f,  0.0f, 0.0f,
     0.3f, -0.3f,  0.5f,  1.0f, 0.0f,
     0.3f,  0.3f,  0.5f,  1.0f, 1.0f,
     0.3f,  0.3f,  0.5f,  1.0f, 1.0f,
    -0.3f,  0.3f,  0.5f,  0.0f, 1.0f,
    -0.3f, -0.3f,  0.5f,  0.0f, 0.0f,

    // Left Side
    -0.3f,  0.3f,  0.5f,  1.0f, 0.0f,
    -0.3f,  0.3f, -0.5f,  1.0f, 1.0f,
    -0.3f, -0.3f, -0.5f,  0.0f, 1.0f,
    -0.3f, -0.3f, -0.5f,  0.0f, 1.0f,
    -0.3f, -0.3f,  0.5f,  0.0f, 0.0f,
    -0.3f,  0.3f,  0.5f,  1.0f, 0.0f,

    // Right Side
     0.3f,  0.3f,  0.5f,  1.0f, 0.0f,
     0.3f,  0.3f, -0.5f,  1.0f, 1.0f,
     0.3f, -0.3f, -0.5f,  0.0f, 1.0f,
     0.3f, -0.3f, -0.5f,  0.0f, 1.0f,
     0.3f, -0.3f,  0.5f,  0.0f, 0.0f,
     0.3f,  0.3f,  0.5f,  1.0f, 0.0f,

     // Top (Back)
     -0.3f,  0.3f, -0.5f,  0.0f, 1.0f,
      0.3f,  0.3f, -0.5f,  1.0f, 1.0f,
      0.3f,  0.3f,  0.5f,  1.0f, 0.0f,
      0.3f,  0.3f,  0.5f,  1.0f, 0.0f,
     -0.3f,  0.3f,  0.5f,  0.0f, 0.0f,
     -0.3f,  0.3f, -0.5f,  0.0f, 1.0f,

     // Bottom (Belly)
     -0.3f, -0.3f, -0.5f,  0.0f, 1.0f,
      0.3f, -0.3f, -0.5f,  1.0f, 1.0f,
      0.3f, -0.3f,  0.5f,  1.0f, 0.0f,
      0.3f, -0.3f,  0.5f,  1.0f, 0.0f,
     -0.3f, -0.3f,  0.5f,  0.0f, 0.0f,
     -0.3f, -0.3f, -0.5f,  0.0f, 1.0f,

     // --- 2. HEAD (Larger Cube at the front) ---
     // Face (Front)
     -0.35f, -0.2f,  0.8f,  0.2f, 0.2f, // Bottom-Left
      0.35f, -0.2f,  0.8f,  0.8f, 0.2f, // Bottom-Right
      0.35f,  0.5f,  0.8f,  0.8f, 0.8f, // Top-Right
      0.35f,  0.5f,  0.8f,  0.8f, 0.8f, // Top-Right
     -0.35f,  0.5f,  0.8f,  0.2f, 0.8f, // Top-Left
     -0.35f, -0.2f,  0.8f,  0.2f, 0.2f, // Bottom-Left

     // Head Top
     -0.35f,  0.5f,  0.8f,  0.0f, 0.0f,
      0.35f,  0.5f,  0.8f,  1.0f, 0.0f,
      0.35f,  0.5f,  0.4f,  1.0f, 1.0f,
      0.35f,  0.5f,  0.4f,  1.0f, 1.0f,
     -0.35f,  0.5f,  0.4f,  0.0f, 1.0f,
     -0.35f,  0.5f,  0.8f,  0.0f, 0.0f,

     // Head Left
     -0.35f,  0.5f,  0.8f,  1.0f, 1.0f,
     -0.35f,  0.5f,  0.4f,  0.0f, 1.0f,
     -0.35f, -0.2f,  0.4f,  0.0f, 0.0f,
     -0.35f, -0.2f,  0.4f,  0.0f, 0.0f,
     -0.35f, -0.2f,  0.8f,  1.0f, 0.0f,
     -0.35f,  0.5f,  0.8f,  1.0f, 1.0f,

     // Head Right
      0.35f,  0.5f,  0.8f,  0.0f, 1.0f,
      0.35f,  0.5f,  0.4f,  1.0f, 1.0f,
      0.35f, -0.2f,  0.4f,  1.0f, 0.0f,
      0.35f, -0.2f,  0.4f,  1.0f, 0.0f,
      0.35f, -0.2f,  0.8f,  0.0f, 0.0f,
      0.35f,  0.5f,  0.8f,  0.0f, 1.0f,

      // --- 3. EARS (Triangles on top of head) ---
      // Left Ear
      -0.30f,  0.5f,  0.7f,  0.0f, 0.0f, // Base Left
      -0.15f,  0.5f,  0.7f,  1.0f, 0.0f, // Base Right
      -0.22f,  0.7f,  0.6f,  0.5f, 1.0f, // Tip

      // Right Ear
       0.15f,  0.5f,  0.7f,  0.0f, 0.0f, // Base Left
       0.30f,  0.5f,  0.7f,  1.0f, 0.0f, // Base Right
       0.22f,  0.7f,  0.6f,  0.5f, 1.0f, // Tip
};

// Calculate total vertex count automatically
// Size of array / size of float / 5 elements per vertex (x,y,z,u,v)
int oiiaiCatVertexCount = sizeof(oiiaiCatVertices) / sizeof(float) / 5;

#endif
