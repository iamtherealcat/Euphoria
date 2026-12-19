#pragma once
// Joint positions of the body below the clothes in body heights. They fit the
// lines of the reference; the clothed model in data/model/agent.bin is moved by half a pixel against them.
// x to the side, y up from the soles, z to the front.
namespace euphoria {
enum Joint { Head,Neck,Chest,Pelvis,ShoulderL,ElbowL,HandL,ShoulderR,ElbowR,HandR,HipL,KneeL,AnkleL,HipR,KneeR,AnkleR,JointCount };
inline constexpr float bones[JointCount][3]{
    {0,.90353f,-.01742f},{0,.83335f,-.03938f},{0,.75034f,-.04431f},{0,.5467f,-.03642f},
    {.09163f,.78702f,-.04261f},{.18762f,.67215f,-.05742f},{.26752f,.56313f,-.01577f},
    {-.09163f,.78702f,-.04261f},{-.18762f,.67215f,-.05742f},{-.26752f,.56313f,-.01577f},
    {.04715f,.49857f,-.02476f},{.0562f,.2703f,-.02145f},{.05752f,.05545f,-.04511f},
    {-.04715f,.49857f,-.02476f},{-.0562f,.2703f,-.02145f},{-.05752f,.05545f,-.04511f}};
inline constexpr Joint limbs[][2]{{Head,Chest},{Chest,Pelvis},{Chest,ShoulderL},{ShoulderL,ElbowL},{ElbowL,HandL},
    {Chest,ShoulderR},{ShoulderR,ElbowR},{ElbowR,HandR},{Pelvis,HipL},{HipL,KneeL},{KneeL,AnkleL},{Pelvis,HipR},{HipR,KneeR},{KneeR,AnkleR}};
}
