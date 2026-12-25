#include "libs.hpp"
#include "logging.hpp"
#include "mesh.hpp"

graphics::shape::shape():
  vertices({}),
  indices({})
{
  buffers_generate();
  attributes_set();
}

graphics::shape::shape(std::vector<float> g_vertices, std::vector<unsigned int> g_indices):
  vertices(g_vertices),
  indices(g_indices)
{
  buffers_generate();
  attributes_set();
}

void graphics::shape::attributes_set()
{
  glBindVertexArray(vertex_array);

  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)0);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)(2*sizeof(float)));

  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);

  glBindVertexArray(0);
}

void graphics::shape::render(graphics::texture* g_texture)
{
  if(g_texture){g_texture->use();}

  glBindVertexArray(vertex_array);
  glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
}

void graphics::shape::buffers_generate()
{
  glGenVertexArrays(1, &vertex_array);
  glGenBuffers(1, &vertex_buffer);
  glGenBuffers(1, &element_buffer);

  buffers_bind();
}

void graphics::shape::set(std::vector<float> g_vertices)
{
  std::copy(g_vertices.begin(), g_vertices.end(), vertices.begin());

  buffers_bind();
}

void graphics::shape::set(std::vector<float> g_vertices, std::vector<unsigned int> g_indices)
{
  vertices=g_vertices;
  indices=g_indices;
  
  buffers_bind();
}

void graphics::shape::wipe()
{
  vertices.clear();
  indices.clear();

  buffers_bind();
}

std::vector<float> graphics::shape::vertices_get()
{
  return vertices;
}

std::vector<unsigned int> graphics::shape::indices_get()
{
  return indices;
}

void graphics::shape::buffers_bind()
{
  glBindVertexArray(vertex_array);

  glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
  glBufferData(GL_ARRAY_BUFFER, vertices.size()*sizeof(float), &vertices[0], GL_STATIC_DRAW);
  
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, element_buffer);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size()*sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);
  
  glBindVertexArray(0); 
}
