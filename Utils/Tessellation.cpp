#include <cmath>
#include <array>
#include <limits>
#include <map>
#include <stdexcept>
#include "Vec2.h"

#include "Tessellation.h"

Tessellation Tessellation::genSphere(const Vec3& center, const float radius, const uint32_t sectorCount, const uint32_t stackCount) {
	Tessellation tess{};
	
	const float lengthInv{1.0f / radius};
	const float sectorStep{2.0f * PI / sectorCount};
	const float stackStep{PI / stackCount};

	for(uint32_t i = 0; i <= stackCount; ++i) {
		const float stackAngle{PI / 2.0f - i * stackStep};       // starting from pi/2 to -pi/2
		const float xy{radius * cosf(stackAngle)};             // r * cos(u)
		const float z{radius * sinf(stackAngle)};              // r * sin(u)

		// add (sectorCount+1) vertices per stack
		// the first and last vertices have same position and normal, but different tex coords
		for(uint32_t j = 0; j <= sectorCount; ++j){
			const float sectorAngle{j * sectorStep};           // starting from 0 to 2pi

			// vertex position (x, y, z)
			const float x = xy * cosf(sectorAngle);             // r * cos(u) * cos(v)
			const float y = xy * sinf(sectorAngle);             // r * cos(u) * sin(v)
			tess.vertices.push_back(center.x + x);
			tess.vertices.push_back(center.y + y);
			tess.vertices.push_back(center.z + z);

			// normalized vertex normal (nx, ny, nz)
			tess.normals.push_back(x * lengthInv);
			tess.normals.push_back(y * lengthInv);
			tess.normals.push_back(z * lengthInv);

			const float nextSectorAngle{(j+1) * sectorStep};
			const float nx = xy * cosf(nextSectorAngle);
			const float ny = xy * sinf(nextSectorAngle);
			
			// compute the tangent an make sure it is perpendicular to the normal
			Vec3 n{x * lengthInv, y * lengthInv,z * lengthInv};
			Vec3 t{Vec3::normalize(Vec3{nx,ny,z}-Vec3{x,y,z})};
			Vec3 b{Vec3::cross(n,t)};
			Vec3 tCorr{Vec3::cross(b,n)};
					
			// normalized vertex tangent (tx, ty, tz)
			tess.tangents.push_back(tCorr.x);
			tess.tangents.push_back(tCorr.y);
			tess.tangents.push_back(tCorr.z);
			
			// vertex tex coord (s, t) range between [0, 1]
			tess.texCoords.push_back((float)j / sectorCount);
			tess.texCoords.push_back(1.0f-(float)i / stackCount);
		}
	}
	
	
	// generate CCW index list of sphere triangles
	for(uint32_t i = 0; i < stackCount; ++i) {
		uint32_t k1 = i * (sectorCount + 1);     // beginning of current stack
		uint32_t k2 = k1 + sectorCount + 1;      // beginning of next stack

		for(uint32_t j = 0; j < sectorCount; ++j, ++k1, ++k2) {
			// 2 triangles per sector excluding first and last stacks
			// k1 => k2 => k1+1
			if(i != 0) {
				tess.indices.push_back(k1);
				tess.indices.push_back(k2);
				tess.indices.push_back(k1 + 1);
			}

			// k1+1 => k2 => k2+1
			if(i != (stackCount-1)){
				tess.indices.push_back(k1 + 1);
				tess.indices.push_back(k2);
				tess.indices.push_back(k2 + 1);
			}
		}
	}
	
	return tess;
}


Tessellation Tessellation::genRectangle(const Vec3& center, const float width, const float height) {
	const Vec3 u{width/2.0f,0.0,0.0};
	const Vec3 v{0.0,height/2.0f,0.0,};	
	return genRectangle(center-u-v,center+u-v,center+u+v,center-u+v);
}

//   D ----- C
//   |       |
//   |       |
//   A ----- B
Tessellation Tessellation::genRectangle(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
	Tessellation tess{};
	
	const Vec3 u{b-a};
	const Vec3 v{c-a};
		
	tess.vertices = std::vector<float>{
		a.x, a.y, a.z,
		b.x, b.y, b.z,
		c.x, c.y, c.z,
		d.x, d.y, d.z,
	};	
	
	const Vec3 normal{Vec3::normalize(Vec3::cross(u,v))};

	tess.normals = std::vector<float>{
		normal.x, normal.y, normal.z,
		normal.x, normal.y, normal.z,
		normal.x, normal.y, normal.z,
		normal.x, normal.y, normal.z
	};

	const Vec3 tangent{Vec3::normalize(u)};
	tess.tangents = std::vector<float>{
		tangent.x, tangent.y, tangent.z,
		tangent.x, tangent.y, tangent.z,
		tangent.x, tangent.y, tangent.z,
		tangent.x, tangent.y, tangent.z
	};

	tess.texCoords = std::vector<float>{
		0.0f, 0.0f,
		1.0f, 0.0f,
		1.0f, 1.0f,
		0.0f, 1.0f
	};
	
	tess.indices = std::vector<uint32_t>{0,1,2,0,2,3};
	
	return tess;
}

//      H ----- G
//     /|      /|
//    / |     / |
//   D -+--- C  F
//   | / E   | /
//   |/      |/
//   A ----- B
Tessellation Tessellation::genBrick(const Vec3& center, const Vec3& size, const Vec3& texScale) {
	Tessellation tess{};

	const Vec3 E = center-size/2.0f;
	const Vec3 C = center+size/2.0f;

	const Vec3 A{E.x, E.y, C.z};
	const Vec3 B{C.x, E.y, C.z};
	const Vec3 D{E.x, C.y, C.z};
	const Vec3 F{C.x, E.y, E.z};
	const Vec3 G{C.x, C.y, E.z};
	const Vec3 H{E.x, C.y, E.z};

	tess.vertices = std::vector<float>{
		// front
		A.x, A.y, A.z,
		B.x, B.y, B.z,
		C.x, C.y, C.z,
		D.x, D.y, D.z,

		// back
		F.x, F.y, F.z,
		E.x, E.y, E.z,
		H.x, G.y, H.z,
		G.x, G.y, G.z,

		// left
		E.x, E.y, E.z,
		A.x, A.y, A.z,
		D.x, D.y, D.z,
		H.x, H.y, H.z,

		// right
		B.x, B.y, B.z,
		F.x, F.y, F.z,
		G.x, G.y, G.z,
		C.x, C.y, C.z,

		// top
		D.x, D.y, D.z,
		C.x, C.y, C.z,
		G.x, G.y, G.z,
		H.x, H.y, H.z,

		// bottom
		B.x, B.y, B.z,
		A.x, A.y, A.z,
		E.x, E.y, E.z,
		F.x, F.y, F.z
	};

	tess.normals = std::vector<float>{
		// front
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,

		// back
		0.0f, 0.0f, -1.0f,
		0.0f, 0.0f, -1.0f,
		0.0f, 0.0f, -1.0f,
		0.0f, 0.0f, -1.0f,

		// left
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f,

		// right
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,

		// top
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,

		// bottom
		0.0f, -1.0f, 0.0f,
		0.0f, -1.0f, 0.0f,
		0.0f, -1.0f, 0.0f,
		0.0f, -1.0f, 0.0f
	};
	
	tess.tangents = std::vector<float>{
		// front
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,

		// back
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f,

		// left
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f,

		// right
		0.0f, 0.0f, -1.0f,
		0.0f, 0.0f, -1.0f,
		0.0f, 0.0f, -1.0f,
		0.0f, 0.0f, -1.0f,

		// top
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,

		// bottom
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f,
		-1.0f, 0.0f, 0.0f
	};
	
	tess.texCoords = std::vector<float>{
		// front
		0.0f, 0.0f,
		texScale.x, 0.0f,
		texScale.x, texScale.y,
		0.0f, texScale.y,

		// back
		0.0f, 0.0f,
		texScale.x, 0.0f,
		texScale.x, texScale.y,
		0.0f, texScale.y,

		// left
		0.0f, 0.0f,
		texScale.z, 0.0f,
		texScale.z, texScale.y,
		0.0f, texScale.y,

		// right
		0.0f, 0.0f,
		texScale.z, 0.0f,
		texScale.z, texScale.y,
		0.0f, texScale.y,

		// top
		0.0f, 0.0f,
		texScale.x, 0.0f,
		texScale.x, texScale.z,
		0.0f, texScale.z,

		// bottom
		0.0f, 0.0f,
		texScale.x, 0.0f,
		texScale.x, texScale.z,
		0.0f, texScale.z
	};

	tess.indices = std::vector<uint32_t>{
		0,1,2,0,2,3,
		4,5,6,4,6,7,
		
		8,9,10,8,10,11,
		12,13,14,12,14,15,
		
		16,17,18,16,18,19,
		20,21,22,20,22,23
	};
	
	return tess;
}

// Torus
// can be moved around by center, but the normal to the torus plane is always (0, 0, 1)
Tessellation Tessellation::genTorus(const Vec3 &center, float majorRadius, float minorRadius, uint32_t majorSteps, uint32_t minorSteps) {
	Tessellation tess{};

	for (uint32_t x = 0; x <= majorSteps; x++) {
		const float phi = (2.0f * PI * x) / majorSteps;
		for (uint32_t y = 0; y <= minorSteps; y++) {
			const float theta = (2.0f * PI * y) / minorSteps;

			const Vec3 vertex{(majorRadius + minorRadius*std::cos(theta))*std::cos(phi),
					   (majorRadius + minorRadius*std::cos(theta))*std::sin(phi),
					   minorRadius * std::sin(theta)};
			const Vec3 normal{Vec3::normalize(vertex - Vec3{majorRadius*std::cos(phi), majorRadius*std::sin(phi), 0})};
			// select tangent in toroidal direction
			const Vec3 tangent{-majorRadius*std::sin(phi), majorRadius*std::cos(phi), 0};
			const Vec2 texture{static_cast<float>(x)/static_cast<float>(majorSteps),
                         static_cast<float>(y)/static_cast<float>(minorSteps)};


			tess.vertices.push_back(vertex.x + center.x);
			tess.vertices.push_back(vertex.y + center.y);
			tess.vertices.push_back(vertex.z + center.z);

			tess.normals.push_back(normal.x);
			tess.normals.push_back(normal.y);
			tess.normals.push_back(normal.z);

			tess.tangents.push_back(tangent.x);
			tess.tangents.push_back(tangent.y);
			tess.tangents.push_back(tangent.z);

			tess.texCoords.push_back(texture.x);
			tess.texCoords.push_back(texture.y);
		}
	}

	for (uint32_t x = 0; x < majorSteps; x++) {
		for (uint32_t y = 0; y < minorSteps; y++) {
			// push 2 triangles per point
			tess.indices.push_back((x+0)*(minorSteps+1) + (y+0));
			tess.indices.push_back((x+1)*(minorSteps+1) + (y+0));
			tess.indices.push_back((x+1)*(minorSteps+1) + (y+1));

			tess.indices.push_back((x+0)*(minorSteps+1) + (y+0));
			tess.indices.push_back((x+1)*(minorSteps+1) + (y+1));
			tess.indices.push_back((x+0)*(minorSteps+1) + (y+1));
		}
	}

	return tess;
}


Tessellation::ShadowVolumeMesh Tessellation::createShadowVolumeMesh(float weldTolerance) const {
  return createShadowVolumeMesh(vertices,indices,ShadowBoundaryMode::RequireClosed,weldTolerance);
}

Tessellation::ShadowVolumeMesh Tessellation::createShadowVolumeMesh(const std::vector<float>& vertices,
  const std::vector<uint32_t>& indices, ShadowBoundaryMode boundaryMode, float weldTolerance) {
  if (!std::isfinite(weldTolerance) || weldTolerance <= 0 ||
      vertices.size()%3 != 0 || indices.empty() || indices.size()%3 != 0 ||
      indices.size() > std::numeric_limits<uint32_t>::max())
    throw std::invalid_argument("Invalid shadow mesh or weld tolerance");

  using Cell = std::array<int64_t,3>;
  std::map<Cell,std::vector<uint32_t>> cells;
  std::vector<Vec3> positions;
  std::vector<uint32_t> welded;
  const float toleranceSquared = weldTolerance*weldTolerance;
  for (std::size_t i=0; i<vertices.size(); i+=3) {
    const Vec3 p{vertices[i],vertices[i+1],vertices[i+2]};
    Cell cell{};
    for (int axis=0; axis<3; ++axis) {
      const double coordinate = std::floor(double(p[axis])/weldTolerance);
      if (!std::isfinite(coordinate) || std::abs(coordinate) > 9e15)
        throw std::invalid_argument("Shadow mesh position outside welding range");
      cell[axis] = int64_t(coordinate);
    }
    uint32_t match = uint32_t(positions.size());
    // Check neighboring cells as well, so a seam on a cell boundary still welds.
    for (int z=-1; z<=1; ++z) for (int y=-1; y<=1; ++y) for (int x=-1; x<=1; ++x) {
      const auto found = cells.find({cell[0]+x,cell[1]+y,cell[2]+z});
      if (found == cells.end()) continue;
      for (uint32_t candidate : found->second)
        if ((positions[candidate]-p).sqlength() <= toleranceSquared && candidate < match)
          match = candidate;
    }
    if (match == positions.size()) {
      positions.push_back(p);
      cells[cell].push_back(match);
    }
    welded.push_back(match);
  }

  ShadowVolumeMesh result;
  struct Edge { uint32_t a, b, va, vb, otherA{0}, otherB{0}; bool paired{false}; };
  std::map<std::pair<uint32_t,uint32_t>,Edge> edges;
  for (std::size_t i=0; i<indices.size(); i+=3) {
    std::array<uint32_t,3> face{};
    for (int j=0; j<3; ++j) {
      if (indices[i+j] >= welded.size()) throw std::invalid_argument("Invalid shadow mesh index");
      face[j] = welded[indices[i+j]];
    }
    if (face[0]==face[1] || face[1]==face[2] || face[2]==face[0]) continue;
    const Vec3 a=positions[face[0]], b=positions[face[1]], c=positions[face[2]];
    const Vec3 normal=Vec3::cross(b-a,c-a);
    if (!std::isfinite(normal.sqlength()) || normal.sqlength() <= toleranceSquared*toleranceSquared)
      throw std::invalid_argument("Degenerate shadow mesh face");
    const uint32_t base=uint32_t(result.vertices.size());
    for (uint32_t index : face)
      result.vertices.push_back({positions[index],Vec3::normalize(normal),(a+b+c)/3.0f});
    result.indices.insert(result.indices.end(),{base,base+1,base+2});
    for (uint32_t j=0; j<3; ++j) {
      const uint32_t next=(j+1)%3, v0=face[j], v1=face[next];
      const auto key=std::make_pair(std::min(v0,v1),std::max(v0,v1));
      auto [entry,inserted]=edges.emplace(key,Edge{v0,v1,base+j,base+next});
      if (!inserted) {
        Edge& edge=entry->second;
        if (edge.paired || edge.a!=v1 || edge.b!=v0)
          throw std::invalid_argument("Shadow mesh is non-manifold or inconsistently wound");
        edge.otherA=base+next;
        edge.otherB=base+j;
        edge.paired=true;
      }
    }
  }
  if (result.indices.empty()) throw std::invalid_argument("Empty shadow mesh after welding");
  result.surfaceIndexCount=result.indices.size();
  for (const auto& [key,edge] : edges) {
    if (!edge.paired) {
      if (boundaryMode==ShadowBoundaryMode::RequireClosed)
        throw std::invalid_argument("Shadow mesh has an open boundary");
      ++result.openEdgeCount;
      continue;
    }
    // Opposite orientation to both surface boundaries; initially all four
    // positions coincide in pairs. Extrusion opens only silhouette quads.
    result.indices.insert(result.indices.end(),{
      edge.vb,edge.va,edge.otherA, edge.vb,edge.otherA,edge.otherB});
  }
  return result;
}

Tessellation Tessellation::unpack() const {
  Tessellation t;

  uint32_t i = 0;
  for (uint32_t index : indices) {
    t.indices.push_back(i++);
    for (uint32_t component=0; component<3; component++) {
      t.vertices.push_back(vertices[index*3+component]);
      t.normals.push_back(normals[index*3+component]);
      t.tangents.push_back(tangents[index*3+component]);
    }
    for (uint32_t component=0; component<2; component++) {
      t.texCoords.push_back(texCoords[index*2+component]);
    }
  }

  return t;
}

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
