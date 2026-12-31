
#include "cameracontrol.h"
#include "canvas3d.h"
#include "graphics3d.h"
#include "halfedgeloader.h"
#include "linmath.h"
#include "mesh.h"
#include "mouseinteraction.h"
#include "paths.h"
#include "staticmesh.h"
#include "tiny_obj_loader.h"
#include "vec3d.h"
#include <fstream>
#include <iostream>
#include <optional>

using namespace std;
using namespace mssm;


class MeshyUV : public Mesh<EdgeData, VertexDataUV, FaceData>
{
public:
    void updateNormals();
    void smoothNormals();
};

class Meshy : public Mesh<EdgeData, VertexData, FaceData>
{
public:
    void draw(mssm::Canvas3d& g, bool solid);
    void wireframe(mssm::Canvas3d& g, mssm::Color c);
    void recolor();
    void traverse(Face& face, std::function<void(Face& f)> func);
    void updateNormals();
    void smoothNormals();
};

void Meshy::smoothNormals()
{
    for (auto& v : vertices()) {
        decltype(v.normal) vertexNormal;
        int faceCount = 0;
        for (auto& e : v.outgoingEdges()) {
            faceCount++;
            vertexNormal += e.normal;
        }
        v.normal = vertexNormal.unit();
    }
    for (auto& f : faces()) {
        for (auto& e : f.edges()) {
            e.normal = e.v1().normal;
        }
    }
}

void Meshy::recolor()
{
    for (auto& f : faces()) {
        f.marked = false;
    }
    for (auto& f : faces()) {
        if (!f.marked) {
            Color c = mssm::hsv2rgb(randomDouble(0,360), 1., 1.);
            traverse(f, [c](Face &f) { f.c = c; });
        }
    }
    for (auto& f : faces()) {
        f.marked = false;
    }
}

void Meshy::traverse(Face &face, std::function<void (Face &)> func)
{
    if (face.marked) {
        return;
    }
    face.marked = true;
    func(face);
    for (auto& e : face.edges()) {
        Face* adjFace = e.adjacentFacePtr();
        if (adjFace) {
            traverse(*adjFace, func);
        }
    }

    // this crashes if mesh is not manifold
    // for (auto& f : face.faces()) {
    //     traverse(f, func);
    // }
}

void Meshy::updateNormals()
{
    for (auto& f : faces()) {
        posType normal;
        posType pts[3];
        int idx = 0;

        for (auto& v : f.points()) {
            pts[idx++] = v;
            if (idx == 3) {
                break;
            }
        }
        normal = crossProduct(pts[1] - pts[0], pts[2] - pts[0]).unit();

        for (auto& e : f.edges()) {
            e.normal = normal;
        }
    }
}

void drawArrow(mssm::Canvas3d& g, Vec3d p1, Vec3d p2, double offset, Color c)
{
    Vec3d dir = (p2 - p1).unit();
    Vec3d perp = Vec3d{dir.y, -dir.x, dir.z};
    p1 = p1 + dir*10;
    p2 = p2 - dir*10;
    p1 = p1 + perp * offset;
    p2 = p2 + perp * offset;
    g.line3d(p1, p2, c);
    Vec3d arrow1 = p2 - dir * 10 + perp * 3;
    Vec3d arrow2 = p2 - dir * 10 - perp * 3;
    g.line3d(p2, arrow1, c);
    g.line3d(p2, arrow2, c);
}

void Meshy::draw(mssm::Canvas3d &g, bool solid)
{
    g.text({ 20,30 }, 20, solid ? "Solid" : "NotSolid", GREEN, HAlign::left, VAlign::baseline);

    mat4x4 r1;
    mat4x4_identity(r1);
    //mat4x4_rotate_Y(r1, r1, angle);

    g.setModelMatrix(r1);

    if (solid) {
        auto triWriter = g.getTriangleWriter(numFaces());

        for (auto& f : faces()) {
            for (auto& e : f.edges()) {
                triWriter->push(Vertex3dUV{e.v1().pos, e.normal.unit(), f.c, Vec2f{ 0, 0 }});
            }
        }

        triWriter->finish();
    }
    else {
        wireframe(g, WHITE);
    }

    g.resetModelMatrix();
}

void Meshy::wireframe(mssm::Canvas3d &g, mssm::Color c)
{
    // g.println("{} Faces", numFaces());
    // g.println("{} Vertices", numVertices());

    iterateEdges([&g, &c](Edge& e) {
        if (!e.marked) {
            e.marked = true;
            e.twinEdge().marked = true;
            g.line3d(Vec3d{e.p1()}, Vec3d{e.p2()}, c);
        }
    });

    iterateEdges([&g, &c](Edge& e) {
        e.marked = false;
    });
}

void extents3d(std::vector<Vec3d> points, Vec3d& minCorner, Vec3d& maxCorner)
{
    minCorner.x = std::numeric_limits<double>::max();
    minCorner.y = std::numeric_limits<double>::max();
    minCorner.z = std::numeric_limits<double>::max();
    maxCorner.x = std::numeric_limits<double>::lowest();
    maxCorner.y = std::numeric_limits<double>::lowest();
    maxCorner.z = std::numeric_limits<double>::lowest();

    for (auto p : points) {
        minCorner.x = min(p.x, minCorner.x);
        minCorner.y = min(p.y, minCorner.y);
        minCorner.z = min(p.z, minCorner.z);
        maxCorner.x = max(p.x, maxCorner.x);
        maxCorner.y = max(p.y, maxCorner.y);
        maxCorner.z = max(p.z, maxCorner.z);
    }
}

constexpr std::array<Vec3d, 8> cubePts(double radius)
{
    std::array<Vec3d, 8> pts;

    pts[0] = {-radius,-radius,-radius};
    pts[1] = {-radius,-radius, radius};
    pts[2] = {-radius, radius, radius};
    pts[3] = {-radius,-radius, radius};
    pts[4] = { radius,-radius,-radius};
    pts[5] = { radius,-radius, radius};
    pts[6] = { radius, radius, radius};
    pts[7] = { radius,-radius, radius};

    return pts;
}

constexpr std::array<Vec3d, 8> offsetCubePts(Vec3d center, double radius)
{
    std::array<Vec3d, 8> pts;

    pts[0] = {center.x-radius,center.y-radius,center.z-radius};
    pts[1] = {center.x-radius,center.y-radius,center.z+radius};
    pts[2] = {center.x-radius,center.y+radius,center.z+radius};
    pts[3] = {center.x-radius,center.y+radius,center.z-radius};
    pts[4] = {center.x+radius*3/2,center.y-radius,center.z-radius};
    pts[5] = {center.x+radius*3/2,center.y-radius,center.z+radius};
    pts[6] = {center.x+radius*3/2,center.y+radius,center.z+radius};
    pts[7] = {center.x+radius*3/2,center.y+radius,center.z-radius};

    return pts;
}

constexpr std::array<Vec2size_t, 12> cubeEdgeIndices()
{
    std::array<Vec2size_t, 12> edges;
    std::array<Color, 12> colors = {RED, RED, GREEN, GREEN, RED, GREEN, RED, GREEN, RED, GREEN, GREEN, GREEN};

    edges[0] = {0, 1};
    edges[1] = {1, 2};
    edges[2] = {2, 3};//
    edges[3] = {3, 0};//

    edges[4] = {5, 4};
    edges[5] = {4, 7};//
    edges[6] = {7, 6};
    edges[7] = {6, 5};//

    edges[8] = {5, 1};
    edges[9] = {0, 4};//
    edges[10] = {2, 6};//
    edges[11] = {7, 3};//

    return edges;
}

constexpr std::array<Vec2size_t, 12> cubeFaceDiagonalIndices()
{
    std::array<Vec2size_t, 12> edges;

    edges[0] = {0, 2};
    edges[1] = {1, 3};

    edges[2] = {4, 6};
    edges[3] = {5, 7};

    edges[4] = {1, 4};
    edges[5] = {0, 5};

    edges[6] = {2, 7};
    edges[7] = {3, 6};

    edges[8] = {1, 6};
    edges[9] = {2, 5};

    edges[10] = {3, 4};
    edges[11] = {0, 7};

    return edges;
}


void drawCube(mssm::Canvas3d& g, Vec3d center, double radius)
{
    auto pts = offsetCubePts(center, radius);

    int cIdx = 0;
    for (auto idx : cubeEdgeIndices()) {
        g.line3d(pts[idx.x], pts[idx.y], WHITE); //  colors12[cIdx++]);
    }
}

void scaleMesh(mssm::Canvas3d& g, MeshyUV& mesh, Vec3d offset1)
{
    std::vector<Vec3d> points;

    for (auto& v : mesh.vertices()) {
        points.push_back({v.pos.x, v.pos.y, v.pos.z});
    }

    Vec3d minCorner;
    Vec3d maxCorner;
    extents3d(points, minCorner, maxCorner);

    Vec3d meshSize = maxCorner - minCorner;

    double scale1 = 1/meshSize.x;
    double scale2 = 1/meshSize.y;

    double scale = min(scale1, scale2);

    Vec3d offset = (minCorner + maxCorner) / 2;

    for (auto& v : mesh.vertices()) {
        v.pos = MeshyUV::posType{offset1 + (Vec3d{v.pos} - offset)*scale*2};
    }
}



void scaleMesh(mssm::Canvas3d& g, Meshy& mesh, Vec3d offset1)
{
    std::vector<Vec3d> points;

    for (auto& v : mesh.vertices()) {
        points.push_back({v.pos.x, v.pos.y, v.pos.z});
    }

    Vec3d minCorner;
    Vec3d maxCorner;
    extents3d(points, minCorner, maxCorner);

    Vec3d meshSize = maxCorner - minCorner;

    double scale1 = 1/meshSize.x;
    double scale2 = 1/meshSize.y;

    double scale = min(scale1, scale2);

    Vec3d offset = (minCorner + maxCorner) / 2;

    for (auto& v : mesh.vertices()) {
        v.pos = MeshyUV::posType{offset1 + (Vec3d{v.pos} - offset)*scale*2};
    }
}












void sceneNoMesh(Graphics3d& g)
{
    Image skull(g, "uv_checker.png", true);
    Image img2(g, 200,100,RED,false);

    while (g.draw()) {

        if (!g.isDrawable()) {
            continue;// skip drawing (minimized?)
        }

        if (g.onKeyPress(Key::ENTER)) {
            return;
        }

        drawCube(g, {0,0,10}, 0.5);

        g.image({0,0},skull);
        g.image({400,400},img2);
    }
}

void sceneNoMesh2(Graphics3d& g)
{
    Image skull(g, "skull.png", true);
    Image img2(g, 200,100,YELLOW,false);

    while (g.draw()) {

        if (!g.isDrawable()) {
            continue;// skip drawing (minimized?)
        }

        if (g.onKeyPress(Key::ENTER)) {
            return;
        }

        drawCube(g, {0,0,10}, 0.5);

        g.image({0,0},skull);
        g.image({400,400},img2);
    }
}

void MeshyUV::updateNormals()
{
    for (auto& f : faces()) {
        posType normal;
        posType pts[3];
        int idx = 0;

        for (auto& v : f.points()) {
            pts[idx++] = v;
            if (idx == 3) {
                break;
            }
        }
        normal = crossProduct(pts[1] - pts[0], pts[2] - pts[0]).unit();

        for (auto& e : f.edges()) {
            e.normal = normal;
        }
    }
}

void MeshyUV::smoothNormals()
{
    for (auto& v : vertices()) {
        posType vertexNormal;
        int faceCount = 0;
        for (auto& e : v.outgoingEdges()) {
            faceCount++;
            vertexNormal += e.normal;
        }
        v.normal = vertexNormal.unit();
    }
    for (auto& f : faces()) {
        for (auto& e : f.edges()) {
            e.normal = e.v1().normal;
        }
    }
}

void sceneWithMesh(Graphics3d& g)
{

    CameraControl camControl{g};

    MeshyUV mesh;

    Image texture(g, "skull.png");

    // auto facePopulator = [](auto& face, std::optional<const tinyobj::material_t*> material) {
    //     if (material) {
    //         face.c = mssm::Color::fromFloats((*material)->diffuse[0],
    //                                         (*material)->diffuse[1],
    //                                         (*material)->diffuse[2]);
    //     } else {
    //         face.c = mssm::WHITE;
    //     }
    // };

    // loadMesh(mesh, Paths::findAsset("rocket.mesh"), true, facePopulator);

    // Meshy mesh1;
    // loadMesh(mesh1, Paths::findAsset("rocket.mesh"), true, facePopulator);
    // mesh.updateNormals();
    // mesh.smoothNormals();
    // scaleMesh(g, mesh, {0, 1, 0});

    // mesh1.updateNormals();
    // mesh1.smoothNormals();
    // scaleMesh(g, mesh1, {1, 0, 1});

    // auto converter = [](const VertexDataUV& v, const FaceData& f) {
    //     Vertex3dUV dest_v;
    //     dest_v.pos = v.pos;
    //     dest_v.normal = v.normal;
    //     dest_v.color = f.c.toRealVec4<Vec4f>();
    //     dest_v.uv = v.uv;
    //     return dest_v;
    // };

    // auto triMesh = buildTriangularMesh<Vertex3dUV>(mesh, converter);


    // auto converter1 = [](const VertexData& v, const FaceData& f) {
    //     Vertex3dUV dest_v;
    //     dest_v.pos = v.pos;
    //     dest_v.normal = v.normal;
    //     dest_v.color = f.c.toRealVec4<Vec4f>();
    //     dest_v.uv = {0, 0};
    //     return dest_v;
    // };


    // auto triMesh1 = buildTriangularMesh<Vertex3dUV>(mesh1, converter1);

    auto mc  = [](const tinyobj::attrib_t& attrib, const tinyobj::index_t& idx, std::optional<const tinyobj::material_t*> material) {
        Vertex3dUV v;
        if (material) {
            v.color.x = (*material)->diffuse[0];
            v.color.y = (*material)->diffuse[1];
            v.color.z = (*material)->diffuse[2];
            v.color.w = 1;
        }
        else {
            v.color = PURPLE.toRealVec4<Vec4f>();
        }
        v.pos = {attrib.vertices[3 * idx.vertex_index + 0],
                 attrib.vertices[3 * idx.vertex_index + 1],
                 attrib.vertices[3 * idx.vertex_index + 2]};
        if (idx.normal_index >= 0) {
            v.normal = {attrib.normals[3 * idx.normal_index + 0],
                        attrib.normals[3 * idx.normal_index + 1],
                        attrib.normals[3 * idx.normal_index + 2]};
        } else {
            v.normal = v.pos.unit();
        }
        if (idx.texcoord_index >= 0) {
            v.uv = {attrib.texcoords[2 * idx.texcoord_index + 0],
                    attrib.texcoords[2 * idx.texcoord_index + 1]};
        } else {
            v.uv = {0, 0};
        }
        return v;
    };

    auto triMesh3 = loadTriangularMesh<Vertex3dUV>(Paths::findAsset("rocket.mesh"), mc);

  //  StaticMesh staticMesh(g, triMesh, texture);
    StaticMesh staticMesh2(g, triMesh3); // was , texture


    bool drawSolid = true;

    while (g.draw()) {
        camControl.update(g);

        if (!g.isDrawable()) {

            continue;// skip drawing (minimized?)

        }

        g.setCameraParams(camControl.params());
        g.setLightParams({g.mousePos().x/500, g.mousePos().y/500, 500}, WHITE);

        mat4x4 model;

        mat4x4_identity(model);
        //g.drawMesh(staticMesh, model);
        g.drawMesh(staticMesh2, model);

        drawArrow(g, {0,0,0}, {10,10,10}, 0.1, GREEN);

        if (g.onKeyPress(' ')) {
            mesh.smoothNormals();
            //mesh1.smoothNormals();
        }

        if (g.onKeyPress(Key::ENTER)) {
            return;
        }

        drawCube(g, {0,0,10}, 0.5);
    }
}


int main()
{
    try {
        Graphics3d g("Testing", 1024, 768);

        sceneNoMesh(g);
        sceneWithMesh(g);
        sceneNoMesh2(g);
    }
    catch (const std::exception& e) {
        std::cerr << "FATAL ERROR: " << e.what() << std::endl;
        std::ofstream("error.log") << "FATAL ERROR: " << e.what() << std::endl;
        return -1;
    }

    return 0;
}




