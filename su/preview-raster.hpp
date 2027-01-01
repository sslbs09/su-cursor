#pragma once
#include "draw.hpp"
#include "model.hpp"

// Compiled once, with the rasterizer in either host.cpp or draw.cpp.
// MinGW may release emulated TLS storage before a worker's Cub destructor.
PreviewRaster::PreviewRaster():model(std::make_unique<pet3d::Cub>()) {}
PreviewRaster::~PreviewRaster() = default;
void PreviewRaster::paint(uint32_t* pixels,int side,const Pose& pose,int outfit) {
    renderFox(*model,pixels,side,pose,outfit);
}
