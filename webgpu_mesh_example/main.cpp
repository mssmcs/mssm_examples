// Draws three spinning cubes with WebGPU:
//   left:   UV checker texture
//   middle: no texture, one color per face
//   right:  skull texture, tinted with the same face colors

#include "graphics3d.h"
#include "linmath.h"
#include "staticmesh.h"
#include "vec3d.h"
#include <array>
#include <exception>
#include <fstream>
#include <iostream>

using namespace std;
using namespace mssm;

// Each face gets its own four vertices, so every face shows the whole texture.
TriangularMesh<Vertex3dUV> makeCube(double r, const array<Color, 6>& faceColors)
{
    // for each face: outward normal, then the directions of increasing u and v
    const array<array<Vec3d, 3>, 6> faces{{
        {{{0, 0, 1}, {1, 0, 0}, {0, -1, 0}}},
        {{{0, 0, -1}, {-1, 0, 0}, {0, -1, 0}}},
        {{{1, 0, 0}, {0, 0, -1}, {0, -1, 0}}},
        {{{-1, 0, 0}, {0, 0, 1}, {0, -1, 0}}},
        {{{0, 1, 0}, {1, 0, 0}, {0, 0, 1}}},
        {{{0, -1, 0}, {1, 0, 0}, {0, 0, -1}}},
    }};

    TriangularMesh<Vertex3dUV> mesh;
    for (size_t i = 0; i < faces.size(); i++) {
        const auto& [normal, uDir, vDir] = faces[i];
        const auto first = static_cast<uint32_t>(mesh.vertices.size());
        for (Vec2f uv : {Vec2f{0, 0}, Vec2f{0, 1}, Vec2f{1, 1}, Vec2f{1, 0}}) {
            Vec3d pos = (normal + uDir * (uv.x * 2 - 1) + vDir * (uv.y * 2 - 1)) * r;
            mesh.vertices.push_back(Vertex3dUV{pos, normal, faceColors[i], uv});
        }
        for (uint32_t corner : {0, 1, 2, 0, 2, 3}) {
            mesh.indices.push_back(first + corner);
        }
    }
    return mesh;
}

void drawSpinning(Graphics3d& g, const StaticMesh& mesh, float x, float angle)
{
    mat4x4 model;
    mat4x4_translate(model, x, 0, 0);
    mat4x4_rotate_X(model, model, 0.5f);
    mat4x4_rotate_Y(model, model, angle);
    g.drawMesh(mesh, model);
}

int main()
{
    try {
        Graphics3d g("WebGPU Mesh Example", 1024, 768);

        const array<Color, 6> white{WHITE, WHITE, WHITE, WHITE, WHITE, WHITE};
        const array<Color, 6> colors{RED, GREEN, BLUE, YELLOW, CYAN, MAGENTA};

        Image checker(g, "uv_checker.png");
        Image skull(g, "skull.png");

        StaticMesh checkerCube(g, makeCube(1, white), checker);
        StaticMesh plainCube(g, makeCube(1, colors));
        StaticMesh skullCube(g, makeCube(1, colors), skull);

        CameraParams camera;
        camera.camera = {0, 0, 6};

        float angle = 0;

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }

            g.setCameraParams(camera);
            g.setLightParams({0, 2, 10}, WHITE);

            g.text({20, 40}, 24, "Left: checker    Middle: no texture    Right: tinted skull");

            drawSpinning(g, checkerCube, -3.5f, angle);
            drawSpinning(g, plainCube, 0, angle);
            drawSpinning(g, skullCube, 3.5f, angle);

            angle += 0.01f;

            if (g.onKeyPress(Key::ESC)) {
                break;
            }
        }
    }
    catch (const exception& e) {
        cerr << "FATAL ERROR: " << e.what() << endl;
        ofstream("error.log") << "FATAL ERROR: " << e.what() << endl;
        return -1;
    }

    return 0;
}
