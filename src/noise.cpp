#include "libs.hpp"
#include "noise.hpp"

static time_t math::noise_2d::seed=0;

float math::interpolate(float y1, float y2, float dx, float x)
{
  return y1+((y2-y1)*(x/dx));
}

int math::spiral_coord(int i, int j)
{
  int M=abs(j)>abs(i) ? j : i;
  int m=(abs(j)>abs(i) ? i : j);

  int x=(M==j ? 1 : -1)*(M>0 ? 1 : -1);
  
  int A=4*M*M;
  int B=(M==j ? -1 : 1)*(2*M-abs(M));

  if(j==-i && j<0){return A+4*abs(M);}
  
  return A+B+x*m;
}

math::noise_2d::noise_2d(unsigned int g_size):
  size(g_size)
{
  lattice.resize(size*size);

  srand(time(NULL));
  for(int i=0; i<size*size; i++){
    lattice[i]=(((float)(rand()%360))*math::deg2rad);
  }
}

int math::noise_2d::coord(int i, int j)
{
  return spiral_coord(i, j);
}

float math::noise_2d::sample(float i, float j)
{
  float ic=std::floor(i);
  float jc=std::floor(j);

  float id=i-ic;
  float jd=j-jc;
  
  math::vector<float, 2> ai=gradient(ic, jc+1);
  math::vector<float, 2> aii=gradient(ic+1, jc+1);
  math::vector<float, 2> aiii=gradient(ic, jc);
  math::vector<float, 2> aiv=gradient(ic+1, jc);

  math::vector<float, 2> di({id, 1-jd});
  math::vector<float, 2> dii({1-id, 1-jd});
  math::vector<float, 2> diii({id, jd});
  math::vector<float, 2> div({1-id, jd});

  float pi=di*ai;
  float pii=dii*aii;
  float piii=diii*aiii;
  float piv=div*aiv;
  
  float finale=interpolate(interpolate(pi, pii, 1, id), interpolate(piii, piv, 1, id), 1, 1-jd);

  return finale;
}

void math::noise_2d::generate(unsigned int g_size)
{
  if(lattice.size()<=g_size){
    for(int diff=g_size-lattice.size(); diff>0; diff--){
      lattice.push_back((((float)(rand()%360))*math::deg2rad));
    }
  }
}

math::vector<float, 2> math::noise_2d::gradient(int i, int j)
{
  float angle=get(i, j);
  return math::vector<float, 2>({cos(angle), sin(angle)});
}

float math::noise_2d::get(int i, int j)
{
  int index=coord(i, j);
  generate(index);

  return lattice[index];
}
