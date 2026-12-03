#include "GLDepthBuffer.h"

namespace {
#ifdef __EMSCRIPTEN__
constexpr GLenum DEPTH_RENDERBUFFER_FORMAT = GL_DEPTH_COMPONENT24;
#else
constexpr GLenum DEPTH_RENDERBUFFER_FORMAT = GL_DEPTH_COMPONENT;
#endif
}

GLDepthBuffer::GLDepthBuffer(uint32_t width, uint32_t height, Format format) :
	id(0),
  width(0),
  height(0),
  format(format)
{
  GL(glGenRenderbuffers(1, &id));
  setSize(width,height);
}

GLDepthBuffer::~GLDepthBuffer() {
	GL(glDeleteRenderbuffers(1, &id));
}

const GLuint GLDepthBuffer::getId() const {
	return id;
}

void GLDepthBuffer::setSize(uint32_t width, uint32_t height) {
  this->width = width;
  this->height =height;
  GL(glBindRenderbuffer(GL_RENDERBUFFER, id));
  const GLenum storageFormat=hasStencil() ? GL_DEPTH24_STENCIL8 : DEPTH_RENDERBUFFER_FORMAT;
  GL(glRenderbufferStorage(GL_RENDERBUFFER, storageFormat,
                           GLsizei(width), GLsizei(height)));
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
