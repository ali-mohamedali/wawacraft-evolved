#include "libs.hpp"
#include "voxel.hpp"

static const float world::voxel::SCALE=1;

static const unsigned int world::voxel::ATLAS_WIDTH=16;
static const unsigned int world::voxel::ATLAS_SCALE=32;

world::voxel::voxel():
  present(common::signals::NO),
  type(VOX_GRASS)
{

}

world::voxel::voxel(world::voxel::presence g_present, world::voxel_type g_type):
  present(g_present),
  type(g_type)
{

}

void world::voxel::presence_set(world::voxel::presence g_present)
{
  present=g_present;
}

void world::voxel::type_set(world::voxel_type g_type)
{
  type=g_type;
}

world::voxel::presence world::voxel::presence_get()
{
  return present;
}

world::voxel_type world::voxel::type_get()
{
  return type;
}

bool world::voxel::covering(world::voxel_type g_type)
{
  return ((present==common::signals::YES &&
	   (transparent()==common::signals::YES ? type==g_type : true))
	  ? common::signals::YES
	  : common::signals::NO);
}

bool world::voxel::transparent()
{
  if(type==VOX_WAWA
     || type==VOX_GLASS
     || type==VOX_LEAVES
     || type==VOX_UNI
     || type==VOX_DAS_HI){
    return common::signals::YES;
  }

  return common::signals::NO;
}
