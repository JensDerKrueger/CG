#pragma once

#include "Vec3.h"
#include <cstddef>
#include <cstdint>
#include <vector>

class Tessellation {
public:
  static constexpr float PI = 3.14159265358979323846f;

  static Tessellation genSphere(const Vec3& center, const float radius, const uint32_t sectorCount, const uint32_t stackCount);
  static Tessellation genRectangle(const Vec3& center, const float width, const float height);
  static Tessellation genRectangle(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d);
  static Tessellation genBrick(const Vec3& center, const Vec3& size, const Vec3& texScale=Vec3{1,1,1});
  static Tessellation genTorus(const Vec3 &center, float majorRadius, float minorRadius, uint32_t majorSteps=200, uint32_t minorSteps=50);

  const std::vector<float>& getVertices() const {return vertices;}
  const std::vector<float>& getNormals() const {return normals;}
  const std::vector<float>& getTangents() const {return tangents;}
  const std::vector<float>& getTexCoords() const {return texCoords;}
  const std::vector<uint32_t>& getIndices() const {return indices;}

  Tessellation unpack() const;

  struct ShadowVertex {
    Vec3 position;
    Vec3 faceNormal;
    Vec3 faceCenter;
  };
  struct ShadowVolumeMesh {
    std::vector<ShadowVertex> vertices;
    std::vector<uint32_t> indices;
    std::size_t surfaceIndexCount{0};
    std::size_t openEdgeCount{0};
  };

  // Opt-in shadow topology: flat face copies plus zero-area quads along every edge.
  // The input must be a closed, consistently wound two-manifold. Position seams
  // are welded within weldTolerance; the original render mesh is not modified.
  // Surface triangles precede edge quads in the returned index buffer.
  ShadowVolumeMesh createShadowVolumeMesh(float weldTolerance=0.0001f) const;

  enum class ShadowBoundaryMode { RequireClosed, KeepOpen };
  // KeepOpen preserves holes and omits their unmatched edge quads. The resulting
  // volume is deliberately not guaranteed to give correct stencil shadows.
  static ShadowVolumeMesh createShadowVolumeMesh(const std::vector<float>& vertices,
    const std::vector<uint32_t>& indices, ShadowBoundaryMode boundaryMode=ShadowBoundaryMode::RequireClosed,
    float weldTolerance=0.0001f);


private:
  Tessellation() {}

  std::vector<float> vertices;
  std::vector<float> normals;
  std::vector<float> tangents;
  std::vector<float> texCoords;
  std::vector<uint32_t> indices;
};

/*
 Copyright (c) 2026 Computer Graphics and Visualization Group, University of
 Duisburg-Essen

 Permission is hereby granted, free of charge, to any person obtaining a copy of
 this software and associated documentation files (the "Software"), to deal in the
 Software without restriction, including without limitation the rights to use, copy,
 modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
 to permit persons to whom the Software is furnished to do so, subject to the following
 conditions:

 The above copyright notice and this permission notice shall be included in all copies
 or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
 PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF
 CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR
 THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */
