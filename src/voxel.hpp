#ifndef VOXEL_H
#define VOXEL_H

#include "libs.hpp"
#include "common.hpp"
#include "vector.hpp"
#include "mesh.hpp"
#include "file.hpp"
#include "noise.hpp"

namespace world{
  enum voxel_type{
    VOX_NONE=0,
    VOX_GRASS=1,
    VOX_MUD=2,
    VOX_WOOD=3,
    VOX_STONE=4,
    VOX_BRICK=5,
    VOX_BARK=6,
    VOX_BARK_TOP=7,
    VOX_LEAVES=8,
    VOX_GLASS=9,
    VOX_SAND=10,
    VOX_SNOW=11,
    VOX_STEEL=12,
    VOX_LANTERN=13,
    VOX_WAWA=14,
    VOX_UNI=15,
    VOX_WOOL_WHITE=16,
    VOX_WOOL_GREY=17,
    VOX_WOOL_BLACK=18,
    VOX_WOOL_RED=19,
    VOX_WOOL_GREEN=20,
    VOX_WOOL_BLUE=21,
    VOX_WOOL_TEAL=22,
    VOX_WOOL_YELLOW=23,
    VOX_WOOL_ORANGE=24,
    VOX_WOOL_LAV=25,
    VOX_WOOL_PINK=26,
    VOX_DAS_HI=27
  };

  static const voxel_type LAST_VOXEL=VOX_DAS_HI;
  
  struct mesh_part{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
  };

  struct dvox_face{
    unsigned int bl;
    unsigned int tr;
    float texture;
    int offset;
  };
  
  struct corners{
    math::vector<float, 2> i;
    math::vector<float, 2> ii;
    math::vector<float, 2> iii;
    math::vector<float, 2> iv;
  };
  
  class voxel{
  public:
    typedef bool presence;
    
    typedef std::vector<float> vertices;
    typedef std::vector<unsigned int> indices;

    struct faces{
      bool north=common::signals::NO;
      bool south=common::signals::NO;
      bool east=common::signals::NO;
      bool west=common::signals::NO;
      bool up=common::signals::NO;
      bool down=common::signals::NO;
    };
    
    static const float SCALE;
    
    static const unsigned int ATLAS_WIDTH;
    static const unsigned int ATLAS_SCALE;
    
    voxel();
    voxel(presence, voxel_type);
    
    void presence_set(presence);
    void type_set(voxel_type);

    presence presence_get();

    voxel_type type_get();

    bool covering(voxel_type);
    bool transparent();
    
  private:
    presence present;
    voxel_type type;
  };

  class chunk_scheme;
  
  class chunk{
  public:
    static const unsigned int SIZE=32;

    chunk(const math::vector<float, 3>&, math::noise_2d&);
    
    void position_set(math::vector<float, 3>);
    void voxel_set(unsigned int, unsigned int, unsigned int, voxel::presence, voxel_type);

    void mesh_generate(chunk_scheme&);
    void mesh_generate_grid();
    
    void mesh_wipe();

    voxel voxel_get(unsigned int, unsigned int, unsigned int);
    
    math::vector<float, 3> position_get();

    graphics::voxel_mesh mesh;
    
  protected:
    bool empty;
    
    math::vector<float, 3> position;

    voxel data[SIZE][SIZE][SIZE];
    
    friend class chunk_scheme;
    
    std::vector<world::dvox_face> find_squares(voxel_type*, unsigned int, unsigned int, int);
  };

  class chunk_scheme{
  public:
    chunk_scheme(file::image_loader*);
    
    void render(math::vector<float, 3>, math::vector<float, 3>);
    void raycast(math::vector<float, 3>, math::vector<float, 3>, voxel_type);

    graphics::texture atlas_texture;
    
  private:
    static const unsigned int RENDER_LIST_SIZE=27;
    
    chunk_scheme();
    
    void chunk_render(unsigned int);

    void chunk_load(unsigned int);
    void chunk_unload(unsigned int);

    void render_list_update(const math::vector<float, 3>&, const math::vector<float, 3>&);
    void render_list_add(unsigned int);
    void render_list_remove(unsigned int);
    
    void unload_all();
    
    math::vector<float, 3> world_chunk_convert(math::vector<float, 3>);
    math::vector<float, 3> chunk_world_convert(math::vector<float, 3>);

    math::vector<float, 3> conversion_cycle(math::vector<float, 3>);
    
    unsigned int chunk_create(math::vector<float, 3>);
    int chunk_search(math::vector<float, 3>);
    
    unsigned int origin;
    
    file::image_loader* atlas;
    
    math::noise_2d noisemap;
    std::vector<chunk> chunks;
    
    int render_list[RENDER_LIST_SIZE];
    
    friend world::chunk;
    friend graphics::shape;
  };
}

#endif
