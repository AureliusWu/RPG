#include "Mariner.h"

namespace tide::ink {
// Paired strokes share the same motifs as the rulers' regalia.
void monogram(Canvas& d,int sea,float x,float y,float scale,Color col){
    auto line=[&](float ax,float ay,float bx,float by,float w=1.6f){
        d.line(x+ax*scale,y+ay*scale,x+bx*scale,y+by*scale,col,std::max(1.f,w*scale));
    };
    auto circle=[&](float dx,float dy,float r){ring(d,x+dx*scale,y+dy*scale,r*scale,col,std::max(1.1f,1.45f*scale),1,16);};
    auto crystal=[&](float dx,float dy,float r){gem(d,x+dx*scale,y+dy*scale,r*scale,col,std::max(1.f,scale*1.47f));};
    for(float s:{-1.f,1.f}){
        switch(sea){
        case 0:
            line(0,-13,7*s,-8);line(7*s,-8,8*s,3);
            line(8*s,3,12*s,7);line(12*s,7,0,7);line(0,-9,0,3);break;
        case 1:
            line(0,-6,0,13);line(0,12,s*10,6);line(10*s,6,13*s,-2);
            line(13*s,-2,7*s,1);line(0,-2,s*7,-2);break;
        case 2:
            line(0,-2,14*s,-12);line(14*s,-12,11*s,-1);line(11*s,-1,0,3);
            line(9*s,1,11*s,8);line(11*s,8,4*s,11);line(4*s,11,0,3);line(0,-3,4*s,-11);break;
        case 3:
            line(0,11,11*s,1);line(11*s,1,12*s,-9);line(12*s,-9,4*s,-4);
            line(0,8,6*s,-2);line(0,-11,s*5,-4);break;
        case 4:
            line(0,-14,12*s,0);line(12*s,0,0,14);line(6*s,-6,6*s,6);line(0,-4,s*6,0);break;
        case 5:
            line(0,-9,11*s,-9);line(11*s,-9,13*s,0);line(13*s,0,0,0);
            line(7*s,-8,7*s,0);line(2*s,0,2*s,12);line(2*s,12,0,12);break;
        case 6:
            line(0,-14,s*13,-3);line(13*s,-3,s*8,-1);line(8*s,-1,0,-4);
            line(3*s,-11,8*s,-1);line(0,-4,0,10);break;
        case 7:
            line(0,-14,s*4,-4);line(4*s,-4,s*14,0);line(14*s,0,s*4,4);line(4*s,4,0,14);break;
        case 8:
            line(0,12,8*s,5);line(8*s,5,10*s,-6);line(10*s,-6,0,-11);
            line(6*s,-7,14*s,-12);line(4*s,0,8*s,-2);line(0,5,3*s,4);break;
        }
    }
    switch(sea){
    case 0:circle(0,11,2);break;
    case 1:circle(0,-10,3.8f);break;
    case 2:crystal(0,1,3);break;
    case 3:line(0,15,0,-5);break;
    case 4:crystal(0,1,3);break;
    case 5:line(-4,12,4,12);break;
    case 6:line(0,10,-4,13);line(-4,13,-7,9);break;
    case 7:circle(0,0,8);crystal(0,0,2);break;
    case 8:line(0,-5,0,2);break;
    }
}
}
