#pragma once

#include <vector>

#include "GLEnv.h"  

class GLDepthBuffer {
public:
  enum class Format { DepthOnly, DepthStencil };
	GLDepthBuffer(uint32_t width=0, uint32_t height=0, Format format=Format::DepthOnly);
	~GLDepthBuffer();
	
	const GLuint getId() const;
		
  uint32_t getWidth() const {return width;}
  uint32_t getHeight() const {return height;}
  Format getFormat() const {return format;}
  bool hasStencil() const {return format==Format::DepthStencil;}
    
  void setSize(uint32_t width, uint32_t height);
private:
	GLuint id;
  uint32_t width;
  uint32_t height;
  Format format;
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
