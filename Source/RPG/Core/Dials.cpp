#include "Seas.h"
namespace tide {
namespace {
// North, east, south, west. A move across an edge is invalid.
int neighbor(int tile,int dir){
    if(dir==0)return tile<4?-1:tile-4;
    if(dir==1)return tile%4==3?-1:tile+1;
    if(dir==2)return tile>=12?-1:tile+4;
    return tile%4==0?-1:tile-1;
}
}
unsigned Dial::toggle(int i){
    unsigned m=mark(i);
    for(int d=0;d<4;d++){
        int n=neighbor(i,d);
        if(n>=0)m|=mark(n);
    }
    return m;
}
int Dial::route(unsigned flags,unsigned& path)const{
    path=0;
    int cell=0,dir=1;
    for(int i=0;i<65;i++){
        path|=mark(cell);
        dir^=(flags&mark(cell))?3:1;
        int next=neighbor(cell,dir);
        if(next<0)return cell;
        cell=next;
    }
    return -1;
}
void Dial::prepare(int sea,int site){
    *this={};
    type=static_cast<Puzzle>((sea-1)%4);
    // The second mechanism in the same region uses another rule.
    if(site==11||site==18)type=static_cast<Puzzle>(sea%4);
    int seed=sea+site*3;
    if(type==Puzzle::Mirrors){
        goal=15;
        initial=(0x4a35u*unsigned(seed))&65535u;
        tiles=initial;
        if(route(tiles,trace)==goal){tiles^=1;initial=tiles;route(tiles,trace);}
    }else if(type==Puzzle::Lights){
        target=0xffff;
        tiles=target;
        for(int j=0;j<5;j++)tiles^=toggle((seed+j*7+j*j)%16);
        if(tiles==target)tiles^=toggle(5);
        initial=tiles;
    }else if(type==Puzzle::Ice){
        // The stone stops against a wall or at the edge. Rewind is free.
        walls=seed%2?mark(2)|mark(5)|mark(12):mark(1)|mark(7)|mark(14);
        goal=seed%2?9:10;
    }else{
        goal=seed%2?3:12;
        tiles=1;initial=1;
    }
}
bool Dial::solved()const{
    if(type==Puzzle::Mirrors){unsigned path=0;return route(tiles,path)==goal;}
    if(type==Puzzle::Lights)return tiles==target;
    if(type==Puzzle::Ice)return stone==goal;
    return stone==goal&&tiles==65535u;
}
bool Dial::turn(int button){
    if(button<0||button>4)return false;
    if(type==Puzzle::Lights||type==Puzzle::Mirrors){
        if(button==4){
            tiles^=type==Puzzle::Lights?toggle(selected):mark(selected);
            moves++;
            if(type==Puzzle::Mirrors)route(tiles,trace);
        }else{
            int n=neighbor(selected,button);
            if(n>=0)selected=n;
        }
    }else if(button==4){
        selected=stone=moves=0;tiles=initial;
    }else if(type==Puzzle::Ice){
        int n=stone;
        while(true){
            int next=neighbor(n,button);
            if(next<0||(walls&mark(next)))break;
            n=next;
        }
        if(n!=stone){stone=selected=n;++moves;}
    }else{
        int n=neighbor(stone,button);
        if(n>=0&&!(tiles&mark(n))){stone=selected=n;tiles|=mark(n);++moves;}
    }
    return solved();
}
}
