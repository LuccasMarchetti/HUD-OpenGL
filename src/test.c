/*
   The MIT License (MIT)
   
   Copyright (c) 2021 NXP
   
   Permission is hereby granted, free of charge, to any person obtaining
   a copy of this software and associated documentation files (the
   "Software"), to deal in the Software without restriction, including
   without limitation the rights to use, copy, modify, merge, publish,
   distribute, sublicense, and/or sell copies of the Software, and to
   permit persons to whom the Software is furnished to do so, subject to
   the following conditions:

   The above copyright notice and this permission notice shall be
   included in all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
   NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
   LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
   OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
   WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <math.h>
#include <float.h>
#include <signal.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <screen/screen.h>
#include <sys/mman.h>


#define TINYOBJ_LOADER_C_IMPLEMENTATION
#include "tinyobj_loader_c.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NEON
#include "stb_image.h"
#define PI  3.1415926535897932384626433832795f
#define DEGTORAD 0.017453292519943295769236907684886f

typedef struct
{
	GLfloat   m[4][4];
} ESMatrix;

typedef struct {
	GLuint vb;
	int numTriangles;
} DrawObject;

static screen_context_t screen_ctx;
static screen_window_t screen_win;
static EGLDisplay egl_display;
static EGLContext egl_ctx;
static EGLSurface egl_surface;
static int win_size[2];
static bool keeprun = true;

static GLfloat angle = 0.0f;
static GLuint textureId_map = 0;
static GLuint textureId_clk = 0;
static GLuint textureId_nle = 0;
static GLuint textureId_car = 0;

static GLfloat bmin[3], bmax[3];
static GLfloat* vb;
static DrawObject gDrawObject;

static GLuint program;
static GLuint m_hMVMatLoc;
static GLuint m_hMVPMatLoc;
static GLuint m_htimeLoc;
static GLuint m_hopenlightLoc;
static GLuint m_hlightposLoc;
static GLuint m_hviewposLoc;
static GLfloat ltime=0;

static const GLfloat Identity[16] =
{
  1.0f, 0.0f, 0.0f, 0.0f,
  0.0f, 1.0f, 0.0f, 0.0f,
  0.0f, 0.0f, 1.0f, 0.0f,
  0.0f, 0.0f, 0.0f, 1.0f
};

static GLfloat TmpMatrix[16];
static GLfloat TmpMatrix_2[16];
static GLfloat ModelViewProjectionMatrix[16];
static GLfloat ProjectionMatrix[16];
static GLfloat Pers_ProjectionMatrix[16];

static GLfloat g_vertexPositions[12] = {0.0};
static GLfloat g_vertexTexCoords[8] = {1.0f,0.0f,0.0f,0.0f,1.0f,1.0f,0.0f,1.0f}; 
static GLfloat g_vertexPositions_clk[12] = {0.0};
static GLfloat g_vertexPositions_nle[12] = {0.0}; 
static int g_backw, g_backh, g_clkw, g_clkh, g_nlew, g_nleh;

static void compileprog(void)
{
	const char *vsrc =
		"#version 300 es\n"
		"precision highp float;\n"
		"uniform mat4 g_matMV;\n"
		"uniform mat4 g_matMVP;\n"
		"layout(location = 0) in vec3 VertexPosition;\n"
		"layout(location = 1) in vec2 VertexTextureCoord;\n"
		"layout(location = 2) in vec3 VertexNormal;\n"
		"out vec2 FragTextureCoord;\n"
		"out vec3 FragNormal;\n"
		"out vec3 FragPos;\n"
		"void main()\n"
		"{\n"
		"FragTextureCoord = VertexTextureCoord;\n"
		"FragPos = vec3(g_matMV*vec4(VertexPosition,1.0));\n"
		"FragNormal = normalize(transpose(inverse(mat3(g_matMV)))*VertexNormal);\n"
		"gl_Position = g_matMVP*vec4(VertexPosition,1.0);\n"
		"}\n";

	const char *fsrc =
		"#version 300 es\n"
		"precision highp float;\n"
		"uniform sampler2D Texture;\n"
		"uniform float time;\n"
		"uniform bool openlight;\n"
		"uniform vec3 lightPos;\n"
		"uniform vec3 viewPos;\n"
		"in vec2 FragTextureCoord;\n"
		"in vec3 FragNormal;\n"
		"in vec3 FragPos;\n"
		"layout(location = 0) out vec4 fragColor;\n"
		"void main()\n"
		"{ if(time!=0.0){\n"
		"vec2 p = vec2(FragTextureCoord.x-0.5, FragTextureCoord.y-0.5);"
		"float a = atan(p.y, p.x);\n"
		"float r = length(p);\n"
		"vec2 uv = vec2( 0.3/r + 0.1*time, a/3.1415927 );\n"
		"vec3 col = texture(Texture, uv).xyz;\n"
		" col = col*(1.0+r);\n"
		"fragColor = vec4( col, 1.0 );}\n"
		"else{\n"
		"if(!openlight)\n"
		"fragColor = texture(Texture, FragTextureCoord);\n"
		"else{\n"
		"vec3 col = texture(Texture, FragTextureCoord).xyz;\n"
		"vec3 amb = (0.4*col);\n"
		"vec3 lightdir = normalize(lightPos - FragPos);\n"
		"vec3 norml = normalize(FragNormal);\n"
		"float diff = max(dot(lightdir, norml), 0.0);\n"
		"vec3 diffuse = diff*col;\n"
		"vec3 viewdir = normalize(viewPos - FragPos);\n"
		"vec3 halfdir = normalize(lightdir+viewdir);\n"
		"float tmp= max(dot(norml, halfdir), 0.0);\n"
		"float spec = pow(tmp, 102.0);\n"
		"vec3 specular = vec3(0.5)*spec;\n"
		"fragColor = vec4(amb+specular+diffuse, 1.0);}\n"
		"}\n"
		"}\n";

	GLuint vshader, fshader;
	char log[1024];
	GLsizei len;

	program = glCreateProgram();

	vshader = glCreateShader(GL_VERTEX_SHADER);
	glAttachShader(program, vshader);
	glShaderSource(vshader, 1, (const char**)&vsrc, NULL);
	glCompileShader(vshader);
	glGetShaderInfoLog(vshader, sizeof(log), &len, log);
	printf("%s", log);

	fshader = glCreateShader(GL_FRAGMENT_SHADER);
	glAttachShader(program, fshader);
	glShaderSource(fshader, 1, (const char**)&fsrc, NULL);
	glCompileShader(fshader);
	glGetShaderInfoLog(fshader, sizeof(log), &len, log);
	printf("%s", log);

	glLinkProgram(program);
	glGetProgramInfoLog(program, sizeof(log), &len, log);
	printf("%s", log);

	glUseProgram(program);

	m_hMVMatLoc = glGetUniformLocation(program, "g_matMV");
	m_hMVPMatLoc = glGetUniformLocation(program, "g_matMVP");
	m_htimeLoc = glGetUniformLocation(program, "time");
	m_hopenlightLoc = glGetUniformLocation(program, "openlight");
	m_hlightposLoc = glGetUniformLocation(program, "lightpos");
	m_hviewposLoc = glGetUniformLocation(program, "viewpos");
}

static void esMatrixMultiply(ESMatrix *result, ESMatrix *srcA, ESMatrix *srcB)
{
	ESMatrix    tmp;
	int         i;

	for ( i = 0; i < 4; i++ )
	{
		tmp.m[i][0] =  ( srcA->m[i][0] * srcB->m[0][0] ) +
			( srcA->m[i][1] * srcB->m[1][0] ) +
			( srcA->m[i][2] * srcB->m[2][0] ) +
			( srcA->m[i][3] * srcB->m[3][0] ) ;

		tmp.m[i][1] =  ( srcA->m[i][0] * srcB->m[0][1] ) +
			( srcA->m[i][1] * srcB->m[1][1] ) +
			( srcA->m[i][2] * srcB->m[2][1] ) +
			( srcA->m[i][3] * srcB->m[3][1] ) ;

		tmp.m[i][2] =  ( srcA->m[i][0] * srcB->m[0][2] ) +
			( srcA->m[i][1] * srcB->m[1][2] ) +
			( srcA->m[i][2] * srcB->m[2][2] ) +
			( srcA->m[i][3] * srcB->m[3][2] ) ;

		tmp.m[i][3] =  ( srcA->m[i][0] * srcB->m[0][3] ) +
			( srcA->m[i][1] * srcB->m[1][3] ) +
			( srcA->m[i][2] * srcB->m[2][3] ) +
			( srcA->m[i][3] * srcB->m[3][3] ) ;
	}

	memcpy ( result, &tmp, sizeof ( ESMatrix ) );
}

static void frustum(GLfloat *result, GLfloat left, GLfloat right, GLfloat bottom, GLfloat top, GLfloat nearZ, GLfloat farZ)
{
	GLfloat       deltaX = right - left;
	GLfloat       deltaY = top - bottom;
	GLfloat       deltaZ = farZ - nearZ;
	ESMatrix    *frust = (ESMatrix*)result;

	if ( ( nearZ <= 0.0f ) || ( farZ <= 0.0f ) ||
			( deltaX <= 0.0f ) || ( deltaY <= 0.0f ) || ( deltaZ <= 0.0f ) )
	{
		return;
	}

	frust->m[0][0] = 2.0f * nearZ / deltaX;
	frust->m[0][1] = frust->m[0][2] = frust->m[0][3] = 0.0f;

	frust->m[1][1] = 2.0f * nearZ / deltaY;
	frust->m[1][0] = frust->m[1][2] = frust->m[1][3] = 0.0f;

	frust->m[2][0] = ( right + left ) / deltaX;
	frust->m[2][1] = ( top + bottom ) / deltaY;
	frust->m[2][2] = - ( nearZ + farZ ) / deltaZ;
	frust->m[2][3] = -1.0f;

	frust->m[3][2] = -2.0f * nearZ * farZ / deltaZ;
	frust->m[3][0] = frust->m[3][1] = frust->m[3][3] = 0.0f;
}

static void create_frustum(GLfloat* result,  float fovy, float aspect, float znear, float zfar)
{
	GLfloat frustumW, frustumH;
	frustumH = tanf ( fovy / 360.0f * PI ) * znear;
	frustumW = frustumH * aspect;
	frustum(result, -frustumW, frustumW, -frustumH, frustumH, znear, zfar);
}

static void Ortho(GLfloat *result, GLfloat left, GLfloat right, GLfloat bottom, GLfloat top, GLfloat znear, GLfloat zfar)
{
	GLfloat       deltaX = right - left;
	GLfloat       deltaY = top - bottom;
	GLfloat       deltaZ = zfar - znear;
	ESMatrix    *ortho = (ESMatrix*)result;

	if ( ( deltaX == 0.0f ) || ( deltaY == 0.0f ) || ( deltaZ == 0.0f ) )
	{
		printf("bad parameter Ortho\n");
		return;
	}

	memset ((void*)ortho, 0x0, sizeof ( ESMatrix ) );
	ortho->m[0][0] = 1.0f;
	ortho->m[1][1] = 1.0f;
	ortho->m[2][2] = 1.0f;
	ortho->m[3][3] = 1.0f;

	ortho->m[0][0] = 2.0f / deltaX;
	ortho->m[3][0] = - ( right + left ) / deltaX;
	ortho->m[1][1] = 2.0f / deltaY;
	ortho->m[3][1] = - ( top + bottom ) / deltaY;
	ortho->m[2][2] = -2.0f / deltaZ;
	ortho->m[3][2] = - ( znear + zfar ) / deltaZ;
}

static void matrix_rmultiply(const GLfloat *A, GLfloat *B)
{
	esMatrixMultiply((ESMatrix *)B, (ESMatrix *)B, (ESMatrix *)A);
}

void esRotate(ESMatrix *result, GLfloat angle, GLfloat x, GLfloat y, GLfloat z)
{
	GLfloat sinAngle, cosAngle;
	GLfloat mag = sqrtf ( x * x + y * y + z * z );

	sinAngle = sinf ( angle * PI / 180.0f );
	cosAngle = cosf ( angle * PI / 180.0f );

	if ( mag > 0.0f )
	{
		GLfloat xx, yy, zz, xy, yz, zx, xs, ys, zs;
		GLfloat oneMinusCos;
		ESMatrix rotMat;

		x /= mag;
		y /= mag;
		z /= mag;

		xx = x * x;
		yy = y * y;
		zz = z * z;
		xy = x * y;
		yz = y * z;
		zx = z * x;
		xs = x * sinAngle;
		ys = y * sinAngle;
		zs = z * sinAngle;
		oneMinusCos = 1.0f - cosAngle;

		rotMat.m[0][0] = ( oneMinusCos * xx ) + cosAngle;
		rotMat.m[0][1] = ( oneMinusCos * xy ) - zs;
		rotMat.m[0][2] = ( oneMinusCos * zx ) + ys;
		rotMat.m[0][3] = 0.0F;

		rotMat.m[1][0] = ( oneMinusCos * xy ) + zs;
		rotMat.m[1][1] = ( oneMinusCos * yy ) + cosAngle;
		rotMat.m[1][2] = ( oneMinusCos * yz ) - xs;
		rotMat.m[1][3] = 0.0F;

		rotMat.m[2][0] = ( oneMinusCos * zx ) - ys;
		rotMat.m[2][1] = ( oneMinusCos * yz ) + xs;
		rotMat.m[2][2] = ( oneMinusCos * zz ) + cosAngle;
		rotMat.m[2][3] = 0.0F;

		rotMat.m[3][0] = 0.0F;
		rotMat.m[3][1] = 0.0F;
		rotMat.m[3][2] = 0.0F;
		rotMat.m[3][3] = 1.0F;

		esMatrixMultiply ( result, &rotMat, result );
	}
}

static void rotate_x(GLfloat *A, float angle)
{
	esRotate((ESMatrix*)A, angle, 1.0, 0.0, 0.0);	
}

static void rotate_y(GLfloat *A, float angle)
{
	esRotate((ESMatrix*)A, angle, 0.0, 1.0, 0.0);	
}

static void rotate_z(GLfloat *A, float angle)
{
	esRotate((ESMatrix *)A, angle, 0.0, 0.0, 1.0);	
}

static GLfloat *translation(GLfloat *result, GLfloat x, GLfloat y, GLfloat z)
{
	ESMatrix *tmp = (ESMatrix *)result; 
	memset ( result, 0x0, sizeof ( ESMatrix ) );
	tmp->m[0][0] = 1.0f;
	tmp->m[1][1] = 1.0f;
	tmp->m[2][2] = 1.0f;
	tmp->m[3][3] = 1.0f;
	tmp->m[3][0] = x;
	tmp->m[3][1] = y;
	tmp->m[3][2] = z;
}

static char* mmap_file(size_t* len, const char* filename) 
{
	FILE* f;
	long file_size;
	struct stat sb;
	char* p;
	int fd;

	(*len) = 0;

	f = fopen(filename, "r");
	if (!f)
	{
		perror("open");
		return NULL;
	}
	fseek(f, 0, SEEK_END);
	file_size = ftell(f);
	fclose(f);

	fd = open(filename, O_RDONLY);
	if (fd == -1) {
		perror("open");
		return NULL;
	}

	if (fstat(fd, &sb) == -1) {
		perror("fstat");
		return NULL;
	}

	if (!S_ISREG(sb.st_mode)) {
		fprintf(stderr, "%s is not a file\n", "lineitem.tbl");
		return NULL;
	}

	p = (char*)mmap(0, (size_t)file_size, PROT_READ, MAP_SHARED, fd, 0);

	if (p == MAP_FAILED) {
		perror("mmap");
		return NULL;
	}

	if (close(fd) == -1) {
		perror("close");
		return NULL;
	}

	(*len) = (size_t)file_size;

	return p;
}

static char *get_dirname(char *path)
{
	char *last_delim = NULL;

	if (path == NULL) {
		return path;
	}

#if defined(_WIN32)
	/* TODO: Unix style path */
	last_delim = strrchr(path, '\\');
#else
	last_delim = strrchr(path, '/');
#endif

	if (last_delim == NULL) {
		/* no delimiter in the string. */
		return path;
	}

	/* remove '/' */
	last_delim[0] = '\0';

	return path;
}

static void get_file_data(const char* filename, const int is_mtl, const char *obj_filename, char** data, size_t* len) 
{
	if (!filename) {
		fprintf(stderr, "null filename\n");
		(*data) = NULL;
		(*len) = NULL;
	}

	const char* ext = strrchr(filename, '.');

	size_t data_len = 0;

	if (strcmp(ext, ".gz") == 0) {
		assert(0); /* todo */

	} else {

		char *basedirname = NULL;

		char tmp[1024];
		memset(tmp, '\0', 30);
		tmp[0] = '\0';

		/* For .mtl, extract base directory path from .obj filename and append .mtl filename */
		if (is_mtl && obj_filename) {
			/* my_strdup is from tinyobjloader-c.h implementation(since strdup is not a C standard library function */
			basedirname = my_strdup(obj_filename, strlen(obj_filename));
			basedirname = get_dirname(basedirname);
			printf("basedirname = %s\n", basedirname);
		}

		if (basedirname) {
			strncpy(tmp, basedirname, strlen(basedirname));

#if defined(_WIN32)
			strncat(tmp, "/", 1023 - strlen(tmp));
#else
			strncat(tmp, "/", 1023 - strlen(tmp));
#endif
			strncat(tmp, filename, 1023 - strlen(tmp));
			tmp[strlen(tmp)] = '\0';
		} else {
			strncpy(tmp, filename, strlen(filename));
			tmp[strlen(tmp)] = '\0';
		}

		printf("tmp = %s\n", tmp);

		if (basedirname) {
			free(basedirname);
		}

		*data = mmap_file(&data_len, tmp);
	}

	(*len) = data_len;
}

static int LoadObjAndConvert(float bmin[3], float bmax[3],const char* filename) 
{
	tinyobj_attrib_t attrib;
	tinyobj_shape_t* shapes = NULL;
	tinyobj_material_t* materials = NULL;
	tinyobj_vertex_index_t idx0,idx1,idx2;
	
	size_t num_shapes, num_materials, num_triangles,  face_offset = 0 , i, k, f;
	float v[3][3], vt[3][2], n[3][3];
	/* 9 = pos(3float), normal(3float), tex cord(3float, two used for tex cord) */ 
	size_t stride = 9;
        int f0,f1,f2;
 
	bmin[0] = bmin[1] = bmin[2] = FLT_MAX;
	bmax[0] = bmax[1] = bmax[2] = -FLT_MAX;

	int ret = tinyobj_parse_obj(&attrib, &shapes, &num_shapes, &materials,
			&num_materials, filename, get_file_data, TINYOBJ_FLAG_TRIANGULATE);
	if (ret != TINYOBJ_SUCCESS) 
		return 0;
	/* Assume triangulated face. */
	num_triangles = attrib.num_face_num_verts;
	gDrawObject.numTriangles = num_triangles;

	vb = (float*)malloc(sizeof(float) * stride * num_triangles * 3);
	if(vb == NULL)
		return 0;

	for (i = 0; i < attrib.num_face_num_verts; i++) 
	{
		assert(attrib.face_num_verts[i] % 3 ==0); /* assume all triangle faces. */

		for (f = 0; f < (size_t)attrib.face_num_verts[i] / 3; f++) 
		{
			idx0 = attrib.faces[face_offset + 3 * f + 0];
			idx1 = attrib.faces[face_offset + 3 * f + 1];
			idx2 = attrib.faces[face_offset + 3 * f + 2];

			for (k = 0; k < 3; k++) 
			{
				f0 = idx0.v_idx;
				f1 = idx1.v_idx;
				f2 = idx2.v_idx;
				v[0][k] = attrib.vertices[3 * (size_t)f0 + k];
				v[1][k] = attrib.vertices[3 * (size_t)f1 + k];
				v[2][k] = attrib.vertices[3 * (size_t)f2 + k];
			}

			for (k = 0; k < 2; k++) 
			{
				f0 = idx0.vt_idx;
				f1 = idx1.vt_idx;
				f2 = idx2.vt_idx;
				vt[0][k] = attrib.texcoords[2 * (size_t)f0 + k];
				vt[1][k] = attrib.texcoords[2 * (size_t)f1 + k];
				vt[2][k] = attrib.texcoords[2 * (size_t)f2 + k];
				bmin[k] = (v[0][k] < bmin[k]) ? v[0][k] : bmin[k];
                               bmin[k] = (v[1][k] < bmin[k]) ? v[1][k] : bmin[k];
                               bmin[k] = (v[2][k] < bmin[k]) ? v[2][k] : bmin[k];
                               bmax[k] = (v[0][k] > bmax[k]) ? v[0][k] : bmax[k];
                               bmax[k] = (v[1][k] > bmax[k]) ? v[1][k] : bmax[k];
                               bmax[k] = (v[2][k] > bmax[k]) ? v[2][k] : bmax[k];

			}

			if (attrib.num_normals > 0) 
			{
				int f0 = idx0.vn_idx;
				int f1 = idx1.vn_idx;
				int f2 = idx2.vn_idx;
				if (f0 >= 0 && f1 >= 0 && f2 >= 0) 
				{
					for (k = 0; k < 3; k++)
					{
						n[0][k] = attrib.normals[3 * (size_t)f0 + k];
						n[1][k] = attrib.normals[3 * (size_t)f1 + k];
						n[2][k] = attrib.normals[3 * (size_t)f2 + k];
					}
				} else 
					printf("NEDD CalcNormal");
			} else 
				printf("NEDD CalcNormal");
			
			for (k = 0; k < 3; k++) 
			{
				vb[(3 * i + k) * stride + 0] = v[k][0];
				vb[(3 * i + k) * stride + 1] = v[k][1];
				vb[(3 * i + k) * stride + 2] = v[k][2];
				vb[(3 * i + k) * stride + 3] = n[k][0];
				vb[(3 * i + k) * stride + 4] = n[k][1];
				vb[(3 * i + k) * stride + 5] = n[k][2];

				vb[(3 * i + k) * stride + 6] = vt[k][0];
				vb[(3 * i + k) * stride + 7] = 1.0-vt[k][1];
			}
		}
		/* You can access per-face material through attrib.material_ids[i] */
		face_offset += (size_t)attrib.face_num_verts[i];
	}

	glGenBuffers(1, &gDrawObject.vb);
	glBindBuffer(GL_ARRAY_BUFFER, gDrawObject.vb);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(gDrawObject.numTriangles * 3 * 9 * sizeof(float)),
			vb, GL_STATIC_DRAW);
	free(vb);
	tinyobj_attrib_free(&attrib);
	tinyobj_shapes_free(shapes, num_shapes);
	tinyobj_materials_free(materials, num_materials);
	return 1;
}

static int  openglesinit(int width, int height)
{
	GLchar *pixels_map=NULL;
	GLchar *pixels_clk=NULL;
	GLchar *pixels_nle=NULL;
	GLchar *pixels_car=NULL;
	int image_w, image_h, image_comp;

	glEnable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);
	compileprog();
	glClearColor(0.0f, 0.0f, 0.5f, 1.0f);
	glViewport(0, 0, width, height);
        Ortho(ProjectionMatrix, -width/2.0f, width/2.0f, -height/2.0f, height/2.0f, 1.0f, 10.0f);
	
        glGenTextures(1, &textureId_map);
        glBindTexture(GL_TEXTURE_2D, textureId_map);

	pixels_map = stbi_load("star.jpg", &image_w, &image_h, &image_comp, STBI_default);
	if(pixels_map == NULL)
	{
		printf("load road texture faild\n");
		return EXIT_FAILURE;
	}
        if(image_comp ==4)	
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image_w, image_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels_map);
	else 
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, image_w, image_h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels_map);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	free(pixels_map);
	pixels_map=NULL;
	
	g_backw = width;
	g_backh	= height;
	g_vertexPositions[0] = g_vertexPositions[6] = (float)width;
	g_vertexPositions[1] = g_vertexPositions[4] = (float)height;


	glGenTextures(1, &textureId_clk);
        glBindTexture(GL_TEXTURE_2D, textureId_clk);
	pixels_clk = stbi_load("clock.png", &image_w, &image_h, &image_comp, STBI_default);
	if(pixels_clk == NULL )
	{
		printf("bad alloc for texture\n");
		return EXIT_FAILURE;
	}
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image_w, image_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels_clk);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	free(pixels_clk);
	pixels_clk=NULL;
	g_clkw = image_w;
	g_clkh = image_h;
	g_vertexPositions_clk[0] = g_vertexPositions_clk[6] = (float)image_w;
	g_vertexPositions_clk[1] = g_vertexPositions_clk[4] = (float)image_h;

	glGenTextures(1, &textureId_nle);
        glBindTexture(GL_TEXTURE_2D, textureId_nle);
	pixels_nle = stbi_load("needle.png", &image_w, &image_h, &image_comp, STBI_default);
	if(pixels_nle == NULL )
	{
		printf("bad alloc for texture\n");
		return EXIT_FAILURE;
	}
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image_w, image_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels_nle);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	free(pixels_nle);
	pixels_nle = NULL;
	g_nlew = image_w;
	g_nleh = image_h;
	g_vertexPositions_nle[0] = g_vertexPositions_nle[6] = (float)image_w;
	g_vertexPositions_nle[1] = g_vertexPositions_nle[4] = (float)image_h;

       	glGenTextures(1, &textureId_car);
        glBindTexture(GL_TEXTURE_2D, textureId_car);
	pixels_car = stbi_load("Futuristic_Car_C.jpg", &image_w, &image_h, &image_comp, STBI_default);
	if(pixels_car == NULL )
	{
		printf("bad alloc for texture\n");
		return EXIT_FAILURE;
	}

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, image_w, image_w, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels_car);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	free(pixels_car);
	pixels_car = NULL;

	create_frustum(Pers_ProjectionMatrix, 45.0f, (float)width/height, 1.0f, 100.0f );
	if (0 == LoadObjAndConvert(bmin, bmax, "car-4.obj"))
	{
		printf("failed to load 3d model\n");
		return EXIT_FAILURE;
	}
	else
	 	printf("loaded 3d model\n");
	
	return EXIT_SUCCESS;
}

void render(void)
{
	const GLuint g_hVertexLoc = 0;
	const GLuint g_hVertexTexLoc = 1;
	const GLuint g_hVertexNormalLoc = 2;
	int i, tmp;

	glDisable(GL_BLEND);
	glDisable(GL_DEPTH_TEST);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); 


	glUniform1f(m_hopenlightLoc, 0);

	translation(ModelViewProjectionMatrix, -g_backw/2.0, -g_backh/2.0, -1.0); 
	matrix_rmultiply(ProjectionMatrix, ModelViewProjectionMatrix); 
	glUniformMatrix4fv(m_hMVPMatLoc, 1, GL_FALSE, (GLfloat*)ModelViewProjectionMatrix);

	ltime +=0.1;
	glUniform1f(m_htimeLoc, ltime);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, textureId_map);
	glVertexAttribPointer(g_hVertexLoc, 3, GL_FLOAT, 0, 0, g_vertexPositions);
	glEnableVertexAttribArray(g_hVertexLoc);
	glVertexAttribPointer(g_hVertexTexLoc, 2, GL_FLOAT, 0, 0, g_vertexTexCoords);
	glEnableVertexAttribArray(g_hVertexTexLoc);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glDisableVertexAttribArray(g_hVertexLoc);
	glDisableVertexAttribArray(g_hVertexTexLoc);

	glUniform1f(m_htimeLoc, 0);

	glEnable(GL_BLEND); 

	for(i=0; i<2; i++)
	{ 
		if(i==0) 
			tmp=-g_clkw/2.0-(g_backw-g_clkw)/2.0;
		else 	
			tmp=-g_clkw/2.0+(g_backw-g_clkw)/2.0;

		glBindTexture(GL_TEXTURE_2D, textureId_clk);
		glVertexAttribPointer(g_hVertexLoc, 3, GL_FLOAT, 0, 0, g_vertexPositions_clk);
		glEnableVertexAttribArray(g_hVertexLoc);
		glVertexAttribPointer(g_hVertexTexLoc, 2, GL_FLOAT, 0, 0, g_vertexTexCoords);
		glEnableVertexAttribArray(g_hVertexTexLoc);
		translation(ModelViewProjectionMatrix, tmp, -g_clkh/2.0, -1.0);
		matrix_rmultiply(ProjectionMatrix, ModelViewProjectionMatrix);
		glUniformMatrix4fv(m_hMVPMatLoc, 1, GL_FALSE, (GLfloat*)ModelViewProjectionMatrix); 
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		glDisableVertexAttribArray(g_hVertexLoc);
		glDisableVertexAttribArray(g_hVertexTexLoc);
	}

	for(i=0; i<2; i++)
	{
		if(i ==0)
			tmp = -(g_backw-g_clkw)/2;
		else 
			tmp =  (g_backw-g_clkw)/2;

		glBindTexture(GL_TEXTURE_2D, textureId_nle);
		glVertexAttribPointer(g_hVertexLoc, 3, GL_FLOAT, 0, 0, g_vertexPositions_nle);
		glEnableVertexAttribArray(g_hVertexLoc);
		glVertexAttribPointer(g_hVertexTexLoc, 2, GL_FLOAT, 0, 0, g_vertexTexCoords);
		glEnableVertexAttribArray(g_hVertexTexLoc);
		memcpy(TmpMatrix_2,Identity, 16*sizeof(GLfloat));
		rotate_z(TmpMatrix_2, angle);  
		translation(ModelViewProjectionMatrix, -g_nlew/2, 0, -1.0);    
		matrix_rmultiply(TmpMatrix_2, ModelViewProjectionMatrix);
		translation(TmpMatrix, tmp-51.0 * sin(angle*DEGTORAD), -51.0 * cos(angle*DEGTORAD), -1.0);
		matrix_rmultiply(TmpMatrix, ModelViewProjectionMatrix);
		matrix_rmultiply(ProjectionMatrix, ModelViewProjectionMatrix);
		glUniformMatrix4fv(m_hMVPMatLoc, 1, GL_FALSE, (GLfloat*)ModelViewProjectionMatrix); 
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		glDisableVertexAttribArray(g_hVertexLoc);
		glDisableVertexAttribArray(g_hVertexTexLoc);
	}


	glEnable(GL_DEPTH_TEST);
	glUniform1f(m_hopenlightLoc, 1);
	glUniform3f(m_hlightposLoc, 1.0, 0.0, 0.0);
	glUniform3f(m_hviewposLoc,  0.0, 0.0, 1.0);

	translation(ModelViewProjectionMatrix, 0.0, 0.0, -15.0);  
	rotate_y(ModelViewProjectionMatrix, angle);   
	glUniformMatrix4fv(m_hMVMatLoc, 1, GL_FALSE, (GLfloat*)ModelViewProjectionMatrix); 
	matrix_rmultiply(Pers_ProjectionMatrix, ModelViewProjectionMatrix);
	glUniformMatrix4fv(m_hMVPMatLoc, 1, GL_FALSE, (GLfloat*)ModelViewProjectionMatrix); 

	glBindBuffer(GL_ARRAY_BUFFER, gDrawObject.vb);
	glEnableVertexAttribArray(g_hVertexLoc);	
	glVertexAttribPointer(g_hVertexLoc, 3, GL_FLOAT, GL_FALSE, 4*9, (void*)0);
	glEnableVertexAttribArray(g_hVertexTexLoc);
	glVertexAttribPointer(g_hVertexTexLoc, 2, GL_FLOAT, GL_FALSE, 4*9, (void*)24);
	glEnableVertexAttribArray(g_hVertexNormalLoc);
	glVertexAttribPointer(g_hVertexNormalLoc, 3, GL_FLOAT, GL_FALSE, 4*9, (void*)12);
	glBindTexture(GL_TEXTURE_2D, textureId_car);
	glDrawArrays(GL_TRIANGLES, 0, 3*gDrawObject.numTriangles);

	glDisable(GL_BLEND); 
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glDisableVertexAttribArray(g_hVertexLoc);
	glDisableVertexAttribArray(g_hVertexTexLoc);
	glDisableVertexAttribArray(g_hVertexNormalLoc);
	glFinish();

	angle++; 
}

static int screeninit()
{
	int rc;

	rc = screen_create_context(&screen_ctx, SCREEN_APPLICATION_CONTEXT);
	if (rc) {
		perror("screen_create_window");
		return EXIT_FAILURE;
	}

	rc = screen_create_window(&screen_win, screen_ctx);
	if (rc) {
		perror("screen_create_window");
		return EXIT_FAILURE;
	}

	screen_set_window_property_iv(screen_win, SCREEN_PROPERTY_FORMAT, (const int[]){ SCREEN_FORMAT_RGBA8888 });
	screen_set_window_property_iv(screen_win, SCREEN_PROPERTY_USAGE, (const int[]){ SCREEN_USAGE_OPENGL_ES2 });

	rc = screen_create_window_buffers(screen_win, 2);
	if (rc) {
		perror("screen_create_window_buffers");
		return EXIT_FAILURE;
	}

	screen_get_window_property_iv(screen_win, SCREEN_PROPERTY_SIZE, win_size);
	printf("screen w %d h %d\n", win_size[0], win_size[1]);

	return EXIT_SUCCESS;
}

static int eglinit(void)
{
	EGLBoolean rc;
	EGLConfig egl_conf = (EGLConfig)0;
	EGLint num_confs = 0;
	const EGLint egl_ctx_attr[] = {
		EGL_CONTEXT_CLIENT_VERSION, 2,
		EGL_NONE
	};

	const EGLint egl_attrib_list[] = {
		EGL_RED_SIZE, 8,
		EGL_GREEN_SIZE, 8,
		EGL_BLUE_SIZE, 8,
		EGL_ALPHA_SIZE, 8,
		EGL_DEPTH_SIZE, 24,
		EGL_STENCIL_SIZE, 8, 
		EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
		EGL_SAMPLE_BUFFERS, 1,
		EGL_NONE
	};

	egl_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (egl_display == EGL_NO_DISPLAY) {
		printf("eglGetDisplay failed\n");
		return EXIT_FAILURE;
	}

	rc = eglInitialize(egl_display, NULL, NULL);
	if (rc != EGL_TRUE) {
		printf("eglInitialize failed\n");
		return EXIT_FAILURE;
	}

	rc = eglChooseConfig(egl_display, egl_attrib_list, &egl_conf, 1, &num_confs);
	if ((rc != EGL_TRUE) || (num_confs == 0)) {
		printf("eglChooseConfig failed\n");
		return EXIT_FAILURE;
	}

	egl_ctx = eglCreateContext(egl_display, egl_conf, EGL_NO_CONTEXT, (EGLint*)&egl_ctx_attr);
	if (egl_ctx == EGL_NO_CONTEXT) {
		printf("eglCreateContext failed\n");
		return EXIT_FAILURE;
	}

	egl_surface = eglCreateWindowSurface(egl_display, egl_conf, screen_win, NULL);
	if (egl_surface == EGL_NO_SURFACE) {
		printf("eglCreateWindowSurface failed\n");
		return EXIT_FAILURE;
	}

	rc = eglMakeCurrent(egl_display, egl_surface, egl_surface, egl_ctx);
	if (rc != EGL_TRUE) {
		printf("eglMakeCurrent failed\n");
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}

void intHandler(int par) {
	keeprun = false;
}

int main(int argc, char *argv[])
{
	int rc;

	signal(SIGINT, intHandler);
	signal(SIGTERM, intHandler);

	rc = screeninit();
	if (rc != EXIT_SUCCESS) {
		return EXIT_FAILURE;
	}

	rc = eglinit();
	if (rc != EXIT_SUCCESS) {
		return EXIT_FAILURE;
	}

	rc = openglesinit(win_size[0], win_size[1]);
	if (rc != EXIT_SUCCESS) {
		return EXIT_FAILURE;
	}

	while (keeprun) {
		render();
		rc = eglSwapBuffers(egl_display, egl_surface);
		if (rc != EGL_TRUE) {
			printf("eglSwapBuffers failed\n");
		}
	}

	eglMakeCurrent(egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
	eglDestroySurface(egl_display, egl_surface);
	eglDestroyContext(egl_display, egl_ctx);
	eglTerminate(egl_display);
	eglReleaseThread();
	screen_destroy_window(screen_win);
	screen_destroy_context(screen_ctx);
	return EXIT_SUCCESS;
}
