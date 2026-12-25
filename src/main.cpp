#include "libs.hpp"
#include "flags.hpp"
#include "logging.hpp"
#include "windows.hpp"
#include "graphics.hpp"
#include "management.hpp"
#include "options.hpp"
#include "blurbs.hpp"
#include "file.hpp"
#include "shader.hpp"
#include "asset-path.hpp"
#include "texture.hpp"
#include "projection.hpp"
#include "camera.hpp"
#include "time.hpp"
#include "mesh.hpp"
#include "obj.hpp"
#include "voxel.hpp"
#include "../config.h"

float inc=0;

std::vector<float> blocktype_vertices=
  {
    -1, -1, 0, 0,
    -1, (1/8.0)-1, 0, 1,
    (1/8.0)-1, (1/8.0)-1, 1, 1,
    (1/8.0)-1, -1, 1, 0
  };

std::vector<unsigned int> blocktype_indices=
  {
    0, 1, 2, 2, 3, 0
  };

class test_node: public windows::node{
public:
  test_node(const windows::window& g_window):
    node(g_window),
    shawafile("textures/spritesheet.png"),
    cam(math::vector<float, 3>({3*world::voxel::SCALE, (world::chunk::SIZE-1)*world::voxel::SCALE, 3*world::voxel::SCALE}), math::quat<float>(cos(0), 0, 0, sin(0)), 50, 1, 1600),
    local_handle(window_get()),
    cursor(1)
  {
    init();
  }

  ~test_node()
  {
    delete vertex;
    delete fragment;
    delete vertex_ui;
    delete fragment_ui;
    delete ui_shader;
    delete shawader;
    delete blocktype;
    delete chunks;
  }

  void quickly()
  {
    const float speed=10*world::voxel::SCALE;
    const float turn=10;
    
    math::vector<float, 3> p=cam.position_get();

    events::keyboard::event w=superior_get()->node_key_get(this, events::keyboard::KB_KEY_W);
    events::keyboard::event a=superior_get()->node_key_get(this, events::keyboard::KB_KEY_A);
    events::keyboard::event s=superior_get()->node_key_get(this, events::keyboard::KB_KEY_S);
    events::keyboard::event d=superior_get()->node_key_get(this, events::keyboard::KB_KEY_D);

    events::keyboard::event up=superior_get()->node_key_get(this, events::keyboard::KB_KEY_UP);
    events::keyboard::event down=superior_get()->node_key_get(this, events::keyboard::KB_KEY_DOWN);
    events::keyboard::event left=superior_get()->node_key_get(this, events::keyboard::KB_KEY_LEFT);
    events::keyboard::event right=superior_get()->node_key_get(this, events::keyboard::KB_KEY_RIGHT);    
    if(w.state==events::keyboard::KB_KEY_PRESSED){
      cam.position_set(p+cam.forward_get()*(speed*wtime::now()));
    }
    if(a.state==events::keyboard::KB_KEY_PRESSED){
      cam.position_set(p-cam.left_get()*(speed*wtime::now()));
    }
    if(s.state==events::keyboard::KB_KEY_PRESSED){
      cam.position_set(p-cam.forward_get()*(speed*wtime::now()));
    }
    if(d.state==events::keyboard::KB_KEY_PRESSED){
      cam.position_set(p+cam.left_get()*(speed*wtime::now()));
    }

    if(up.state==events::keyboard::KB_KEY_PRESSED){
      cam.rotate(0, 5*(turn*wtime::now()), 0);
    }
    if(down.state==events::keyboard::KB_KEY_PRESSED){
      cam.rotate(0, -5*(turn*wtime::now()), 0);
    }
    if(left.state==events::keyboard::KB_KEY_PRESSED){
      cam.rotate(0, 0, 5*(turn*wtime::now()));
    }
    if(right.state==events::keyboard::KB_KEY_PRESSED){
      cam.rotate(0, 0, -5*(turn*wtime::now()));
    }

    if(superior_get()->node_key_get(this, events::keyboard::KB_KEY_Z).state==events::keyboard::KB_KEY_PRESSED){
      cam.rotate(0, atan(identity.get_mouse_y())*2, -atan(identity.get_mouse_x())*2);
    }
  }
  
  void window_respond(events::keyboard::event given)
  {
    quickly();
    
    if(local_handle.hold()==common::signals::SUCCESS && given.state==events::keyboard::KB_KEY_PRESSED){
      if(given.bkey==events::keyboard::KB_KEY_ESCAPE){
	int mode=GL_FILL;
	glGetIntegerv(GL_POLYGON_MODE,&mode);

	switch(mode){
	case GL_FILL:
	  glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	  break;
	case GL_LINE:
	  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	  break;
	default: break;
	}
      }

      if(given.bkey==events::keyboard::KB_KEY_ENTER){
	chunks->raycast(cam.position_get(), cam.forward_get(), cursor);
      }

      if(given.bkey==events::keyboard::KB_KEY_TAB){
	cursor=(cursor+1)%(world::LAST_VOXEL+1);
	if(cursor==world::VOX_NONE){cursor=cursor+1;}
      }

      if(given.bkey==events::keyboard::KB_KEY_BACKSPACE){
	chunks->raycast(cam.position_get(), cam.forward_get(), world::voxel_type::VOX_NONE);
      }
    }

    local_handle.drop();
  }
  
  void window_update()
  {
    logging::log pen("window_update", "test_node", false);

    inc+=25*wtime::now();

    quickly();
    wtime::reset();

    float texture_offset_x=(cursor%world::voxel::ATLAS_WIDTH)/(float)(world::voxel::ATLAS_WIDTH);
    float texture_offset_y=1-(1+(cursor/world::voxel::ATLAS_WIDTH))/(float)(world::voxel::ATLAS_WIDTH);
    float unit=1/(float)(world::voxel::ATLAS_WIDTH);

    blocktype_vertices[2]=texture_offset_x;
    blocktype_vertices[3]=texture_offset_y;

    blocktype_vertices[6]=texture_offset_x;
    blocktype_vertices[7]=texture_offset_y+unit;

    blocktype_vertices[10]=texture_offset_x+unit;
    blocktype_vertices[11]=texture_offset_y+unit;

    blocktype_vertices[14]=texture_offset_x+unit;
    blocktype_vertices[15]=texture_offset_y;
    
    if(local_handle.hold()==graphics::gl_handle::SUCCESS){
      local_handle.clear();
      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

      glUseProgram(shawader->get());
      
      glUniformMatrix4fv(glGetUniformLocation(shawader->get(), "view"), 1, GL_FALSE, cam.view_get()->address());
      glUniformMatrix4fv(glGetUniformLocation(shawader->get(), "projection"), 1, GL_FALSE, cam.projection_get(window_get()->get_width()/(float)window_get()->get_height())->address());

      chunks->render(cam.position_get(), cam.forward_get());

      blocktype->set(blocktype_vertices, blocktype_indices);
      
      glUseProgram(ui_shader->get());
      blocktype->render(&(chunks->atlas_texture));
      
      local_handle.drop();
    }
  }
  
  void init()
  { 
    if(local_handle.hold()==graphics::gl_handle::SUCCESS){
      vertex=new graphics::obj_shader("shaders/vertex-voxel.glsl", graphics::obj_shader_type::VERTEX);
      vertex_ui=new graphics::obj_shader("shaders/vertex-2d.glsl", graphics::obj_shader_type::VERTEX);
      fragment=new graphics::obj_shader("shaders/fragment-voxel.glsl", graphics::obj_shader_type::FRAGMENT);
      fragment_ui=new graphics::obj_shader("shaders/fragment-default.glsl", graphics::obj_shader_type::FRAGMENT);
      shawader=new graphics::shader(vertex, fragment);
      ui_shader=new graphics::shader(vertex_ui, fragment_ui);
      
      chunks=new world::chunk_scheme(&shawafile);

      blocktype=new graphics::shape(blocktype_vertices, blocktype_indices);

      glClearColor(0.5, 0.5, 0.7, 1);

      glEnable(GL_DEPTH_TEST);
      glEnable(GL_BLEND);
      
      glEnable(GL_CULL_FACE);
      glCullFace(GL_BACK);
      glFrontFace(GL_CW);
      
      local_handle.drop();
    }
  }
private:      
  graphics::gl_handle local_handle;

  unsigned int shawa_vbo;
  unsigned int shawa_vao;
  unsigned int shawa_ebo;

  file::image_loader shawafile;

  world::chunk_scheme* chunks;
  world::voxel_type cursor;

  graphics::shape* blocktype;
  
  graphics::camera cam;
  
  graphics::obj_shader* vertex;
  graphics::obj_shader* fragment;
  graphics::obj_shader* vertex_ui;
  graphics::obj_shader* fragment_ui;
  graphics::shader* shawader;
  graphics::shader* ui_shader;
};

int main(int argc, char** argv)
{
  options::parse(argc, argv);
  blurbs::banner();

  windows::manager manager;

  test_node* my_win=new test_node(windows::window(640, 480, "Wawacraft:Evolved v"+common::PROGRAM_VERSION+" [Anticlockwise!]"));

  manager.nodes_add(my_win);
  
  while(manager.nodes_present()){
    manager.cycle();
  }
  
  windows::reserve::end();
  
  return 0;
}
