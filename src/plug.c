#ifndef PLUG_H
#define PLUG_H

#include "rl/raylib.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct
{
	size_t version;
	Vector3 pos;
	Camera camera;
	Texture2D texture;
	Model model;
	bool locked;
} Plug;

typedef void (*plug_init_fun)(Plug* plug, bool release);
typedef void (*plug_update_fun)(Plug* plug);
typedef bool (*plug_should_exit_fun)(Plug* plug);
typedef bool (*plug_should_reload_fun)(Plug* plug);
typedef void (*plug_on_hot_reload_fun)(Plug* plug);
typedef void (*plug_exit_fun)(Plug* plug);

#endif
#if __INCLUDE_LEVEL__ == 0

#include "rl/raylib.h"
#include "rl/rcamera.h"
#include <stdio.h>

#include "camera.c"
#include "resources.c"

Color sky_color = (Color){60, 150, 235, 255};

typedef enum
{
	CUBE_FACE_FRONT = 0,
	CUBE_FACE_BACK = 1,
	CUBE_FACE_BOTTOM = 2,
	CUBE_FACE_TOP = 3,
	CUBE_FACE_LEFT = 4,
	CUBE_FACE_RIGHT = 5
} CubeFace;

void map_face_uvs(Mesh* mesh, CubeFace face, int tex_y_start, int tex_y_end)
{
	if (mesh->texcoords == NULL)
		return;

	float v_min = (float)tex_y_start / (float)ATLAS_HEIGHT;
	float v_max = (float)tex_y_end / (float)ATLAS_HEIGHT;

	int start_vertex = (int)face * 4;

	for (int i = 0; i < 4; i++)
	{
		int v_idx = (start_vertex + i) * 2 + 1;
		float original_v = mesh->texcoords[v_idx];
		mesh->texcoords[v_idx] = v_min + (original_v * (v_max - v_min));
	}
}

void setup_cube_uvs(Mesh* mesh)
{
	map_face_uvs(mesh, CUBE_FACE_TOP, 0, 16);
	map_face_uvs(mesh, CUBE_FACE_BOTTOM, 32, 48);

	map_face_uvs(mesh, CUBE_FACE_FRONT, 16, 32);
	map_face_uvs(mesh, CUBE_FACE_BACK, 16, 32);
	map_face_uvs(mesh, CUBE_FACE_LEFT, 16, 32);
	map_face_uvs(mesh, CUBE_FACE_RIGHT, 16, 32);

	UpdateMeshBuffer(*mesh, 1, mesh->texcoords, 24 * 2 * sizeof(float), 0);
}

void plug_init(Plug* plug)
{
	plug->pos = (Vector3){0.0f, 0.0f, 0.0f};

	const int screenWidth = 800;
	const int screenHeight = 450;

	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI);
	InitWindow(screenWidth, screenHeight, "voxel game");

	Camera camera = {0};
	camera.position = (Vector3){6.0f, 6.0f, 6.0f};
	camera.target = (Vector3){0.0f, 2.0f, 0.0f};
	camera.up = (Vector3){0.0f, 1.0f, 0.0f};
	camera.fovy = 45.0f;
	camera.projection = CAMERA_PERSPECTIVE;

	plug->camera = camera;

	plug->texture = load_texture();

	Mesh mesh = GenMeshCube(2.0f, 2.0f, 2.0f);
	setup_cube_uvs(&mesh);
	Model model = LoadModelFromMesh(mesh);
	model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = plug->texture;

	plug->model = model;

	SetTargetFPS(60);

	plug->locked = false;

	SetExitKey(0);
}

void plug_on_hot_reload(Plug* plug)
{
	UnloadModel(plug->model);
	UnloadTexture(plug->texture);

	plug->texture = load_texture();

	Mesh mesh = GenMeshCube(2.0f, 2.0f, 2.0f);
	setup_cube_uvs(&mesh);
	Model model = LoadModelFromMesh(mesh);
	model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = plug->texture;

	plug->model = model;
}

void lock_cursor(Plug* plug)
{
	plug->locked = true;
	DisableCursor();
}

void unlock_cursor(Plug* plug)
{
	plug->locked = false;
	EnableCursor();
}

void update_controls(Plug* plug)
{
	bool just_locked = false;
	if (IsKeyPressed(KEY_ESCAPE) && plug->locked == true)
	{
		unlock_cursor(plug);
	}
	if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && plug->locked == false)
	{
		lock_cursor(plug);
		just_locked = true;
	}

	Vector2 mouse_position_delta;
	if (plug->locked && !just_locked)
	{
		mouse_position_delta = GetMouseDelta();
	}
	else
	{
		mouse_position_delta = (Vector2){0.0f, 0.0f};
	}
	update_camera(&plug->camera, plug->locked, mouse_position_delta);
}

void plug_update(Plug* plug)
{
	update_controls(plug);

	BeginDrawing();

	ClearBackground(sky_color);

	BeginMode3D(plug->camera);

	// DrawCube(plug->pos, 2.0f, 2.0f, 2.0f, RED);
	DrawCubeWires(plug->pos, 2.001f, 2.001f, 2.001f, BLACK);
	DrawModel(plug->model, (Vector3){0.0f, 0.0f, 0.0f}, 1.0, WHITE);

	// DrawTexture(plug->texture, 3.0f, 3.0f, WHITE);

	DrawGrid(10, 1.0f);

	EndMode3D();

	DrawRectangle(0, 0, 90, 35, RAYWHITE);
	DrawTextureEx(plug->texture, (Vector2){0.0f, 50.0f}, 0.0f, 4.0f, WHITE);
	DrawFPS(10, 10);

	EndDrawing();
}

bool plug_should_exit(Plug* _plug)
{
	(void)_plug;
	return WindowShouldClose();
}

bool plug_should_reload(Plug* _plug)
{
	(void)_plug;
	return IsKeyPressed(KEY_H);
}

void plug_exit(Plug* _plug)
{
	(void)_plug;
	CloseWindow();
}

#ifdef RELEASE

Plug plug = {0};

int main(void)
{
	plug_init(&plug, true);

	while (!plug_should_exit(&plug))
	{
		plug_update(&plug);
	}

	plug_exit(&plug);
}

#endif

#endif
