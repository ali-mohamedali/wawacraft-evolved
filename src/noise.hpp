#ifndef NOISE_H
#define NOISE_H

#include "libs.hpp"
#include "vector.hpp"
#include "projection.hpp"
#include "time.hpp"

namespace math{
  int spiral_coord(int, int);
  
  float interpolate(float, float, float, float);

  class noise_2d{
  public:
    noise_2d(unsigned int);

    float sample(float, float);

    static time_t seed;
    
  private:
    noise_2d();

    math::vector<float, 2> gradient(int, int);
    
    int coord(int, int);
    float get(int, int);
    
    void generate(unsigned int);
    
    unsigned int size;
    
    std::vector<float> lattice;
  };
}

#endif
