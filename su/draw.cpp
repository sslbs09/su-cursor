#include <model.hpp>
#include "preview-raster.hpp"
// Use the same render and raster objects in the host and the comparison.
Footprint drawFootprint(uint32_t* pixels,int side,const Pose& pose,int outfit){
    if(!pixels||side<=0)return {};
    static pet3d::Cub model; // UI thread only
    model.begin(side*2,pose.projectionSpan(side));
    model.build(pose,outfit);
    model.finish(pixels,side);
    Footprint rect{side,side,0,0};
    for(int y=0;y<side;y++){
        if(model.left[y]>=model.right[y])continue;
        rect.left=std::min(rect.left,model.left[y]);
        rect.right=std::max(rect.right,model.right[y]);
        rect.top=std::min(rect.top,y);
        rect.bottom=y+1;
    }
    return rect.bottom ? rect : Footprint{0,0,side,side};
}
void drawSoftware(uint32_t* pixels,int side,const Pose& pose,int outfit){
    drawFootprint(pixels,side,pose,outfit);
}

void softwareMouth(const Pose& p,double& x,double& y){
    auto v=pet3d::Cub::mouthTarget(p);
    x=v.x;y=-v.y;
}
