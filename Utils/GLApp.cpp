#include "GLApp.h"
#include <filesystem>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>


#ifndef __EMSCRIPTEN__
GLApp* GLApp::staticAppPtr = nullptr;
#endif
GLAppKeyTranslator GLApp::keyTranslator;

GLApp::GLApp(uint32_t w, uint32_t h, uint32_t s,
             const std::string& title,
             bool fpsCounter, bool sync,
             bool exactPixels,
             const std::vector<std::string>& args) :
#ifdef __EMSCRIPTEN__
  glEnv{w,h,s,title,fpsCounter,sync,exactPixels,3,0,true,},
#else
  glEnv{w,h,s,title,fpsCounter,sync,exactPixels,4,1,true},
#endif
  p{},
  mv{},
  mvi{},
  lightPos{},
  simpleProg{GLProgram::createFromString(
     "uniform mat4 MVP;\n"
     "in vec3 vPos;\n"
     "in vec4 vColor;\n"
     "out vec4 color;\n"
     "void main() {\n"
     "    gl_Position = MVP * vec4(vPos, 1.0);\n"
     "    color = vColor;\n"
     "}\n",
     "in vec4 color;\n"
     "out vec4 FragColor;\n"
     "void main() {\n"
     "    FragColor = color;\n"
     "}\n","",false,true)},
  simplePointProg{GLProgram::createFromString(
     "uniform mat4 MVP;\n"
     "#ifdef WEBGL\n"
     "uniform float pointSize;\n"
     "#endif\n"
     "in vec3 vPos;\n"
     "in vec4 vColor;\n"
     "out vec4 color;\n"
     "void main() {\n"
     "    gl_Position = MVP * vec4(vPos, 1.0);\n"
     "    #ifdef WEBGL\n"
     "    gl_PointSize = pointSize;\n"
     "    #endif\n"
     "    color = vColor;\n"
     "}\n",
     "in vec4 color;\n"
     "out vec4 FragColor;\n"
     "void main() {\n"
     "    FragColor = color;\n"
     "}\n","",false,true)},
  simpleSpriteProg{GLProgram::createFromString(
     "uniform mat4 MVP;\n"
     "#ifdef WEBGL\n"
     "uniform float pointSize;\n"
     "#endif\n"
     "in vec3 vPos;\n"
     "in vec4 vColor;\n"
     "out vec4 color;\n"
     "void main() {\n"
     "    gl_Position = MVP * vec4(vPos, 1.0);\n"
     "    #ifdef WEBGL\n"
     "    gl_PointSize = pointSize;\n"
     "    #endif\n"
     "    color = vColor;\n"
     "}\n",
     "uniform sampler2D pointSprite;\n"
     "in vec4 color;\n"
     "out vec4 FragColor;\n"
     "void main() {\n"
     "    FragColor = color*texture(pointSprite, gl_PointCoord);\n"
     "}\n","",false,true)},
  simpleHLSpriteProg{GLProgram::createFromString(
     "uniform mat4 MVP;\n"
     "#ifdef WEBGL\n"
     "uniform float pointSize;\n"
     "#endif\n"
     "in vec3 vPos;\n"
     "in vec4 vColor;\n"
     "out vec4 color;\n"
     "void main() {\n"
     "    gl_Position = MVP * vec4(vPos, 1.0);\n"
     "    #ifdef WEBGL\n"
     "    gl_PointSize = pointSize;\n"
     "    #endif\n"
     "    color = vColor;\n"
     "}\n",
     "uniform sampler2D pointSprite;\n"
     "uniform sampler2D pointSpriteHighlight;\n"
     "in vec4 color;\n"
     "out vec4 FragColor;\n"
     "void main() {\n"
     "    FragColor = color*texture(pointSprite, gl_PointCoord)+texture(pointSpriteHighlight, gl_PointCoord);\n"
     "}\n","",false,true)},
  simpleTexProg{GLProgram::createFromString(
     "uniform mat4 MVP;\n"
     "in vec3 vPos;\n"
     "in vec2 vTexCoords;\n"
     "out vec4 color;\n"
     "out vec2 texCoords;\n"
     "void main() {\n"
     "    gl_Position = MVP * vec4(vPos, 1.0);\n"
     "    texCoords = vTexCoords;\n"
     "}\n",
     "uniform sampler2D raster;\n"
     "in vec2 texCoords;\n"
     "out vec4 FragColor;\n"
     "void main() {\n"
     "    FragColor = texture(raster, texCoords);\n"
     "}\n","",false,true)},
  simpleLightProg{GLProgram::createFromString(
     "uniform mat4 MVP;\n"
     "uniform mat4 MV;\n"
     "uniform mat4 MVit;\n"
     "in vec3 vPos;\n"
     "in vec4 vColor;\n"
     "in vec3 vNormal;\n"
     "out vec4 color;\n"
     "out vec3 normal;\n"
     "out vec3 pos;\n"
     "void main() {\n"
     "    gl_Position = MVP * vec4(vPos, 1.0);\n"
     "    pos = (MV * vec4(vPos, 1.0)).xyz;\n"
     "    color = vColor;\n"
     "    normal = (MVit * vec4(vNormal, 0.0)).xyz;\n"
     "}\n",
     "in vec4 color;\n"
     "in vec3 pos;\n"
     "in vec3 normal;\n"
     "uniform vec3 lightPos;\n"
     "out vec4 FragColor;\n"
     "void main() {\n"
     "    vec3 nnormal = normalize(normal);"
     "    vec3 nlightDir = normalize(lightPos-pos);"
     "    float diffuse = max(dot(nlightDir,nnormal), 0.0);"
     "    vec3 viewDir = normalize(-pos);"
     "    vec3 reflectDir = reflect(-nlightDir, nnormal);"
     "    float specular = pow(max(dot(reflectDir, viewDir), 0.0), 8.0);"
     "    vec3 ambient = 0.2 * color.rgb;"
     "    FragColor = vec4(ambient + diffuse * color.rgb + vec3(specular), color.a);\n"
     "}\n","",false,true)},
  simpleArray{},
  simpleVb{GL_ARRAY_BUFFER},
  raster{GL_LINEAR, GL_LINEAR,GL_CLAMP_TO_EDGE,GL_CLAMP_TO_EDGE},
  pointSprite{GL_LINEAR, GL_LINEAR,GL_CLAMP_TO_EDGE,GL_CLAMP_TO_EDGE},
  pointSpriteHighlight{GL_LINEAR, GL_LINEAR,GL_CLAMP_TO_EDGE,GL_CLAMP_TO_EDGE},
  resumeTime{0},
  animationActive{true}
{
  setInteractionCallbacks();
  resetPointTexture();
  
  // setup a minimal shader and buffer
  shaderUpdate();

#ifdef __EMSCRIPTEN__
  startTime = emscripten_performance_now()/1000.0;
#else
  startTime = glfwGetTime();
#endif
  const Dimensions dim = glEnv.getFramebufferSize();
  GL(glViewport(0, 0, GLsizei(dim.width), GLsizei(dim.height)));

  initScript(args);
}

GLApp::~GLApp() {
}

void GLApp::setInteractionCallbacks() {
  keyTranslator.clear();
  if (interaction) {
#ifdef __EMSCRIPTEN__
    glEnv.setMouseCallbacks(cursorPositionCallback,
                            mouseButtonUpCallback,
                            mouseButtonDownCallback,
                            scrollCallback,
                            touchStartCallback,
                            touchEndCallback,
                            touchMoveCallback,
                            this);
    glEnv.setKeyCallback(keyCallback, this);
    glEnv.setResizeCallback(sizeCallback, this);
#else
    staticAppPtr = this;
    glEnv.setMouseCallbacks(cursorPositionCallback,
                            mouseButtonCallback,
                            scrollCallback);
    glEnv.setKeyCallbacks(keyCallback, keyCharCallback);
    glEnv.setResizeCallback(sizeCallback);
#endif
  } else {
#ifdef __EMSCRIPTEN__
    glEnv.setMouseCallbacks(nullptr, nullptr, nullptr, nullptr,
                            nullptr, nullptr, nullptr, this);
    glEnv.setKeyCallback(nullptr, this);
#else
    glEnv.setMouseCallbacks(nullptr, nullptr, nullptr);
    glEnv.setKeyCallbacks(nullptr, nullptr);
#endif
  }
}

void GLApp::setPointTexture(const Image& shape) {
  setPointTexture(shape.data, shape.width, shape.height, shape.componentCount);
}

void GLApp::setPointHighlightTexture(const Image& shape) {
  pointSpriteHighlight.setData(shape.data, shape.width, shape.height, shape.componentCount);
}

void GLApp::setPointTexture(const std::vector<uint8_t>& shape, uint32_t x, 
                            uint32_t y, uint8_t components) {
  pointSprite.setData(shape, x, y, components);
}

void GLApp::resetPointTexture(uint32_t resolution) {
  std::vector<uint8_t> disk(resolution*resolution*4);
  const Vec2 center{0.0f,0.0f};
  for (size_t y = 0;y<resolution;++y) {
    for (size_t x = 0;x<resolution;++x) {
      const Vec2 normPos{2.0f*x/float(resolution)-1.0f, 2.0f*y/float(resolution)-1.0f};
      const uint8_t dist = uint8_t(std::max<int16_t>(0, int16_t((1.0f-(center - normPos).length()) * 255))); 
      disk[4*(x+y*resolution)+0] = 255;
      disk[4*(x+y*resolution)+1] = 255;
      disk[4*(x+y*resolution)+2] = 255;
      disk[4*(x+y*resolution)+3] = dist;
    }
  }
  setPointTexture(disk, resolution, resolution, 4);
}

void GLApp::resetPointHighlightTexture() {
  Image i{0,0};
  setPointHighlightTexture(i);
}

void GLApp::processScript() {
  if (scriptRunning) {
    CommandResultCode result = interpreter.runBatch();

    if (result == CommandResultCode::success) {
    } else if (result == CommandResultCode::triggerLoop) {
    } else if (result == CommandResultCode::waitingNoop) {
    } else if (result == CommandResultCode::finished) {
      scriptRunning = false;
    } else {
      std::cerr << "Scripting Error: " << result << " in line " << interpreter.getLastInstructionIndex()+1 << "\n";
      scriptRunning = false;
    }
  }
}
void GLApp::mainLoop() {
#ifdef __EMSCRIPTEN__
  processScript();
  if (animationActive) {
    animate(emscripten_performance_now()/1000.0-startTime);
  }
  glEnv.beginOfFrame();
  GL(glClearColor(background.x,background.y,background.z,background.w));
  GL(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
  draw();
  glEnv.endOfFrame();
#else
  do {
    processScript();
    if (animationActive) {
      animate(glfwGetTime()-startTime);
    }
    glEnv.beginOfFrame();
    GL(glClearColor(background.x,background.y,background.z,background.w));
    GL(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
    draw();
    glEnv.endOfFrame();
  } while (!glEnv.shouldClose());
#endif
}

void GLApp::setAnimation(bool animationActive) {
  if (this->animationActive && !animationActive) {
#ifdef __EMSCRIPTEN__
    resumeTime = emscripten_performance_now()/1000.0;
#else
    resumeTime = glfwGetTime();
#endif
  }

  if (!this->animationActive && animationActive) {
    if (resumeTime == 0) {
#ifdef __EMSCRIPTEN__
      startTime = emscripten_performance_now()/1000.0;
#else
      startTime = glfwGetTime();
#endif
    } else {
#ifdef __EMSCRIPTEN__
      startTime += emscripten_performance_now()/1000.0-resumeTime;
#else
      startTime += glfwGetTime()-resumeTime;
#endif
    }
  }

  this->animationActive = animationActive;
}

float GLApp::getAspect() const {
  const Dimensions d = glEnv.getWindowSize();
  return float(d.width)/float(d.height);
}

bool GLApp::getAnimation() const {
  return animationActive;
}

void GLApp::resetAnimation() {
#ifdef __EMSCRIPTEN__
  startTime = emscripten_performance_now()/1000.0;
#else
  startTime = glfwGetTime();
#endif
  resumeTime = 0;
  animate(0);
}

void GLApp::run() {
  init();
  reset();
  const Dimensions winDim = glEnv.getWindowSize();
  const Dimensions fbDim  = glEnv.getFramebufferSize();

  resize(winDim, fbDim); // GLsizei(dim.width), GLsizei(dim.height));

#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop_arg(mainLoopWrapper, this, 0, 1);
  glEnv.setSync(glEnv.getSync());
#else
  mainLoop();
#endif
}
 
bool GLApp::isFocused() const {
#ifdef __EMSCRIPTEN__
  return EM_ASM_INT({ return document.hasFocus(); }) != 0;
#else
  GLFWwindow* window = glfwGetCurrentContext();
  return window && glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
#endif
}

void GLApp::resize(const Dimensions winDim, const Dimensions fbDim) {
  GL(glViewport(0, 0, GLsizei(fbDim.width), GLsizei(fbDim.height)));
}

void GLApp::setCallbacks(std::function<void(double)> fpsCallback,
                  std::function<void(const std::string&)> messageCallback) {
  glEnv.setFpsCallback(fpsCallback);
  this->messageCallback = messageCallback;
}

void GLApp::closeWindow() {
  glEnv.setClose();
}

void GLApp::triangulate(const Vec3& p0,
                        const Vec3& p1, const Vec4& c1,
                        const Vec3& p2, const Vec4& c2,
                        const Vec3& p3,
                        float lineThickness,
                        std::vector<float>& trisData) {

  const Dimensions dim{ glEnv.getFramebufferSize() };
  const float halfLineThickness = lineThickness * 0.5f;
  const float ndcPerPixelX = 2.0f / float(dim.width);
  const float ndcPerPixelY = 2.0f / float(dim.height);

  const auto toPixelDirection = [&](const Vec3& a, const Vec3& b) {
    return Vec3{(b.x-a.x) / ndcPerPixelX,
                (b.y-a.y) / ndcPerPixelY,
                0.0f};
  };

  const auto perpendicular = [](const Vec3& direction) {
    const Vec3 normalizedDirection = Vec3::normalize(direction);
    return Vec3{-normalizedDirection.y, normalizedDirection.x, 0.0f};
  };

  const Vec3 cPerp = perpendicular(toPixelDirection(p1, p2));
  Vec3 pPerp = perpendicular(toPixelDirection(p0, p1));
  Vec3 nPerp = perpendicular(toPixelDirection(p2, p3));

  if (pPerp.sqlength() == 0.0f) pPerp = cPerp;
  if (nPerp.sqlength() == 0.0f) nPerp = cPerp;

  const auto miterOffset = [&](const Vec3& aPerp, const Vec3& bPerp) {
    Vec3 miter = Vec3::normalize(aPerp + bPerp);
    if (miter.sqlength() == 0.0f) miter = bPerp;

    const float denom = Vec3::dot(miter, bPerp);
    if (denom < 0.2f) {
      return bPerp * halfLineThickness;
    }

    const float miterLength = std::min(halfLineThickness / denom,
                                       halfLineThickness * 4.0f);
    return miter * miterLength;
  };

  const auto toNdcOffset = [&](const Vec3& pixelOffset) {
    return Vec3{pixelOffset.x * ndcPerPixelX,
                pixelOffset.y * ndcPerPixelY,
                0.0f};
  };

  const Vec3 pSep = toNdcOffset(miterOffset(pPerp, cPerp));
  const Vec3 nSep = toNdcOffset(miterOffset(nPerp, cPerp));

  trisData.push_back(p1[0]+pSep[0]); trisData.push_back(p1[1]+pSep[1]);trisData.push_back(p1[2]+pSep[2]);
  trisData.push_back(c1[0]);trisData.push_back(c1[1]); trisData.push_back(c1[2]); trisData.push_back(c1[3]);

  trisData.push_back(p2[0]+nSep[0]); trisData.push_back(p2[1]+nSep[1]);trisData.push_back(p2[2]+nSep[2]);
  trisData.push_back(c2[0]);trisData.push_back(c2[1]); trisData.push_back(c2[2]); trisData.push_back(c2[3]);

  trisData.push_back(p1[0]-pSep[0]); trisData.push_back(p1[1]-pSep[1]);trisData.push_back(p1[2]-pSep[2]);
  trisData.push_back(c1[0]);trisData.push_back(c1[1]); trisData.push_back(c1[2]); trisData.push_back(c1[3]);

  trisData.push_back(p2[0]+nSep[0]); trisData.push_back(p2[1]+nSep[1]);trisData.push_back(p2[2]+nSep[2]);
  trisData.push_back(c2[0]);trisData.push_back(c2[1]); trisData.push_back(c2[2]); trisData.push_back(c2[3]);

  trisData.push_back(p2[0]-nSep[0]); trisData.push_back(p2[1]-nSep[1]);trisData.push_back(p2[2]-nSep[2]);
  trisData.push_back(c2[0]);trisData.push_back(c2[1]); trisData.push_back(c2[2]); trisData.push_back(c2[3]);

  trisData.push_back(p1[0]-pSep[0]); trisData.push_back(p1[1]-pSep[1]);trisData.push_back(p1[2]-pSep[2]);
  trisData.push_back(c1[0]);trisData.push_back(c1[1]); trisData.push_back(c1[2]); trisData.push_back(c1[3]);
}


void GLApp::drawLines(const std::vector<float>& data, LineDrawType t, float lineThickness) {
  shaderUpdate();
  
  simpleProg.enable();
  simpleArray.bind();

  if (lineThickness > 1.0f) {
    std::vector<float> trisData;
    const Mat4 mvp = p * mv;

    struct ClippedLine {
      Vec4 a;
      Vec4 b;
      float aT;
      float bT;
    };

    const auto toClip = [&](const Vec3& point) {
      return mvp * Vec4{point, 1.0f};
    };

    const auto clipDistance = [](const Vec4& point, const uint8_t plane) {
      switch (plane) {
        case 0: return point.x + point.w;
        case 1: return -point.x + point.w;
        case 2: return point.y + point.w;
        case 3: return -point.y + point.w;
        case 4: return point.z + point.w;
        default: return -point.z + point.w;
      }
    };

    const auto lerpClip = [](const Vec4& a, const Vec4& b, const float t) {
      return a + (b-a) * t;
    };

    const auto lerpColor = [](const Vec4& a, const Vec4& b, const float t) {
      return a + (b-a) * t;
    };

    const auto clipLine = [&](const Vec4& a, const Vec4& b) -> std::optional<ClippedLine> {
      float aT = 0.0f;
      float bT = 1.0f;

      for (uint8_t plane = 0; plane < 6; ++plane) {
        const float aDist = clipDistance(a, plane);
        const float bDist = clipDistance(b, plane);

        if (aDist < 0.0f && bDist < 0.0f) {
          return {};
        }

        if (aDist >= 0.0f && bDist >= 0.0f) {
          continue;
        }

        const float t = aDist / (aDist-bDist);
        if (aDist < 0.0f) {
          aT = std::max(aT, t);
        } else {
          bT = std::min(bT, t);
        }

        if (aT > bT) {
          return {};
        }
      }

      return ClippedLine{lerpClip(a, b, aT), lerpClip(a, b, bT), aT, bT};
    };

    const auto toNdc = [](const Vec4& clip) {
      const float invW = 1.0f / clip.w;
      return Vec3{clip.x * invW, clip.y * invW, clip.z * invW};
    };

    const auto previousSupportNdc = [&](const Vec4& p0Clip, const Vec4& p1Clip) {
      const std::optional<ClippedLine> clipped = clipLine(p0Clip, p1Clip);
      return clipped ? toNdc(clipped->a) : toNdc(p1Clip);
    };

    const auto nextSupportNdc = [&](const Vec4& p2Clip, const Vec4& p3Clip) {
      const std::optional<ClippedLine> clipped = clipLine(p2Clip, p3Clip);
      return clipped ? toNdc(clipped->b) : toNdc(p2Clip);
    };

    const auto addSegment = [&](const Vec3& p0,
                                const Vec3& p1, const Vec4& c1,
                                const Vec3& p2, const Vec4& c2,
                                const Vec3& p3) {
      const Vec4 p0Clip = toClip(p0);
      const Vec4 p1Clip = toClip(p1);
      const Vec4 p2Clip = toClip(p2);
      const Vec4 p3Clip = toClip(p3);
      const std::optional<ClippedLine> clipped = clipLine(p1Clip, p2Clip);
      if (!clipped) return;

      const Vec3 p1Ndc = toNdc(clipped->a);
      const Vec3 p2Ndc = toNdc(clipped->b);
      const Vec3 p0Ndc = clipped->aT > 0.0f ? p1Ndc : previousSupportNdc(p0Clip, p1Clip);
      const Vec3 p3Ndc = clipped->bT < 1.0f ? p2Ndc : nextSupportNdc(p2Clip, p3Clip);
      const Vec4 c1Clipped = lerpColor(c1, c2, clipped->aT);
      const Vec4 c2Clipped = lerpColor(c1, c2, clipped->bT);

      triangulate(p0Ndc, p1Ndc, c1Clipped, p2Ndc, c2Clipped, p3Ndc,
                  lineThickness, trisData);
    };
    
    switch (t) {
      case LineDrawType::LIST :
        for (size_t i = 0;i<data.size()/7;i+=2) {
                    
          const size_t i1 = i;
          const size_t i2 = i+1;

          const Vec3 p1{data[i1*7+0],data[i1*7+1],data[i1*7+2]};
          const Vec4 c1{data[i1*7+3],data[i1*7+4],data[i1*7+5],data[i1*7+6]};
          const Vec3 p2{data[i2*7+0],data[i2*7+1],data[i2*7+2]};
          const Vec4 c2{data[i2*7+3],data[i2*7+4],data[i2*7+5],data[i2*7+6]};

          Vec3 p0{p1};
          Vec3 p3{p2};
          
          if (i1 >= 2 && p1[0] == data[(i1-1)*7+0] && p1[1] == data[(i1-1)*7+1] && p1[2] == data[(i1-1)*7+2]) {
            const size_t i0 = i-2;
            p0 = Vec3{data[i0*7+0],data[i0*7+1],data[i0*7+2]};
          }

          if (i2+2 < data.size()/7 && p2[0] == data[(i2+1)*7+0] && p2[1] == data[(i2+1)*7+1] && p2[2] == data[(i2+1)*7+2]) {
            const size_t i3 = i+2;
            p3 = Vec3{data[i3*7+0],data[i3*7+1],data[i3*7+2]};
          }

          addSegment(p0, p1, c1, p2, c2, p3);
        }
        break;
      case LineDrawType::STRIP :
        for (size_t i = 0;i<(data.size()/7)-1;++i) {
          
          const size_t i0 = (i==0) ? 0 : i-1;
          const size_t i1 = i;
          const size_t i2 = i+1;
          const size_t i3 = (i==(data.size()/7)-2) ? i2 : i2+1;
          
          const Vec3 p0{data[i0*7+0],data[i0*7+1],data[i0*7+2]};
          const Vec3 p1{data[i1*7+0],data[i1*7+1],data[i1*7+2]};
          const Vec4 c1{data[i1*7+3],data[i1*7+4],data[i1*7+5],data[i1*7+6]};
          const Vec3 p2{data[i2*7+0],data[i2*7+1],data[i2*7+2]};
          const Vec4 c2{data[i2*7+3],data[i2*7+4],data[i2*7+5],data[i2*7+6]};
          const Vec3 p3{data[i3*7+0],data[i3*7+1],data[i3*7+2]};

          addSegment(p0, p1, c1, p2, c2, p3);
        }
        break;
      case LineDrawType::LOOP :
        for (size_t i = 0;i<data.size()/7;++i) {

          const size_t i0 = ((i==0) ? data.size()/7-1 : i-1) % (data.size()/7);
          const size_t i1 = (i) % (data.size()/7);
          const size_t i2 = (i+1) % (data.size()/7);
          const size_t i3 = ((i==(data.size()/7)-2) ? 0 : i2+1) % (data.size()/7);

          const Vec3 p0{data[i0*7+0],data[i0*7+1],data[i0*7+2]};
          const Vec3 p1{data[i1*7+0],data[i1*7+1],data[i1*7+2]};
          const Vec4 c1{data[i1*7+3],data[i1*7+4],data[i1*7+5],data[i1*7+6]};
          const Vec3 p2{data[i2*7+0],data[i2*7+1],data[i2*7+2]};
          const Vec4 c2{data[i2*7+3],data[i2*7+4],data[i2*7+5],data[i2*7+6]};
          const Vec3 p3{data[i3*7+0],data[i3*7+1],data[i3*7+2]};

          addSegment(p0, p1, c1, p2, c2, p3);
        }
        break;
    }
#ifndef __EMSCRIPTEN__
    GL(glPolygonMode( GL_FRONT_AND_BACK, GL_FILL ));
#endif
    simpleProg.setUniform("MVP", Mat4{});
    simpleVb.setData(trisData,7,GL_DYNAMIC_DRAW);
    simpleArray.connectVertexAttrib(simpleVb, simpleProg, "vPos", 3);
    simpleArray.connectVertexAttrib(simpleVb, simpleProg, "vColor", 4, 3);

    GL(glDrawArrays(GL_TRIANGLES, 0, GLsizei(trisData.size()/7)));
    simpleProg.setUniform("MVP", p*mv);
  } else {
    simpleVb.setData(data,7,GL_DYNAMIC_DRAW);
    simpleArray.connectVertexAttrib(simpleVb, simpleProg, "vPos", 3);
    simpleArray.connectVertexAttrib(simpleVb, simpleProg, "vColor", 4, 3);
    switch (t) {
      case LineDrawType::LIST :
        GL(glDrawArrays(GL_LINES, 0, GLsizei(data.size()/7)));
        break;
      case LineDrawType::STRIP :
        GL(glDrawArrays(GL_LINE_STRIP, 0, GLsizei(data.size()/7)));
        break;
      case LineDrawType::LOOP :
        GL(glDrawArrays(GL_LINE_LOOP, 0, GLsizei(data.size()/7)));
        break;
    }
  }
}

void GLApp::drawPoints(const std::vector<float>& data, float pointSize, bool useTex) {
  shaderUpdate();
  
  if (useTex) {
    if (pointSpriteHighlight.getHeight() > 0) {
      simpleHLSpriteProg.enable();
#ifdef __EMSCRIPTEN__
      simpleHLSpriteProg.setUniform("pointSize", pointSize);
#else
      GL(glPointSize(pointSize));
#endif
      simpleHLSpriteProg.setTexture("pointSprite", pointSprite, 0);
      simpleHLSpriteProg.setTexture("pointSpriteHighlight", pointSpriteHighlight, 1);
      simpleVb.setData(data,7,GL_DYNAMIC_DRAW);
      simpleArray.bind();
      simpleArray.connectVertexAttrib(simpleVb, simpleHLSpriteProg, "vPos", 3);
      simpleArray.connectVertexAttrib(simpleVb, simpleHLSpriteProg, "vColor", 4, 3);
    } else {
      simpleSpriteProg.enable();
#ifdef __EMSCRIPTEN__
      simpleSpriteProg.setUniform("pointSize", pointSize);
#else
      GL(glPointSize(pointSize));
#endif
      simpleSpriteProg.setTexture("pointSprite", pointSprite, 0);
      simpleVb.setData(data,7,GL_DYNAMIC_DRAW);
      simpleArray.bind();
      simpleArray.connectVertexAttrib(simpleVb, simpleSpriteProg, "vPos", 3);
      simpleArray.connectVertexAttrib(simpleVb, simpleSpriteProg, "vColor", 4, 3);
    }
    
  } else {
    simplePointProg.enable();
#ifdef __EMSCRIPTEN__
    simpleSpriteProg.setUniform("pointSize", pointSize);
#else
    GL(glPointSize(pointSize));
#endif
    simpleVb.setData(data,7,GL_DYNAMIC_DRAW);
    simpleArray.bind();
    simpleArray.connectVertexAttrib(simpleVb, simplePointProg, "vPos", 3);
    simpleArray.connectVertexAttrib(simpleVb, simplePointProg, "vColor", 4, 3);
  }

  GL(glDrawArrays(GL_POINTS, 0, GLsizei(data.size()/7)));
}

void GLApp::redrawTriangles(bool wireframe) {
  shaderUpdate();

  if (lastLighting) {
    simpleLightProg.enable();
    simpleArray.bind();
    simpleArray.connectVertexAttrib(simpleVb, simpleLightProg, "vPos", 3);
    simpleArray.connectVertexAttrib(simpleVb, simpleLightProg, "vColor", 4, 3);
    simpleArray.connectVertexAttrib(simpleVb, simpleLightProg, "vNormal", 3, 7);
  } else {
    simpleProg.enable();
    simpleArray.bind();
    simpleArray.connectVertexAttrib(simpleVb, simpleProg, "vPos", 3);
    simpleArray.connectVertexAttrib(simpleVb, simpleProg, "vColor", 4, 3);
  }

  redrawTriangleArrays(wireframe);
}

void GLApp::redrawTriangles(bool wireframe, const GLProgram& program) {
  shaderUpdate();

  program.enable();
  simpleArray.bind();
  simpleArray.connectVertexAttrib(simpleVb, program, "vPos", 3);
  simpleArray.connectVertexAttrib(simpleVb, program, "vColor", 4, 3);
  if (lastLighting) {
    simpleArray.connectVertexAttrib(simpleVb, program, "vNormal", 3, 7);
  }

  redrawTriangleArrays(wireframe);
}

void GLApp::redrawTriangleArrays(bool wireframe) {
  switch (lastTrisType) {
    case TrisDrawType::LIST :
      if (wireframe) {
        GL(glDrawArrays(GL_LINES, 0, lastTrisCount));
      } else {
        GL(glDrawArrays(GL_TRIANGLES, 0, lastTrisCount));
      }
      break;
    case TrisDrawType::STRIP :
      GL(glDrawArrays(GL_TRIANGLE_STRIP, 0, lastTrisCount));
      break;
    case TrisDrawType::FAN :
      GL(glDrawArrays(GL_TRIANGLE_FAN, 0, lastTrisCount));
      break;
  }
}

static std::vector<float> convertTriangleFanToLines(
                                                    const std::vector<float>& fanVertices,
                                                    std::size_t compCount // floats per vertex
) {
  std::vector<float> lineVertices;

  const std::size_t totalVertices = fanVertices.size() / compCount;
  if (totalVertices < 3) return lineVertices; // Not enough for a triangle

  const float* v0 = &fanVertices[0]; // shared center vertex

  for (std::size_t i = 1; i < totalVertices - 1; ++i) {
    const float* v1 = &fanVertices[i * compCount];
    const float* v2 = &fanVertices[(i + 1) * compCount];

    // Line v0 -> v1
    lineVertices.insert(lineVertices.end(), v0, v0 + compCount);
    lineVertices.insert(lineVertices.end(), v1, v1 + compCount);

    // Line v1 -> v2
    lineVertices.insert(lineVertices.end(), v1, v1 + compCount);
    lineVertices.insert(lineVertices.end(), v2, v2 + compCount);

    // Line v2 -> v0
    lineVertices.insert(lineVertices.end(), v2, v2 + compCount);
    lineVertices.insert(lineVertices.end(), v0, v0 + compCount);
  }

  return lineVertices;
}

static std::vector<float> convertTriangleStripToLines(
                                               const std::vector<float>& stripVertices,
                                               std::size_t compCount // floats per vertex
) {
  std::vector<float> lineVertices;

  const std::size_t totalVertices = stripVertices.size() / compCount;
  if (totalVertices < 3) return lineVertices; // Not enough to form a triangle

  for (std::size_t i = 2; i < totalVertices; ++i) {
    const float* v0;
    const float* v1;
    const float* v2;

    // Determine winding order based on parity
    if ((i % 2) == 0) {
      // Even triangle: v0, v1, v2 = i-2, i-1, i
      v0 = &stripVertices[(i - 2) * compCount];
      v1 = &stripVertices[(i - 1) * compCount];
      v2 = &stripVertices[i * compCount];
    } else {
      // Odd triangle: v0, v1, v2 = i-1, i-2, i
      v0 = &stripVertices[(i - 1) * compCount];
      v1 = &stripVertices[(i - 2) * compCount];
      v2 = &stripVertices[i * compCount];
    }

    // Line v0 -> v1
    lineVertices.insert(lineVertices.end(), v0, v0 + compCount);
    lineVertices.insert(lineVertices.end(), v1, v1 + compCount);

    // Line v1 -> v2
    lineVertices.insert(lineVertices.end(), v1, v1 + compCount);
    lineVertices.insert(lineVertices.end(), v2, v2 + compCount);

    // Line v2 -> v0
    lineVertices.insert(lineVertices.end(), v2, v2 + compCount);
    lineVertices.insert(lineVertices.end(), v0, v0 + compCount);
  }
  return lineVertices;
}

static std::vector<float> convertTrianglesToLines(
                                           const std::vector<float>& triangleVertices,
                                           std::size_t compCount // number of floats per vertex
) {
  std::vector<float> lineVertices;

  const std::size_t floatsPerTriangle = 3 * compCount;

  if (triangleVertices.size() % floatsPerTriangle != 0) {
    // Not a clean set of triangles
    return lineVertices;
  }

  for (std::size_t i = 0; i < triangleVertices.size(); i += floatsPerTriangle) {
    // Extract pointers to the three full vertices
    const float* v0 = &triangleVertices[i];
    const float* v1 = &triangleVertices[i + compCount];
    const float* v2 = &triangleVertices[i + 2 * compCount];

    // Line v0 -> v1
    lineVertices.insert(lineVertices.end(), v0, v0 + compCount);
    lineVertices.insert(lineVertices.end(), v1, v1 + compCount);

    // Line v1 -> v2
    lineVertices.insert(lineVertices.end(), v1, v1 + compCount);
    lineVertices.insert(lineVertices.end(), v2, v2 + compCount);

    // Line v2 -> v0
    lineVertices.insert(lineVertices.end(), v2, v2 + compCount);
    lineVertices.insert(lineVertices.end(), v0, v0 + compCount);
  }

  return lineVertices;
}

void GLApp::drawTriangles(const std::vector<float>& data, TrisDrawType t, bool wireframe, bool lighting) {
  drawTrianglesWithProgram(data, t, wireframe, lighting,
                           lighting ? simpleLightProg : simpleProg);
}

void GLApp::drawTriangles(const std::vector<float>& data, TrisDrawType t, bool wireframe,
                          const GLProgram& program) {
  drawTrianglesWithProgram(data, t, wireframe, true, program);
}

void GLApp::drawTrianglesWithProgram(const std::vector<float>& data, TrisDrawType t,
                                     bool wireframe, bool lighting,
                                     const GLProgram& program) {
  size_t compCount = lighting ? 10 : 7;

  if (wireframe) {
    std::vector<float> lineVerts;
    switch (t) {
      case TrisDrawType::LIST:
        lineVerts = convertTrianglesToLines(data,compCount);
        break;
      case TrisDrawType::STRIP:
        lineVerts = convertTriangleStripToLines(data,compCount);
        break;
      case TrisDrawType::FAN:
        lineVerts = convertTriangleFanToLines(data,compCount);
        break;
    }

    simpleVb.setData(lineVerts,compCount,GL_DYNAMIC_DRAW);
    lastTrisCount = GLsizei(lineVerts.size()/compCount);
  } else {
    simpleVb.setData(data,compCount,GL_DYNAMIC_DRAW);
    lastTrisCount = GLsizei(data.size()/compCount);
  }
  lastLighting = lighting;
  lastTrisType = t;

  redrawTriangles(wireframe, program);
}

void GLApp::setDrawProjection(const Mat4& mat) {
  p = mat;
}

Mat4 GLApp::getDrawProjection() const {
  return p;
}

Mat4 GLApp::getDrawTransform() const {
  return mv;
}

void GLApp::setDrawTransform(const Mat4& mat) {
  mv = mat;
  mvi = Mat4::inverse(mv);
}

void GLApp::setLightPos(const Vec3& lightPos) {
  this->lightPos = lightPos;
}

Vec3 GLApp::getLightPos() const {
  return lightPos;
}

void GLApp::shaderUpdate() {
  simpleProg.enable();
  simpleProg.setUniform("MVP", p*mv);

  simplePointProg.enable();
  simplePointProg.setUniform("MVP", p*mv);

  simpleSpriteProg.enable();
  simpleSpriteProg.setUniform("MVP", p*mv);

  simpleHLSpriteProg.enable();
  simpleHLSpriteProg.setUniform("MVP", p*mv);

  simpleTexProg.enable();
  simpleTexProg.setUniform("MVP", p*mv);

  simpleLightProg.enable();
  simpleLightProg.setUniform("MVP", p*mv);
  simpleLightProg.setUniform("MV", mv);
  simpleLightProg.setUniform("MVit", mvi, true);
  simpleLightProg.setUniform("lightPos", lightPos);
}

void GLApp::setImageFilter(GLint magFilter, GLint minFilter) {
  raster.setFilter(magFilter, minFilter);
}

void GLApp::drawImage(const GLTexture2D& image, const Vec2& bl, const Vec2& tr) {
  drawImage(image,
            {bl.x,bl.y,0.0f},
            {tr.x,bl.y,0.0f},
            {bl.x,tr.y,0.0f},
            {tr.x,tr.y,0.0f});
}

void GLApp::drawImage(const Image& image, const Vec2& bl, const Vec2& tr) {
    drawImage(image,
              {bl.x,bl.y,0.0f},
              {tr.x,bl.y,0.0f},
              {bl.x,tr.y,0.0f},
              {tr.x,tr.y,0.0f});
}


void GLApp::drawImage(const GLTexture2D& image, const Vec3& bl,
                      const Vec3& br, const Vec3& tl,
                      const Vec3& tr) {

  shaderUpdate();
  
  simpleTexProg.enable();
  
  std::vector<float> data = {
    tr[0], tr[1], tr[2], 1.0f, 1.0f,
    tl[0], tl[1], tl[2], 0.0f, 1.0f,
    br[0], br[1], br[2], 1.0f, 0.0f,

    tl[0], tl[1], tl[2], 0.0f, 1.0f,
    bl[0], bl[1], bl[2], 0.0f, 0.0f,
    br[0], br[1], br[2], 1.0f, 0.0f,
  };
  
  simpleVb.setData(data,5,GL_DYNAMIC_DRAW);
  
  simpleArray.bind();
  simpleArray.connectVertexAttrib(simpleVb, simpleTexProg, "vPos", 3);
  simpleArray.connectVertexAttrib(simpleVb, simpleTexProg, "vTexCoords", 2, 3);
  simpleTexProg.setTexture("raster",image,0);

  GL(glDrawArrays(GL_TRIANGLES, 0, GLsizei(data.size()/5)));
}

void GLApp::drawImage(const Image& image, const Vec3& bl,
                      const Vec3& br, const Vec3& tl,
                      const Vec3& tr) {

  raster.setData(image.data, image.width, image.height, image.componentCount);
  drawImage(raster, bl, br, tl, tr);
}

void GLApp::drawRect(const Vec4& color, const Vec2& bl, const Vec2& tr) {
  drawRect(color,
            {bl.x,bl.y,0.0f},
            {tr.x,bl.y,0.0f},
            {bl.x,tr.y,0.0f},
            {tr.x,tr.y,0.0f});
}

void GLApp::drawRect(const Vec4& color, const Vec3& bl, const Vec3& br,
                     const Vec3& tl, const Vec3& tr) {
  drawImage(Image{color}, bl, br, tl, tr);
}

Mat4 GLApp::computeImageTransform(const Vec2ui& imageSize) const {
  const Dimensions s = glEnv.getWindowSize();
  const float ax = imageSize.x/float(s.width);
  const float ay = imageSize.y/float(s.height);
  const float m = std::max(ax,ay);
  return Mat4::scaling({ax/m, ay/m, 1.0f});
}

Mat4 GLApp::computeImageTransformFixedHeight(const Vec2ui& imageSize,
                                             float height,
                                             const Vec3& center) const {
  const Dimensions s = glEnv.getWindowSize();
  const float ax = imageSize.x/float(s.width);
  const float ay = imageSize.y/float(s.height);
  return Mat4::translation(center) * Mat4::scaling({height*ax/ay, height, 1.0f});
}

Mat4 GLApp::computeImageTransformFixedWidth(const Vec2ui& imageSize,
                                            float width,
                                            const Vec3& center) const {
  const Dimensions s = glEnv.getWindowSize();
  const float ax = imageSize.x/float(s.width);
  const float ay = imageSize.y/float(s.height);
  return Mat4::translation(center) * Mat4::scaling({width, width*ay/ax, 1.0f});
}

static std::string getScriptFilename(const std::vector<std::string>& args) {
  for (std::size_t i = 0; i + 1 < args.size(); ++i) {
    std::string key = args[i];
    std::transform(key.begin(), key.end(), key.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    if (key == "--script") {
      return args[i + 1];
    }
  }
  return "";
}

void GLApp::initScript(const std::vector<std::string>& args) {
  const std::string scriptName = getScriptFilename(args);
  if (!scriptName.empty()) {
    scriptRunning = interpreter.loadFromFile(scriptName) == CommandResultCode::success;
    interpreter.registerCommand(
                                "reset",
                                [this]() {
                                  reset();
                                }
                                );
    interpreter.registerCommand(
                                "setinteraction",
                                [this](bool enabled) {
                                  interaction = enabled;
                                  setInteractionCallbacks();
                                }
                                );
    interpreter.registerCommand(
                                "setbackground",
                                [this](float r, float g, float b, float a) {
                                  setBackground(r,g,b,a);
                                }
                                );
    interpreter.registerCommand(
                                "resize",
                                [this](int width, int height) {
                                  glEnv.setSize(width, height);
                                }
                                );
    interpreter.registerCommand(
                                "screenshot",
                                [this]() -> CommandResultCode {
                                  // make sure both front and back buffer
                                  // are updated
                                  static int needsUpdate = 2;
                                  if (needsUpdate) {
                                    needsUpdate--;
                                    return CommandResultCode::waitingNoop;
                                  } else {
                                    needsUpdate = 2;
                                  }
                                  std::filesystem::path base = logDir;
                                  static uint32_t imageCounter = 0;
                                  std::stringstream ss;
                                  ss << "screenshot-" << std::setw(6)
                                    << std::setfill('0') << imageCounter++
                                    << ".png";
                                  std::filesystem::path filePath = base / ss.str();

                                  return GLScreenshot::save(filePath.string())
                                  ? CommandResultCode::success
                                  : CommandResultCode::callbackError;
                                }
                                );
    interpreter.registerCommand(
                                "screenshot",
                                [this](std::string filename) -> CommandResultCode {
                                  // make sure both front and back buffer
                                  // are updated
                                  static int needsUpdate = 2;
                                  if (needsUpdate) {
                                    needsUpdate--;
                                    return CommandResultCode::waitingNoop;
                                  } else {
                                    needsUpdate = 2;
                                  }

                                  std::filesystem::path base = logDir;
                                  std::filesystem::path filePath = base / filename;
                                  return GLScreenshot::save(filePath.string())
                                  ? CommandResultCode::success
                                  : CommandResultCode::callbackError;
                                }
                                );

    interpreter.registerCommand(
                                "setfpswindow",
                                [this](float seconds) -> CommandResultCode {
                                  if (seconds <= 0) {
                                    return CommandResultCode::invalidArguments;
                                  }
                                  glEnv.setFPSAccumulationInterval(static_cast<double>(seconds));
                                  return CommandResultCode::success;
                                }
                                );
    interpreter.registerCommand(
                                "clearlog",
                                [this]() -> CommandResultCode {
                                  if (scriptLogFile.empty()) {
                                    return CommandResultCode::success;
                                  }
                                  std::filesystem::path base = logDir;
                                  std::filesystem::path filePath = base / scriptLogFile;
                                  std::filesystem::remove(filePath);
                                  return CommandResultCode::success;
                                }
                                );
    interpreter.registerCommand(
                                "logfile",
                                [this](std::string filename) {
                                  scriptLogFile = std::move(filename);
                                }
                                );
    interpreter.registerCommand(
                                "logtime",
                                [this]() -> CommandResultCode {
                                  auto now = std::chrono::system_clock::now();
                                  std::time_t t = std::chrono::system_clock::to_time_t(now);

                                  std::stringstream s;
#ifdef _WIN32
                                  std::tm tm_buf{};
                                  errno_t err = localtime_s(&tm_buf, &t);
                                  if (err != 0) {
                                    return CommandResultCode::callbackError;
                                  }
                                  s << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
#else
                                  s << std::put_time(std::localtime(&t), "%Y-%m-%d %H:%M:%S");
#endif
                                  if (writeScriptLog(s.str())) {
                                    return CommandResultCode::success;
                                  }
                                  return CommandResultCode::callbackError;
                                }
                                );
    interpreter.registerCommand(
                                "logfps",
                                [this]() -> CommandResultCode {
                                  static bool starNewMeasurment = true;

                                  if (starNewMeasurment) {
                                    glEnv
                                      .setFPSAccumulationInterval(glEnv.getFPSAccumulationInterval());
                                  }

                                  if (!glEnv.getFPSCounterStatus()) {
                                    if (writeScriptLog("fpsCounter disabled")) {
                                      return CommandResultCode::success;
                                    }
                                    return CommandResultCode::callbackError;
                                  }

                                  if (glEnv.getFps() == 0) {
                                    starNewMeasurment = false;
                                    return CommandResultCode::waitingNoop;
                                  }

                                  std::stringstream s;
                                  s << static_cast<int>(std::ceil(glEnv.getFps())) << " fps";
                                  if (writeScriptLog(s.str())) {
                                    starNewMeasurment = true;
                                    return CommandResultCode::success;
                                  }
                                  return CommandResultCode::callbackError;
                                }
                                );

    interpreter.registerCommand(
                                "logGPUInfo",
                                [this](bool includeExtensions) -> CommandResultCode {
                                  const std::string result = glEnv.getOpenGlInfoString(includeExtensions);
                                  if (writeScriptLog(result)) {
                                    return CommandResultCode::success;
                                  }
                                  return CommandResultCode::callbackError;
                                }
                                );
    interpreter.registerCommand(
                                "log",
                                CommandInterpreter::Callback{
                                  [this](const std::vector<std::string>& args) {
                                    std::string result;
                                    for (size_t i = 0; i < args.size(); ++i) {
                                      result += args[i];
                                      if (i + 1 < args.size()) result += ' ';
                                    }
                                    return writeScriptLog(result) ? CommandResultCode::success
                                    : CommandResultCode::callbackError;
                                  }
                                }
                                );

    interpreter.registerCommand(
                                "setdir",
                                [this](std::string dir) -> CommandResultCode {
                                  std::error_code ec;
                                  std::filesystem::create_directories(dir, ec);
                                  if (ec) {
                                    return CommandResultCode::callbackError;
                                  }
                                  logDir = std::move(dir);
                                  return CommandResultCode::success;
                                }
                                );

    interpreter.registerCommand(
                                "quit",
                                [this]() {
                                  closeWindow();
                                }
                                );
    interpreter.setUnknownCommandHandler(
                                         [](const std::string &command,
                                                const std::vector<std::string> &args) {
                                                  std::cerr << "unknown command: " << command << "\n";
                                                  return CommandResultCode::unknownCommand;
                                                });
  } else {
    scriptRunning = false;
  }
}

bool GLApp::writeScriptLog(const std::string &text) const {
  if (scriptLogFile.empty()) return false;

  std::filesystem::path base = logDir;
  std::filesystem::path filePath = base / scriptLogFile;

  std::ofstream out(filePath, std::ios::app);
  if (!out) return false;

  out << text << std::endl;
  return true;
}

#ifdef _WIN32
#include <Windows.h>

std::vector<std::string> getArgsWindows() {
  int argc = 0;
  LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  std::vector<std::string> args;

  if (argv) {
    for (int i = 1; i < argc; ++i) {
      int len = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
      std::string s(len - 1, '\0');
      WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, s.data(), len, nullptr, nullptr);
      args.push_back(std::move(s));
    }
    LocalFree(argv);
  }
  return args;
}
#endif

#ifdef __EMSCRIPTEN__
void GLApp::mainLoopWrapper(void* arg) {
  GLApp* app = static_cast<GLApp*>(arg);
  app->mainLoop();
}

bool GLApp::sizeCallback(int eventType, const EmscriptenUiEvent *uiEvent, void *userData) {
  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;

  //TODO
  return EM_TRUE;
}

int GLApp::map_modifiers_to_bitfield(const EmscriptenKeyboardEvent* e) {
  int mods = 0;
  if (e->shiftKey) mods |= (1 << 0);   // Shift → Bit 0
  if (e->ctrlKey)  mods |= (1 << 1);   // Ctrl → Bit 1
  if (e->altKey)   mods |= (1 << 2);   // Alt  → Bit 2
  return mods;
}

int GLApp::map_key_string_to_code(const char* code) {
  // Alphanumeric (A-Z)
  if (strncmp(code, "Key", 3) == 0 && strlen(code) == 4) {
    char c = code[3];
    if (c >= 'A' && c <= 'Z') {
      return GLENV_KEY_A + (c - 'A');
    }
  }

  // Number row (0–9)
  if (strncmp(code, "Digit", 5) == 0 && strlen(code) == 6) {
    char d = code[5];
    if (d >= '0' && d <= '9') {
      return GLENV_KEY_0 + (d - '0');
    }
  }

  // Numpad
  if (strncmp(code, "Numpad", 6) == 0) {
    const char* sub = code + 6;
    if (strcmp(sub, "0") == 0) return GLENV_KEY_KP_0;
    if (strcmp(sub, "1") == 0) return GLENV_KEY_KP_1;
    if (strcmp(sub, "2") == 0) return GLENV_KEY_KP_2;
    if (strcmp(sub, "3") == 0) return GLENV_KEY_KP_3;
    if (strcmp(sub, "4") == 0) return GLENV_KEY_KP_4;
    if (strcmp(sub, "5") == 0) return GLENV_KEY_KP_5;
    if (strcmp(sub, "6") == 0) return GLENV_KEY_KP_6;
    if (strcmp(sub, "7") == 0) return GLENV_KEY_KP_7;
    if (strcmp(sub, "8") == 0) return GLENV_KEY_KP_8;
    if (strcmp(sub, "9") == 0) return GLENV_KEY_KP_9;
    if (strcmp(sub, "Decimal") == 0) return GLENV_KEY_KP_DECIMAL;
    if (strcmp(sub, "Divide") == 0) return GLENV_KEY_KP_DIVIDE;
    if (strcmp(sub, "Multiply") == 0) return GLENV_KEY_KP_MULTIPLY;
    if (strcmp(sub, "Subtract") == 0) return GLENV_KEY_KP_SUBTRACT;
    if (strcmp(sub, "Add") == 0) return GLENV_KEY_KP_ADD;
    if (strcmp(sub, "Enter") == 0) return GLENV_KEY_KP_ENTER;
  }

  // Function keys
  if (strncmp(code, "F", 1) == 0 && strlen(code) <= 3) {
    int fn = atoi(code + 1);
    if (fn >= 1 && fn <= 12) return GLENV_KEY_F1 + (fn - 1);
  }

  // Other named keys
  if (strcmp(code, "Enter") == 0) return GLENV_KEY_ENTER;
  if (strcmp(code, "Space") == 0) return GLENV_KEY_SPACE;
  if (strcmp(code, "Tab") == 0) return GLENV_KEY_TAB;
  if (strcmp(code, "Backspace") == 0) return GLENV_KEY_BACKSPACE;
  if (strcmp(code, "Escape") == 0) return GLENV_KEY_ESCAPE;

  if (strcmp(code, "ArrowUp") == 0) return GLENV_KEY_UP;
  if (strcmp(code, "ArrowDown") == 0) return GLENV_KEY_DOWN;
  if (strcmp(code, "ArrowLeft") == 0) return GLENV_KEY_LEFT;
  if (strcmp(code, "ArrowRight") == 0) return GLENV_KEY_RIGHT;

  // Default: unknown or unsupported
  return 0;
}

bool GLApp::keyCallback(int eventType, const EmscriptenKeyboardEvent* keyEvent, void* userData) {

  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;
  const int physicalCode = map_key_string_to_code(keyEvent->code);
  const std::string physicalKey = keyEvent->code[0] ? keyEvent->code :
    std::string("key:")+keyEvent->key;
  const int keyCode = keyTranslator.translate(physicalKey, physicalCode, keyEvent->key,
    eventType==EMSCRIPTEN_EVENT_KEYUP, keyEvent->repeat);
  if (eventType == EMSCRIPTEN_EVENT_KEYDOWN)
    glApp->keyboardChar(keyCode);
  glApp->keyboard(keyCode, physicalCode, eventType, map_modifiers_to_bitfield(keyEvent));

  return EM_TRUE;
}

bool GLApp::cursorPositionCallback(int eventType, const EmscriptenMouseEvent *mouseEvent, void *userData) {
  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;

  glApp->xMousePos = mouseEvent->targetX;
  glApp->yMousePos = mouseEvent->targetY;

  glApp->mouseMove(glApp->xMousePos, glApp->yMousePos);
  return EM_TRUE;
}

bool GLApp::mouseButtonUpCallback(int eventType, const EmscriptenMouseEvent *mouseEvent, void *userData) {
  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;
  glApp->mouseButton(mouseEvent->button,
                     GLENV_MOUSE_RELEASE,
                     0,
                     glApp->xMousePos,
                     glApp->yMousePos);
  return EM_TRUE;
}

bool GLApp::touchStartCallback(int eventType, const EmscriptenTouchEvent *touchEvent, void *userData) {
  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;
  glApp->mouseButton(GLENV_MOUSE_BUTTON_LEFT,
                     GLENV_MOUSE_PRESS,
                     0,
                     glApp->xMousePos,
                     glApp->yMousePos);
  return EM_TRUE;
}

bool GLApp::touchMoveCallback(int eventType, const EmscriptenTouchEvent *touchEvent, void *userData) {
  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;

  glApp->xMousePos = touchEvent->touches[0].clientX;
  glApp->yMousePos = touchEvent->touches[0].clientY;

  glApp->mouseMove(glApp->xMousePos, glApp->yMousePos);
  return EM_TRUE;
}

bool GLApp::touchEndCallback(int eventType, const EmscriptenTouchEvent *touchEvent, void *userData) {
  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;
  glApp->mouseButton(GLENV_MOUSE_BUTTON_LEFT,
                     GLENV_MOUSE_RELEASE,
                     0,
                     glApp->xMousePos,
                     glApp->yMousePos);
  return EM_TRUE;
}

bool GLApp::mouseButtonDownCallback(int eventType, const EmscriptenMouseEvent *mouseEvent, void *userData) {
  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;
  glApp->mouseButton(mouseEvent->button,
                     GLENV_MOUSE_PRESS,
                     0,
                     glApp->xMousePos,
                     glApp->yMousePos);
  return EM_TRUE;
}

bool GLApp::scrollCallback(int eventType, const EmscriptenWheelEvent *wheelEvent, void *userData) {
  GLApp* glApp = static_cast<GLApp*>(userData);
  if (!glApp) return EM_FALSE;

  // TODO

  return EM_TRUE;
}
#else
void GLApp::sizeCallback(GLFWwindow* window, int width, int height) {
  if (staticAppPtr) {
    const Dimensions winDim = staticAppPtr->glEnv.getWindowSize();
    const Dimensions fbDim  = staticAppPtr->glEnv.getFramebufferSize();
    staticAppPtr->resize(winDim, fbDim);
  }
}

void GLApp::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  if (!staticAppPtr) return;
  const char* label = key!=GLFW_KEY_UNKNOWN || scancode>=0 ? glfwGetKeyName(key,scancode) : nullptr;
  const std::string physicalKey = scancode>=0 ? "scan:"+std::to_string(scancode) :
    "key:"+std::to_string(key);
  const int translated = keyTranslator.translate(physicalKey,key,label,
    action==GLFW_RELEASE,action==GLFW_REPEAT);
  staticAppPtr->keyboard(translated, scancode, action, mods);
}

void GLApp::keyCharCallback(GLFWwindow* window, unsigned int codepoint) {
  if (staticAppPtr) staticAppPtr->keyboardChar(codepoint);
}

void GLApp::cursorPositionCallback(GLFWwindow* window, double xPosition, double yPosition) {
  if (staticAppPtr) staticAppPtr->mouseMove(xPosition, yPosition);
}

void GLApp::mouseButtonCallback(GLFWwindow* window, int button, int state, int mods) {
  if (staticAppPtr) {
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    staticAppPtr->mouseButton(button, state, mods, xpos, ypos);
  }
}

void GLApp::scrollCallback(GLFWwindow* window, double x_offset, double y_offset) {
  if (staticAppPtr) {
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    staticAppPtr->mouseWheel(x_offset, y_offset, xpos, ypos);
  }
}
#endif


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
