#include "libs.hpp"
#include "voxel.hpp"

world::chunk_scheme::chunk_scheme(file::image_loader* g_atlas):
  atlas(g_atlas),
  atlas_texture(g_atlas),
  noisemap(9)
{
  chunks.push_back(world::chunk(math::vector<float, 3>({0, 0, 0}), noisemap));
  origin=0;
  
  for(int x=0; x<RENDER_LIST_SIZE; x++){
    render_list[x]=-1;
  }
}

void world::chunk_scheme::render(math::vector<float, 3> g_position, math::vector<float, 3> g_orientation)
{
  render_list_update(g_position, g_orientation);
  
  for(int x=0; x<RENDER_LIST_SIZE; x++){
    if(render_list[x]>=0){
      chunk_render(render_list[x]);
    }
  }
}

void world::chunk_scheme::raycast(math::vector<float, 3> g_position, math::vector<float, 3> g_orientation, world::voxel_type g_new)
{
  logging::log pen("raycast", "world::chunk_scheme", false);
  
  int current=chunk_search(g_position);
  math::vector<float, 3> chunk=conversion_cycle(g_position);
  
  if(current<0){
    return;
  }
  
  math::vector<float, 3> u=(g_position-chunk);
  math::vector<float, 3> v({g_orientation[0], g_orientation[2], g_orientation[1]});
  u=math::vector<float, 3>({u[0], u[2], u[1]});
  v=~v;
  
  int fi=u[0];
  int fj=u[1];
  int fk=u[2];
  
  int t=0;
  int back=0;
  
  int si=(v[0]>=0 ? 1 : -1);
  int sj=(v[1]>=0 ? 1 : -1);
  int sk=(v[2]>=0 ? 1 : -1);
  
  float tdi=1/abs(v[0]);
  float tdj=1/abs(v[1]);
  float tdk=1/abs(v[2]);

  float tmi=(u[0]-fi)*tdi;
  float tmj=(u[1]-fj)*tdj;
  float tmk=(u[2]-fk)*tdk;

  pen.record("u "+std::to_string(u[0])+" "+std::to_string(u[1])+" "+std::to_string(u[2]));
  pen.record("v "+std::to_string(v[0])+" "+std::to_string(v[1])+" "+std::to_string(v[2]));
  pen.record("tm "+std::to_string(tmi)+" "+std::to_string(tmj)+" "+std::to_string(tmk));

  float min=0;

  bool enclosed=chunks[current].voxel_get(fi, fj, fk).presence_get()==common::signals::YES;
  bool find_full=!enclosed;
  
  while(!(find_full && enclosed)){
    if(t>20){
      return;
    }
    
    min=std::min(tmi, std::min(tmj, tmk));
    
    if(min==tmj){
      back=1;
      fj+=sj;
      tmj+=tdj;
      if(fj<0 || fj>=world::chunk::SIZE){
	fj=std::fmod((fj+world::chunk::SIZE), world::chunk::SIZE);
	chunk[2]+=world::chunk::SIZE*world::voxel::SCALE*sj;
	current=chunk_search(chunk);
	if(current<0){return;}
      }
    }else if(min==tmi){
      back=0;
      fi+=si;
      tmi+=tdi;
      if(fi<0 || fi>=world::chunk::SIZE){
	fi=std::fmod((fi+world::chunk::SIZE), world::chunk::SIZE);
	chunk[0]+=world::chunk::SIZE*world::voxel::SCALE*si;
	current=chunk_search(chunk);
	if(current<0){return;}
      }
    }else{
      back=2;
      fk+=sk;
      tmk+=tdk;
      if(fk<0 || fk>=world::chunk::SIZE){
	fk=std::fmod((fk+world::chunk::SIZE), world::chunk::SIZE);
	chunk[1]+=world::chunk::SIZE*world::voxel::SCALE*sk;
	current=chunk_search(chunk);
	if(current<0){return;}
      }
    }

    find_full=!enclosed;
    enclosed=chunks[current].voxel_get(fi, fj, fk).presence_get()==common::signals::YES;
    
    t++;
  }
  
  if(g_new!=VOX_NONE){
    if(back==0){
      fi-=si;
      if(fi<0 || fi>=world::chunk::SIZE){
	fi=std::fmod((fi+world::chunk::SIZE), world::chunk::SIZE);
	chunk[0]-=world::chunk::SIZE*world::voxel::SCALE*si;
	current=chunk_search(chunk);
	if(current<0){return;}
      }
    }else if(back==1){
      fj-=sj;
      if(fj<0 || fj>=world::chunk::SIZE){
	fj=std::fmod((fj+world::chunk::SIZE), world::chunk::SIZE);
	chunk[2]-=world::chunk::SIZE*world::voxel::SCALE*sj;
	current=chunk_search(chunk);
	if(current<0){return;}
      }
    }else if(back==2){
      fk-=sk;
      if(fk<0 || fk>=world::chunk::SIZE){
	fk=std::fmod((fk+world::chunk::SIZE), world::chunk::SIZE);
	chunk[1]-=world::chunk::SIZE*world::voxel::SCALE*sk;
	current=chunk_search(chunk);
	if(current<0){return;}
      }
    }
  }

  if(current>=0){
    chunks[current].voxel_set(fi, fj, fk, (g_new!=VOX_NONE ? common::signals::YES : common::signals::NO), g_new);
  }
  
  return;
}
  
unsigned int world::chunk_scheme::chunk_create(math::vector<float, 3> g_position)
{
  int c=chunk_search(g_position);
  if(c<0){
    chunks.push_back(world::chunk(conversion_cycle(g_position), noisemap));
    
    return chunks.size()-1;
  }
  
  return c;
}

void world::chunk_scheme::chunk_render(unsigned int given)
{
  if(chunks[given].empty){return;}
  chunks[given].mesh.render(&atlas_texture);
}

void world::chunk_scheme::chunk_load(unsigned int given)
{
  chunks[given].mesh_generate(*this);
}

void world::chunk_scheme::chunk_unload(unsigned int given)
{
  if(given){
    chunks[given].mesh_wipe();
  }
}

void world::chunk_scheme::render_list_add(unsigned int given)
{
  for(int x=0; x<RENDER_LIST_SIZE; x++){
    if(render_list[x]==given){
      return;
    }else if(render_list[x]<0){
      render_list[x]=given;
      chunk_load(given);
      
      return;
    }
  }
}

void world::chunk_scheme::render_list_remove(unsigned int given)
{
  for(int x=0; x<RENDER_LIST_SIZE; x++){
    if(render_list[x]==given){
      render_list[x]=-1;
      chunk_unload(given);
      
      return;
    }
  }
}

void world::chunk_scheme::unload_all()
{
  for(int i=0; i<chunks.size(); i++){
    chunk_unload(i);
  }
}

int world::chunk_scheme::chunk_search(math::vector<float, 3> g_position)
{
  g_position=conversion_cycle(g_position);
  
  for(int i=0; i<chunks.size(); i++){
    if(chunks[i].position_get()==g_position){
      return i;
    }
  }

  return -1;
}

void world::chunk_scheme::render_list_update(const math::vector<float, 3>& g_position, const math::vector<float, 3>& g_orientation)
{
  for(int i=0; i<RENDER_LIST_SIZE; i++){
    if(render_list[i]<0){
      continue;
    }

    math::vector<float, 3> diff=chunks[render_list[i]].position_get()-g_position;
    for(int j=0; j<3; j++){
      if(!(diff[j]>=-1 && diff[j]<=1)){
	render_list[i]=-1;
	chunk_unload(i);

	break;
      }
    }
  }

  for(int j=-1; j<=1; j++){
    for(int k=-1; k<=1; k++){
      for(int i=-1; i<=1; i++){
        render_list_add(chunk_create(g_position*(1/world::voxel::SCALE)+chunk_world_convert(math::vector<float, 3>({i, k, j}))));
      }
    }
  }
}

math::vector<float, 3> world::chunk_scheme::world_chunk_convert(math::vector<float, 3> g_position)
{
  for(int x=0; x<3; x++){
    g_position[x]=std::floor(g_position[x]/(world::chunk::SIZE*world::voxel::SCALE));
  }

  return g_position;
}

math::vector<float, 3> world::chunk_scheme::chunk_world_convert(math::vector<float, 3> g_position)
{
  return g_position*world::chunk::SIZE*world::voxel::SCALE;
}

math::vector<float, 3> world::chunk_scheme::conversion_cycle(math::vector<float, 3> g_position)
{
  return chunk_world_convert(world_chunk_convert(g_position));
}
