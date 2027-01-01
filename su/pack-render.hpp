// Included inside Cub. Imported pieces use exactly the same depth buffer,
// bone transforms, lighting and projection on the CPU and GPU paths.
void packPart(const Pose& p, FoxPack::Joint joint, Frame frame){
    for(auto& piece:p.pack->joints[joint]){
        const auto* q=piece.xyz;
        V a{q[0],q[1],q[2]},b{q[3],q[4],q[5]},c{q[6],q[7],q[8]};
        if(joint==FoxPack::Eyes){
            float open=std::clamp(1.f-float(p.blink),.08f,1.f);
            a.y=-.06f+(a.y+.06f)*open;
            if(piece.triangle){b.y=-.06f+(b.y+.06f)*open;c.y=-.06f+(c.y+.06f)*open;}
            else b.y*=open;
        }
        if(piece.triangle){
            a=frame.at(a);b=frame.at(b);c=frame.at(c);
            V normal=(b-a).cross(c-a).unit();
            if(normal.z<0)normal=normal*(-1.f);
            auto color=shade(piece.color,normal.dot({-.38f,.76f,.39f})-.17f);
            tri({a,color},{b,color},{c,color});
        }else {
            constexpr float rad=pi/180.f;
            ball(frame.shift(a).yaw(c.y*rad).pitch(c.x*rad).roll(c.z*rad),b,piece.color);
        }
    }
}
void dressPack(const Pose& p, Frame body,float chest,float hip,const Stride& stride,float rolled){
    // The plain body is optional for a self-contained mesh. Garments use
    // the normal fox's body, hair, face and animated limbs as their mannequin.
    if(!p.pack->fox){
        if(rolled>.001f)clinicBelly(body,rolled);
        else oval(body,{0,0,0},{.385f,.37f,.74f},look.rgb[FoxStyle::Fur]);
        rumpDown(body,true);
    }
    legs(p,chest,hip,false,stride);
    packPart(p,FoxPack::Body,body);
    if(!p.pack->fox)faceModel(p,false);
    packPart(p,FoxPack::Head,head);
    packPart(p,FoxPack::Eyes,head);
    if(p.snowcap)noelHat(p);
}
