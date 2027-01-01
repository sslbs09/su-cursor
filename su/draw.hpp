#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "pose.hpp"
// One cache per preview thread. Destroy it before the thread exits.
namespace pet3d { struct Cub; }
class PreviewRaster {
    std::unique_ptr<pet3d::Cub> model;
public:
    PreviewRaster();
    ~PreviewRaster();
    void paint(uint32_t* pixels,int side,const Pose& pose,int outfit);
};

void drawSoftware(uint32_t* pixels,int side,const Pose& pose,int outfit);

struct Footprint {int left,top,right,bottom;};
Footprint drawFootprint(uint32_t* pixels,int side,const Pose& pose,int outfit);

void softwareMouth(const Pose&,double& x,double& y);
