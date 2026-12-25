#include "libs.hpp"
#include "voxel.hpp"

world::chunk::chunk(const math::vector<float, 3>& g_position, math::noise_2d& noisemap):
  position(g_position),
  empty(true)
{
  
  for(int j=0; j<SIZE; j++){
    for(int k=0; k<SIZE; k++){
      for(int i=0; i<SIZE; i++){
        int sample=(SIZE/2)-noisemap.sample((position[0]+i/world::voxel::SCALE)/(SIZE*2), (position[2]+j/world::voxel::SCALE)/(SIZE*2))*SIZE;
	
	int diff=sample-(position[1]+k);
	if(diff>0){
	  voxel_set(i, j, k, common::signals::YES, (diff<=2 ? VOX_GRASS : VOX_MUD));
	  empty=0;
	}
      }
    }
  }
}

void world::chunk::position_set(math::vector<float, 3> g_position)
{
  position=g_position;
}

void world::chunk::voxel_set(unsigned int i, unsigned int j, unsigned int k, world::voxel::presence g_presence, world::voxel_type g_type)
{
  data[k][j][i].presence_set(g_presence);
  data[k][j][i].type_set(g_type);
  empty=false;
}

void world::chunk::mesh_generate(world::chunk_scheme& g_world)
{
  mesh_generate_grid();
  return;
}

void world::chunk::mesh_generate_grid()
{
  world::voxel_type prominent[world::chunk::SIZE*world::chunk::SIZE];
  world::mesh_part accumulate;

  std::vector<world::dvox_face> bottom;
  for(unsigned int k=0; k<world::chunk::SIZE; k++){
    for(int j=world::chunk::SIZE-1; j>0; j--){
      for(unsigned int i=0; i<world::chunk::SIZE; i++){
	world::voxel_type here=voxel_get(i, j, k).type_get();
	prominent[i+j*world::chunk::SIZE]=(voxel_get(i, j, k).presence_get() && (k==0 || voxel_get(i, j, k-1).covering(here)==common::signals::NO) ? here : VOX_NONE);
      }
    }

    std::vector<world::dvox_face> result=find_squares(prominent, world::chunk::SIZE*world::chunk::SIZE, world::chunk::SIZE, k);
    bottom.insert(bottom.end(), result.begin(), result.end());
  }

  std::vector<world::dvox_face> top;
  for(unsigned int k=0; k<world::chunk::SIZE; k++){
    for(int j=0; j<world::chunk::SIZE; j++){
      for(unsigned int i=0; i<world::chunk::SIZE; i++){
	world::voxel_type here=voxel_get(i, j, k).type_get();
	prominent[i+j*world::chunk::SIZE]=voxel_get(i, j, k).presence_get() && (k==world::chunk::SIZE-1 || voxel_get(i, j, k+1).covering(here)==common::signals::NO) ? here : VOX_NONE;
      }
    }

    std::vector<world::dvox_face> result=find_squares(prominent, world::chunk::SIZE*world::chunk::SIZE, world::chunk::SIZE, k);
    top.insert(top.end(), result.begin(), result.end());
  }

  std::vector<world::dvox_face> left;
  for(unsigned int i=0; i<world::chunk::SIZE; i++){
    for(unsigned int k=0; k<world::chunk::SIZE; k++){
      for(int j=world::chunk::SIZE-1; j>=0; j--){
	world::voxel_type here=voxel_get(i, j, k).type_get();
	prominent[j+k*world::chunk::SIZE]=voxel_get(i, j, k).presence_get() && (i==0 || voxel_get(i-1, j, k).covering(here)==common::signals::NO) ? here : VOX_NONE;
      }
    }

    std::vector<world::dvox_face> result=find_squares(prominent, world::chunk::SIZE*world::chunk::SIZE, world::chunk::SIZE, i);
    left.insert(left.end(), result.begin(), result.end());
  }

  std::vector<world::dvox_face> right;
  for(unsigned int i=0; i<world::chunk::SIZE; i++){
    for(unsigned int k=0; k<world::chunk::SIZE; k++){
      for(unsigned int j=0; j<world::chunk::SIZE; j++){
	world::voxel_type here=voxel_get(i, j, k).type_get();
	prominent[j+k*world::chunk::SIZE]=voxel_get(i, j, k).presence_get() && (i==world::chunk::SIZE-1 || voxel_get(i+1, j, k).covering(here)==common::signals::NO) ? here : VOX_NONE;
      }
    }

    std::vector<world::dvox_face> result=find_squares(prominent, world::chunk::SIZE*world::chunk::SIZE, world::chunk::SIZE, i);
    right.insert(right.end(), result.begin(), result.end());
  }

  std::vector<world::dvox_face> back;
  for(unsigned int j=0; j<world::chunk::SIZE; j++){
    for(unsigned int k=0; k<world::chunk::SIZE; k++){
      for(unsigned int i=0; i<world::chunk::SIZE; i++){
	world::voxel_type here=voxel_get(i, j, k).type_get();
	prominent[i+k*world::chunk::SIZE]=(voxel_get(i, j, k).presence_get() && (j==0 || voxel_get(i, j-1, k).covering(here)==common::signals::NO)) ? here : VOX_NONE;
      }
    }

    std::vector<world::dvox_face> result=find_squares(prominent, world::chunk::SIZE*world::chunk::SIZE, world::chunk::SIZE, j);
    back.insert(back.end(), result.begin(), result.end());
  }

  std::vector<world::dvox_face> front;
  for(unsigned int j=0; j<world::chunk::SIZE; j++){
    for(unsigned int k=0; k<world::chunk::SIZE; k++){
      for(int i=world::chunk::SIZE-1; i>=0; i--){
	world::voxel_type here=voxel_get(i, j, k).type_get();
	prominent[i+k*world::chunk::SIZE]=(voxel_get(i, j, k).presence_get() && (j==world::chunk::SIZE-1 || voxel_get(i, j+1, k).covering(here)==common::signals::NO)) ? here : VOX_NONE;
      }
    }

    std::vector<world::dvox_face> result=find_squares(prominent, world::chunk::SIZE*world::chunk::SIZE, world::chunk::SIZE, j);
    front.insert(front.end(), result.begin(), result.end());
  }

  float unit=1;
  
  int offset=0;
  for(unsigned int i=0; i<bottom.size(); i++){
    float dy=1+(bottom[i].tr/world::chunk::SIZE)-(bottom[i].bl/world::chunk::SIZE);
    float dx=1+(bottom[i].tr%world::chunk::SIZE)-(bottom[i].bl%world::chunk::SIZE);
    
    accumulate.vertices.push_back((bottom[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(bottom[i].offset*world::voxel::SCALE);    
    accumulate.vertices.push_back((1+(bottom[i].tr/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(float(bottom[i].texture));

    accumulate.vertices.push_back((1+(bottom[i].tr)%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(bottom[i].offset*world::voxel::SCALE);    
    accumulate.vertices.push_back((1+(bottom[i].tr/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(float(bottom[i].texture));

    accumulate.vertices.push_back((bottom[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(bottom[i].offset*world::voxel::SCALE);    
    accumulate.vertices.push_back((bottom[i].bl/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(float(bottom[i].texture));

    accumulate.vertices.push_back((1+(bottom[i].tr%world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(bottom[i].offset*world::voxel::SCALE);    
    accumulate.vertices.push_back(((bottom[i].bl/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(float(bottom[i].texture));

    accumulate.indices.push_back(offset+1);
    accumulate.indices.push_back(offset);
    accumulate.indices.push_back(offset+2);
    
    accumulate.indices.push_back(offset+2);
    accumulate.indices.push_back(offset+3);
    accumulate.indices.push_back(offset+1);
    offset+=4;
  }
  
  for(unsigned int i=0; i<top.size(); i++){
    float dy=1+(top[i].tr/world::chunk::SIZE)-(top[i].bl/world::chunk::SIZE);
    float dx=1+(top[i].tr%world::chunk::SIZE)-(top[i].bl%world::chunk::SIZE);

    accumulate.vertices.push_back((top[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((top[i].offset+1)*world::voxel::SCALE);    
    accumulate.vertices.push_back((1+(top[i].tr/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(top[i].texture*1.0);

    accumulate.vertices.push_back((1+(top[i].tr)%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((top[i].offset+1)*world::voxel::SCALE);    
    accumulate.vertices.push_back((1+(top[i].tr/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(top[i].texture*1.0);

    accumulate.vertices.push_back((top[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((top[i].offset+1)*world::voxel::SCALE);    
    accumulate.vertices.push_back((top[i].bl/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(top[i].texture*1.0);

    accumulate.vertices.push_back((1+(top[i].tr%world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back((top[i].offset+1)*world::voxel::SCALE);    
    accumulate.vertices.push_back(((top[i].bl/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(top[i].texture*1.0);

    accumulate.indices.push_back(offset+2);
    accumulate.indices.push_back(offset);
    accumulate.indices.push_back(offset+1);
    
    accumulate.indices.push_back(offset+1);
    accumulate.indices.push_back(offset+3);
    accumulate.indices.push_back(offset+2);
    offset+=4;
  }
  
  for(unsigned int i=0; i<right.size(); i++){
    float dy=1+(right[i].tr/world::chunk::SIZE)-(right[i].bl/world::chunk::SIZE);
    float dx=1+(right[i].tr%world::chunk::SIZE)-(right[i].bl%world::chunk::SIZE);

    accumulate.vertices.push_back((right[i].offset+1)*world::voxel::SCALE);    
    accumulate.vertices.push_back((1+(right[i].tr/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back((right[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(right[i].texture);

    accumulate.vertices.push_back((right[i].offset+1)*world::voxel::SCALE);    
    accumulate.vertices.push_back((1+(right[i].tr/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back((1+(right[i].tr)%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(right[i].texture);

    accumulate.vertices.push_back((right[i].offset+1)*world::voxel::SCALE);    
    accumulate.vertices.push_back((right[i].bl/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((right[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(right[i].texture);

    accumulate.vertices.push_back((right[i].offset+1)*world::voxel::SCALE);    
    accumulate.vertices.push_back(((right[i].bl/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back((1+(right[i].tr%world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(right[i].texture);

    accumulate.indices.push_back(offset+2);
    accumulate.indices.push_back(offset);
    accumulate.indices.push_back(offset+1);
    
    accumulate.indices.push_back(offset+1);
    accumulate.indices.push_back(offset+3);
    accumulate.indices.push_back(offset+2);
    offset+=4;
  }
  
  for(unsigned int i=0; i<left.size(); i++){
    float dy=1+(left[i].tr/world::chunk::SIZE)-(left[i].bl/world::chunk::SIZE);
    float dx=1+(left[i].tr%world::chunk::SIZE)-(left[i].bl%world::chunk::SIZE);

    accumulate.vertices.push_back(left[i].offset*world::voxel::SCALE);    
    accumulate.vertices.push_back((1+(left[i].tr/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back((left[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(left[i].texture);

    accumulate.vertices.push_back(left[i].offset*world::voxel::SCALE);    
    accumulate.vertices.push_back((1+(left[i].tr/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back((1+(left[i].tr)%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(left[i].texture);

    accumulate.vertices.push_back(left[i].offset*world::voxel::SCALE);    
    accumulate.vertices.push_back((left[i].bl/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((left[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(left[i].texture);
    
    accumulate.vertices.push_back(left[i].offset*world::voxel::SCALE);    
    accumulate.vertices.push_back(((left[i].bl/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back((1+(left[i].tr%world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(left[i].texture);

    accumulate.indices.push_back(offset+1);
    accumulate.indices.push_back(offset);
    accumulate.indices.push_back(offset+2);
    
    accumulate.indices.push_back(offset+2);
    accumulate.indices.push_back(offset+3);
    accumulate.indices.push_back(offset+1);
    offset+=4;
  }
  
  for(unsigned int i=0; i<back.size(); i++){
    float dy=1+(back[i].tr/world::chunk::SIZE)-(back[i].bl/world::chunk::SIZE);
    float dx=1+(back[i].tr%world::chunk::SIZE)-(back[i].bl%world::chunk::SIZE);

    accumulate.vertices.push_back((back[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((1+(back[i].tr)/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(back[i].offset*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(back[i].texture);
    
    accumulate.vertices.push_back((1+(back[i].tr)%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((1+(back[i].tr)/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(back[i].offset*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(back[i].texture);
    
    accumulate.vertices.push_back((back[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((back[i].bl/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back(back[i].offset*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(back[i].texture);
    
    accumulate.vertices.push_back((1+(back[i].tr%world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(((back[i].bl/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(back[i].offset*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(back[i].texture);

    accumulate.indices.push_back(offset+2);
    accumulate.indices.push_back(offset);
    accumulate.indices.push_back(offset+1);
    
    accumulate.indices.push_back(offset+1);
    accumulate.indices.push_back(offset+3);
    accumulate.indices.push_back(offset+2);
    offset+=4;
  }
  
  for(unsigned int i=0; i<front.size(); i++){
    float dy=1+(front[i].tr/world::chunk::SIZE)-(front[i].bl/world::chunk::SIZE);
    float dx=1+(front[i].tr%world::chunk::SIZE)-(front[i].bl%world::chunk::SIZE);

    accumulate.vertices.push_back((front[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((1+(front[i].tr)/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((front[i].offset+1)*world::voxel::SCALE);
accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(front[i].texture);
    
    accumulate.vertices.push_back((1+(front[i].tr)%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((1+(front[i].tr)/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((front[i].offset+1)*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(unit*dy);
    accumulate.vertices.push_back(front[i].texture);
    
    accumulate.vertices.push_back((front[i].bl%world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((front[i].bl/world::chunk::SIZE)*world::voxel::SCALE);
    accumulate.vertices.push_back((front[i].offset+1)*world::voxel::SCALE);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(front[i].texture);
    
    accumulate.vertices.push_back((1+(front[i].tr%world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back(((front[i].bl/world::chunk::SIZE))*world::voxel::SCALE);
    accumulate.vertices.push_back((front[i].offset+1)*world::voxel::SCALE);
    accumulate.vertices.push_back(unit*dx);
    accumulate.vertices.push_back(0);
    accumulate.vertices.push_back(front[i].texture);

    accumulate.indices.push_back(offset+1);
    accumulate.indices.push_back(offset);
    accumulate.indices.push_back(offset+2);
    
    accumulate.indices.push_back(offset+2);
    accumulate.indices.push_back(offset+3);
    accumulate.indices.push_back(offset+1);
    offset+=4;
  }
  
  mesh.model_set(math::matrix_model(position*world::voxel::SCALE, math::quat<float>({cos(0),0,0,sin(0)}), world::voxel::SCALE));
  mesh.set(accumulate.vertices, accumulate.indices);
}

std::vector<world::dvox_face> world::chunk::find_squares(voxel_type* arr, unsigned int size, unsigned int width, int offset)
{
  std::vector<world::dvox_face> ret;
  
  for(unsigned int j=0; j<size; j+=width){
    for(unsigned int i=0; i<width; i++){
      unsigned int p=i+j;
      unsigned int pt=(arr[p]);
      
      if(pt==0){continue;}
      
      unsigned int c=p;
      
      unsigned int x=0;
      unsigned int y=0;
      
      bool change;

      bool stop_i=false;
      bool stop_j=false;
      do{
	arr[c]=0;
	
	change=false;
	if(!stop_i && x<width-i-1 && arr[c+1]==pt){
	  bool kept=true;
	  for(unsigned int yx=y; yx>0; yx--){
	    kept=(arr[c+1-yx*width]==pt);
	    if(!kept){
	      stop_i=true;
	      break;
	    }
	  }

	  change=kept;
	  if(kept){
	    for(unsigned int yx=y; yx>0; yx--){arr[c+1-yx*width]=0;}
	    c++;
	    x++;

	    arr[c]=0;
	  }
	}

	if(!stop_j && y<((size-j)/width)-1 && arr[c+width]==pt){
	  bool kept=true;
	  for(unsigned int xx=x; xx>0; xx--){
	    kept=(arr[c+width-xx]==pt);
	    if(!kept){
	      stop_j=true;
	      break;
	    }
	  }

	  change=change || kept;
	  if(kept){
	    for(unsigned int xx=x; xx>0; xx--){arr[c+width-xx]=0;}
	    c+=width;
	    y++;

	    arr[c]=0;
	  }
	}
	
	c=p+x+y*width;
      }while(change);

      arr[p]=0;

      ret.push_back(world::dvox_face{p, c, pt, offset});
      
      if(x>=0){
	i+=x;
	continue;
      }
      
    }
  }

  return ret;
}

void world::chunk::mesh_wipe()
{
  mesh.wipe();
}

world::voxel world::chunk::voxel_get(unsigned int i, unsigned int j, unsigned int k)
{
  return data[k][j][i];
}

math::vector<float, 3> world::chunk::position_get()
{
  return position;
}
