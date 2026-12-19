#pragma once
// Neutral demo mannequin. Coordinates in body heights.
// x to the side, y up from the soles, z to the front.
namespace euphoria {
enum Joint { Head,Neck,Chest,Pelvis,ShoulderL,ElbowL,HandL,ShoulderR,ElbowR,HandR,HipL,KneeL,AnkleL,HipR,KneeR,AnkleR,JointCount };
inline constexpr float bones[JointCount][3]{
    {0,.92f,0},{0,.83f,0},{0,.74f,0},{0,.55f,0},
    {.1f,.78f,0},{.18f,.67f,0},{.24f,.55f,.01f},
    {-.1f,.78f,0},{-.18f,.67f,0},{-.24f,.55f,.01f},
    {.045f,.50f,0},{.06f,.27f,.01f},{.08f,.06f,0},
    {-.045f,.50f,0},{-.06f,.27f,.01f},{-.08f,.06f,0}};
inline constexpr Joint limbs[][2]{{Head,Chest},{Chest,Pelvis},{Chest,ShoulderL},{ShoulderL,ElbowL},{ElbowL,HandL},
    {Chest,ShoulderR},{ShoulderR,ElbowR},{ElbowR,HandR},{Pelvis,HipL},{HipL,KneeL},{KneeL,AnkleL},{Pelvis,HipR},{HipR,KneeR},{KneeR,AnkleR}};
}
