#include "CaWorldInit.h"
#include "Grid.h"
#include <iostream>
int main() {
    Grid<char> world{128, 128, 0};
    CaWorldInit init = makeSymmetricRandomInit("d4", 1.0, 42, 9);
    applyWorldInit(world, init);
    int minX=128,minY=128,maxX=-1,maxY=-1,c=0;
    for (int y=0;y<128;y++) for (int x=0;x<128;x++) if (world.get(x,y)) {
        c++; minX=std::min(minX,x); minY=std::min(minY,y); maxX=std::max(maxX,x); maxY=std::max(maxY,y);
    }
    std::cout << "d4 9x9 pct=1 bbox=" << minX<<","<<minY<<"-"<<maxX<<","<<maxY<<" count="<<c<<"\n";
    Grid<char> w2{128,128,0};
    CaWorldInit c4 = makeSymmetricRandomInit("c4", 1.0, 42, 9);
    applyWorldInit(w2, c4);
    minX=128;minY=128;maxX=-1;maxY=-1;c=0;
    for (int y=0;y<128;y++) for (int x=0;x<128;x++) if (w2.get(x,y)) {
        c++; minX=std::min(minX,x); minY=std::min(minY,y); maxX=std::max(maxX,x); maxY=std::max(maxY,y);
    }
    std::cout << "c4 9x9 pct=1 bbox=" << minX<<","<<minY<<"-"<<maxX<<","<<maxY<<" count="<<c<<"\n";
    Grid<char> w3{128,128,0};
    CaWorldInit b = makeSymmetricRandomInit("d4", 1.0, 42, 8);
    applyWorldInit(w3, b);
    minX=128;minY=128;maxX=-1;maxY=-1;c=0;
    for (int y=0;y<128;y++) for (int x=0;x<128;x++) if (w3.get(x,y)) {
        c++; minX=std::min(minX,x); minY=std::min(minY,y); maxX=std::max(maxX,x); maxY=std::max(maxY,y);
    }
    std::cout << "d4 8x8 pct=1 bbox=" << minX<<","<<minY<<"-"<<maxX<<","<<maxY<<" count="<<c<<"\n";
    // check corners for 9x9 d4
    Grid<char> stamp{9,9,0};
    CaSeededRng rng{42};
    // can't call applySymmetricD4 - test world corners
    std::cout << "corners d4: " << (int)world.get(60,60) << (int)world.get(68,60) << (int)world.get(60,68) << (int)world.get(68,68) << "\n";
    return 0;
}
