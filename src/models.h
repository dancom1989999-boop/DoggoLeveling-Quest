// 3D shapes and pictures made by this mod, on the game's own plain handle material.
#pragma once
#include "il2.h"
#include "models_list.h"
#include "pictures.h"
typedef struct { char shape, group; float v[9]; int colour; } Part;                  // place, size, turn
typedef struct { char g; V3 at; } Pivot;
typedef struct { const char *id, *name; char moves; int price, need; const Part *parts; int count; const uint32_t *colours; int colour_count; const Pivot *pivots; int skin; } Model;
extern const Model models[];

void  models_init(void);
void  models_again(void);                                    // other graphics: all shapes are made again
void *cosmetics(void);                                       // the game's Cosmetics, 0 if there is none
void *mesh_of(int model, char group);
void *paint_of(int model);                                   // 0 = not ready yet
void *picture(int id);
void *texture_raw(const unsigned char *rgba, int w, int h, int repeat);
void *texture_packed(const unsigned char *data, int bytes, int w, int h, int format);    // bytes that are already packed for the headset
void *texture_levels(const unsigned char *data, int bytes, int w, int h, int format, int levels);
void *texture_small(const unsigned char *data, int bytes, int w, int h, int format);     // the same, with all smaller copies in the bytes
void *material_like(void *material);
void *shader_material(const char *shader);
void  material_tint(void *material, float r, float g, float b, float alpha);      // more than 1 is brighter than the picture
int   material_colour(void *material, float *rgba);          // 0 = it has none
void  mesh_colours(void *mesh, const float *rgba, int n);
void  texture_slant(void *texture, int n);
void  material_queue(void *material, int when);
void  material_picture_only(void *material, void *texture);
void  material_map(void *material, const char *name, void *texture);         // "_BumpMap", "_EmissionMap"; no picture is allowed too
void  tr_under(void *tr, void *parent);                      // stays where it is in the world
void  tr_into(void *tr, void *parent);                       // keeps its numbers: they now count from the parent
void  material_picture(void *material, void *texture, void *glow, float repeat);
V3    pivot_of(int model, char group);
/// A new object with this look. parent 0 = in the world.
void *thing(const char *name, void *parent, V3 at, void *mesh, void *material);
void *mesh_raw(const V3 *v, const V3 *n, const float *uv, int vn, const int *t, int tn);    // a shape from plain numbers; nothing keeps it
/// Moves the corners of such a shape. The two lists are made the first time and used again.
void  mesh_move(void *mesh, uint32_t *va, uint32_t *na, const V3 *v, const V3 *n, int vn);
void *simple_thing(int model);
/// All these parts of a model in one shape, each put and turned like this: one thing to draw instead of ten. Nothing keeps it.
void *mesh_posed(int model, const char *groups, const V3 *at, const Q4 *turn);
void  go_mesh(void *go, void *mesh);                         // another shape for something made with thing()
int   flesh_of(char group, void **mesh, void **material);    // the Frost Titan's smooth body
void *go_transform(void *go);
void  go_show(void *go, int on);
void  tr_local(void *tr, V3 at);
void  tr_turn(void *tr, Q4 turn);
V3    tr_point(void *tr, V3 local);
// The arenas: many boxes in one shape.
void  mesh_start(void);
void  mesh_box(V3 at, V3 half, Q4 turn, int stripe, int stripes);
void *mesh_done(void);
void *material_of(const uint32_t *colours, int n, int picture);
int   models_ready(void);
void *glow_picture(int id, float glow, float from);
void *glow_picture_by(int id, float glow, float from, float *(*by)(int w, int h));      // painted again: see models.c
/// The floor below this point that is closest to this height.
int   ground(V3 from, float down, float near, float *y);
