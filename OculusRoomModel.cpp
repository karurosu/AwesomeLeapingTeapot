/************************************************************************************

Filename    :   OculusRoomModel.cpp
Content     :   Creates a simple room scene from hard-coded geometry
Created     :   October 4, 2012

Copyright   :   Copyright 2012-2013 Oculus, Inc. All Rights reserved.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

*************************************************************************************/

#include "RenderTiny_Device.h"

using namespace OVR;
using namespace OVR::RenderTiny;


//-------------------------------------------------------------------------------------
// ***** Room Model

// This model is hard-coded out of axis-aligned solid-colored slabs.
// Room unit dimensions are in meters. Player starts in the middle.
//

enum BuiltinTexture
{
    Tex_None,
    Tex_Checker,
    Tex_Block,
    Tex_Panel,
    Tex_Wood,
	Tex_Sky,
	Tex_Teapot,
	Tex_Count
};

struct Slab
{
    float x1, y1, z1;
    float x2, y2, z2;
    Color c;
};

struct SlabModel
{
    int   Count;
    Slab* pSlabs;
    BuiltinTexture tex;
};

Slab FloorSlabs[] =
{
    // Floor
    { -10.0f,  -0.1f,  -20.0f,  10.0f,  0.0f, 20.1f,  Color(128,128,128) }
};

SlabModel Floor = {sizeof(FloorSlabs)/sizeof(Slab), FloorSlabs, Tex_Checker};

Slab CeilingSlabs[] =
{
    { -10.0f,  4.0f,  -20.0f,  10.0f,  4.1f, 20.1f,  Color(128,128,128) }
};

SlabModel Ceiling = {sizeof(FloorSlabs)/sizeof(Slab), CeilingSlabs, Tex_Panel};

Slab RoomSlabs[] =
{
    // Left Wall
    { -10.1f,   0.0f,  -20.0f, -10.0f,  4.0f, 20.0f,  Color(128,128,128) },
    // Back Wall
    { -10.0f,  -0.1f,  -20.1f,  10.0f,  4.0f, -20.0f, Color(128,128,128) },

    // Right Wall
    {  10.0f,  -0.1f,  -20.0f,  10.1f,  4.0f, 20.0f,  Color(128,128,128) },
};

SlabModel Room = {sizeof(RoomSlabs)/sizeof(Slab), RoomSlabs, Tex_Block};

Slab FixtureSlabs[] =
{
    // Right side shelf
    {   9.5f,   0.75f,  3.0f,  10.1f,  2.5f,   3.1f,  Color(128,128,128) }, // Verticals
    {   9.5f,   0.95f,  3.7f,  10.1f,  2.75f,  3.8f,  Color(128,128,128) },
    {   9.5f,   1.20f,  2.5f,  10.1f,  1.30f,  3.8f,  Color(128,128,128) }, // Horizontals
    {   9.5f,   2.00f,  3.0f,  10.1f,  2.10f,  4.2f,  Color(128,128,128) },

    // Right railing    
    {   5.0f,   1.1f,   20.0f,  10.0f,  1.2f,  20.1f, Color(128,128,128) },
    // Bars
    {   9.0f,   1.1f,   20.0f,   9.1f,  0.0f,  20.1f, Color(128,128,128) },
    {   8.0f,   1.1f,   20.0f,   8.1f,  0.0f,  20.1f, Color(128,128,128) },
    {   7.0f,   1.1f,   20.0f,   7.1f,  0.0f,  20.1f, Color(128,128,128) },
    {   6.0f,   1.1f,   20.0f,   6.1f,  0.0f,  20.1f, Color(128,128,128) },
    {   5.0f,   1.1f,   20.0f,   5.1f,  0.0f,  20.1f, Color(128,128,128) },

    // Left railing    
    {  -10.0f,   1.1f, 20.0f,   -5.0f,   1.2f, 20.1f, Color(128,128,128) },
    // Bars
    {  -9.0f,   1.1f,   20.0f,  -9.1f,  0.0f,  20.1f, Color(128,128,128) },
    {  -8.0f,   1.1f,   20.0f,  -8.1f,  0.0f,  20.1f, Color(128,128,128) },
    {  -7.0f,   1.1f,   20.0f,  -7.1f,  0.0f,  20.1f, Color(128,128,128) },
    {  -6.0f,   1.1f,   20.0f,  -6.1f,  0.0f,  20.1f, Color(128,128,128) },
    {  -5.0f,   1.1f,   20.0f,  -5.1f,  0.0f,  20.1f, Color(128,128,128) },

    // Bottom Floor 2
    { -10.0f,  -0.1f,   19.0f,  10.0f, 0.1f, 20.1f,  Color(128,128,128) },
};

SlabModel Fixtures = {sizeof(FixtureSlabs)/sizeof(Slab), FixtureSlabs, Tex_Wood};

Slab FurnitureSlabs[] =
{
    // Table
    {  -1.8f, 0.7f, 1.0f,  0.0f,      0.8f, 0.0f,      Color(128,128,88) },
    {  -1.8f, 0.7f, 0.0f, -1.8f+0.1f, 0.0f, 0.0f+0.1f, Color(128,128,88) }, // Leg 1
    {  -1.8f, 0.7f, 1.0f, -1.8f+0.1f, 0.0f, 1.0f-0.1f, Color(128,128,88) }, // Leg 2
    {   0.0f, 0.7f, 1.0f,  0.0f-0.1f, 0.0f, 1.0f-0.1f, Color(128,128,88) }, // Leg 2
    {   0.0f, 0.7f, 0.0f,  0.0f-0.1f, 0.0f, 0.0f+0.1f, Color(128,128,88) }, // Leg 2

    // Chair
    {  -1.4f, 0.5f, -1.1f, -0.8f,       0.55f, -0.5f,       Color(88,88,128) }, // Set
    {  -1.4f, 1.0f, -1.1f, -1.4f+0.06f, 0.0f,  -1.1f+0.06f, Color(88,88,128) }, // Leg 1
    {  -1.4f, 0.5f, -0.5f, -1.4f+0.06f, 0.0f,  -0.5f-0.06f, Color(88,88,128) }, // Leg 2
    {  -0.8f, 0.5f, -0.5f, -0.8f-0.06f, 0.0f,  -0.5f-0.06f, Color(88,88,128) }, // Leg 2
    {  -0.8f, 1.0f, -1.1f, -0.8f-0.06f, 0.0f,  -1.1f+0.06f, Color(88,88,128) }, // Leg 2
    {  -1.4f, 0.97f,-1.05f,-0.8f,       0.92f, -1.10f,      Color(88,88,128) }, // Back high bar
};

SlabModel Furniture = {sizeof(FurnitureSlabs)/sizeof(Slab), FurnitureSlabs, Tex_Wood};

Slab PostsSlabs[] = 
{
    // Posts
    {  0,  0.0f, 0.0f,   0.1f, 1.3f, 0.1f, Color(128,128,128) },
    {  0,  0.0f, 0.4f,   0.1f, 1.3f, 0.5f, Color(128,128,128) },
    {  0,  0.0f, 0.8f,   0.1f, 1.3f, 0.9f, Color(128,128,128) },
    {  0,  0.0f, 1.2f,   0.1f, 1.3f, 1.3f, Color(128,128,128) },
    {  0,  0.0f, 1.6f,   0.1f, 1.3f, 1.7f, Color(128,128,128) },
    {  0,  0.0f, 2.0f,   0.1f, 1.3f, 2.1f, Color(128,128,128) },
    {  0,  0.0f, 2.4f,   0.1f, 1.3f, 2.5f, Color(128,128,128) },
    {  0,  0.0f, 2.8f,   0.1f, 1.3f, 2.9f, Color(128,128,128) },
    {  0,  0.0f, 3.2f,   0.1f, 1.3f, 3.3f, Color(128,128,128) },
    {  0,  0.0f, 3.6f,   0.1f, 1.3f, 3.7f, Color(128,128,128) },
};

SlabModel Posts = {sizeof(PostsSlabs)/sizeof(Slab), PostsSlabs, Tex_Block};

Slab ButtonSlabs[] = 
{
	{ -0.05, -0.05, -0.05, 0.05, 0.05, 0.05, Color(128,0,0) },
};

SlabModel Button = {sizeof(ButtonSlabs)/sizeof(Slab), ButtonSlabs, Tex_None};

// Temporary helper class used to initialize fills used by model. 
class FillCollection
{
public:
    Ptr<ShaderFill> LitSolid;
	Ptr<ShaderFill> LitTextures[Tex_Count];

    FillCollection(RenderDevice* render);
  
};

FillCollection::FillCollection(RenderDevice* render)
{
    Ptr<Texture> builtinTextures[Tex_Count];
	SysFile* pFile;

	pFile = new SysFile(".\\Assets\\panel.dds");
    Ptr<Texture> texture3;
	texture3.SetPtr(*LoadTextureDDS(render, pFile, false));

	builtinTextures[Tex_Panel] = texture3.GetPtr();
    builtinTextures[Tex_Panel]->SetSampleMode(Sample_Anisotropic|Sample_Repeat);
	pFile->Close();
	pFile->Release();

	pFile = new SysFile(".\\Assets\\wood.dds");
    Ptr<Texture> texture4;
	texture4.SetPtr(*LoadTextureDDS(render, pFile, false));

	builtinTextures[Tex_Wood] = texture4.GetPtr();
    builtinTextures[Tex_Wood]->SetSampleMode(Sample_Anisotropic|Sample_Repeat);
	pFile->Close();
	pFile->Release();

	pFile = new SysFile(".\\Assets\\metalgrates.dds");
    Ptr<Texture> texture;
	texture.SetPtr(*LoadTextureDDS(render, pFile, false));

	builtinTextures[Tex_Checker] = texture.GetPtr();
    builtinTextures[Tex_Checker]->SetSampleMode(Sample_Anisotropic|Sample_Repeat);
	pFile->Close();
	pFile->Release();

	pFile = new SysFile(".\\Assets\\metal.dds");
    Ptr<Texture> texture2;
	texture2.SetPtr(*LoadTextureDDS(render, pFile, false));

	builtinTextures[Tex_Block] = texture2.GetPtr();
    builtinTextures[Tex_Block]->SetSampleMode(Sample_Anisotropic|Sample_Repeat);

	pFile->Close();
	pFile->Release();

	pFile = new SysFile(".\\Assets\\spacebox.dds");
    Ptr<Texture> texture5;
	texture5.SetPtr(*LoadTextureDDS(render, pFile, true));

	builtinTextures[Tex_Sky] = texture5.GetPtr();
    builtinTextures[Tex_Sky]->SetSampleMode(Sample_Anisotropic|Sample_Repeat);

	builtinTextures[Tex_Teapot] = texture5.GetPtr();
    builtinTextures[Tex_Teapot]->SetSampleMode(Sample_Anisotropic|Sample_Repeat);

	pFile->Close();
	pFile->Release();

    LitSolid = *new ShaderFill(*render->CreateShaderSet());
    LitSolid->GetShaders()->SetShader(render->LoadBuiltinShader(Shader_Vertex, VShader_MVP)); 
    LitSolid->GetShaders()->SetShader(render->LoadBuiltinShader(Shader_Fragment, FShader_LitGouraud)); 

    for (int i = 1; i < Tex_Count; i++)
    {
        LitTextures[i] = *new ShaderFill(*render->CreateShaderSet());
        LitTextures[i]->GetShaders()->SetShader(render->LoadBuiltinShader(Shader_Vertex, VShader_MVP));
		if (i == Tex_Sky) {
			LitTextures[i]->GetShaders()->SetShader(render->LoadBuiltinShader(Shader_Fragment, FShader_LitTextureCube));
		}
		else if (i == Tex_Teapot){
			LitTextures[i]->GetShaders()->SetShader(render->LoadBuiltinShader(Shader_Fragment, FShader_LitTextureTeapot));
			LitTextures[i]->SetTexture(1, builtinTextures[Tex_Checker]);
		}
		else {
			LitTextures[i]->GetShaders()->SetShader(render->LoadBuiltinShader(Shader_Fragment, FShader_LitTexture));
		}
        LitTextures[i]->SetTexture(0, builtinTextures[i]);
    }

}



// Helper function to create a model out of Slab arrays.
Model* CreateModel(Vector3f pos, SlabModel* sm, const FillCollection& fills)
{
    Model* m = new Model(Prim_Triangles);
    m->SetPosition(pos);

    for(int i=0; i< sm->Count; i++)
    {
        Slab &s = sm->pSlabs[i];
        m->AddSolidColorBox(s.x1, s.y1, s.z1, s.x2, s.y2, s.z2, s.c);
    }

    if (sm->tex > 0)
        m->Fill = fills.LitTextures[sm->tex];
    else
        m->Fill = fills.LitSolid;
    return m;
}

Model* CreateAwesomeTeapot(Vector3f pos, const FillCollection& fills) {
	Model* m = new Model(Prim_Triangles);

	float theta, phi;// sintheta;
	float u,v;
	int a,b,c,dummy;
	Vector3f vNorm;
	float nx,ny,nz;

	FILE *fileNorm = fopen(".\\Assets\\TeapotNorm.txt", "rt");	
	if (!fileNorm) {
		//MessageBox(NULL, "3D data file not found", NULL, MB_ICONASTERISK | MB_OK );
		printf("Cannot read teapot normals files\n");
		return NULL;
	}

	// Load the vertices
	FILE *fileVert = fopen(".\\Assets\\Teapot3D.txt", "rt");	
	if (!fileVert) 
	{
		printf("Cannot read teapot vertex files\n");
		return NULL;
	}


	m->SetPosition(pos);
	
	while (!feof(fileVert) && !feof(fileNorm)) {
		Vector3f vPoint;
		fscanf(fileVert, "%f %f %f,\n", &vPoint.x,&vPoint.y,&vPoint.z);
		fscanf(fileNorm, "%f %f %f,\n", &nx,&ny,&nz);
		//Calculate UVs
		vNorm = vPoint;
		vNorm.Normalize();
		theta = acosf(vNorm.y);
		phi = atan2f(vNorm.x, vNorm.z);

		u = phi / 2.F / Mathf::Pi + 0.5F;
		v = theta / Mathf::Pi;
		u = (u > 0.5)?(1.F-u):(u);
		
		m->AddVertex(Vertex(vPoint,Color(64,0,0,255), u, v, Vector3f(nx,ny,nz)));
	}
	fclose(fileVert);
	fclose(fileNorm);

	//Load triangles
	FILE *fileTri = fopen(".\\Assets\\TeapotTri.txt", "rt");
	if (!fileTri) 
	{
		printf("Cannot read teapot triangle files\n");
		return NULL;
	}

	while (!feof(fileTri)) {
		fscanf(fileTri, "%d, %d, %d, %d,\n", &c, &b, &a, &dummy);
		m->AddTriangle(a,b,c);
	}
	fclose(fileTri);
	
	m->Fill = fills.LitSolid;

	return m;
}

//Triangulation of a sphere centered at the origin
Node* CreateSphere(Color color, Vector3f origin, float radius, int sides)
{
    Model *sphere = new Model();
    UInt16 usides = (UInt16) sides;
    UInt16 halfsides = usides/2;

    for(UInt16 k = 0; k < halfsides; k++) {

        float z = cosf(Math<float>::Pi * k / float(halfsides));
        float z_r = sinf(Math<float>::Pi * k / float(halfsides)); // the radius of the cross circle with coordinate z

        if (k == 0)  
        {       // add north and south poles
               sphere->AddVertex(Vertex(Vector3f(0.0f, 0.0f, radius), color, 0, 0, Vector3f(0, 0, 1)));
               sphere->AddVertex(Vertex(Vector3f(0.0f, 0.0f, -radius), color, 1, 1, Vector3f(0, 0, -1)));
        }
        else 
        {
            for(UInt16 i = 0; i < sides; i++)
            {
                float x = cosf(Math<float>::TwoPi * i / float(sides)) * z_r;
                float y = sinf(Math<float>::TwoPi * i / float(sides)) * z_r;
            
                UInt16 j = 0;
                if(i < sides - 1)
                {
                    j = i + 1;
                }

                sphere->AddVertex(Vertex(Vector3f(radius * x, radius * y, radius * z), color, x, y, Vector3f(x, y, z)));

                UInt16 indi = 2 + (k -1)*usides + i;
                UInt16 indj = 2 + (k -1)*usides + j;
                if (k == 1) // NorthPole
                    sphere->AddTriangle(0, j + 2, i + 2);
                else if (k == halfsides - 1)  //SouthPole
                {
                    sphere->AddTriangle(1, indi, indj);
                    sphere->AddTriangle(indi, indi - usides, indj);
                    sphere->AddTriangle(indi - usides, indj - usides, indj);
                }
                else
                {
                    sphere->AddTriangle(indi, indi - usides, indj);
                    sphere->AddTriangle(indi - usides, indj - usides, indj);
                }
            }
        } // end else
    }
    sphere->SetPosition(origin);
    return sphere;
};

Node* AddTeapot(Scene* scene, RenderDevice* render) {
	FillCollection fills(render); 
	Container *cTeapot = new Container();
	Model* teapot = CreateAwesomeTeapot(Vector3f(0,0,0), fills);
	teapot->Fill = fills.LitTextures[Tex_Teapot];
	cTeapot->Add(teapot);

	cTeapot->SetPosition(Vector3f(0,0,0));
	

	scene->World.Add(Ptr<Container>(cTeapot));
	return cTeapot;
}

Node* CreateButton(Scene* scene, RenderDevice* render, Vector3f base) {
	FillCollection fills(render);
	Model *button = CreateModel(base, &Button, fills);
	return button;
}


Node* CreateHand(Scene* scene, RenderDevice* render, Vector3f base) {
	FillCollection fills(render);
	Container *handContainer = new Container();
	handContainer->SetPosition(base);

	Color skin = Color(255,247,191,255);

	Model* palm = (Model*)CreateSphere(skin, Vector3f(0,0,0), 0.02, 10);
	handContainer->Add(palm);

	int x = 0;

	Vector3f p = Vector3f(0.03f,0.0f,0.1f);
	for(x = 0; x < 5; x ++)
	{
		p.x -= x*0.01;
		Model *Finger = (Model*)CreateSphere(skin, p, 0.01,5);
		handContainer->Add(Finger);
	}

	return handContainer;

}

// Adds sample models and lights to the argument scene.
void PopulateRoomScene(Scene* scene, RenderDevice* render, float *walls)
{
    FillCollection fills(render);  

    scene->World.Add(Ptr<Model>(*CreateModel(Vector3f(0,0,0),  &Room,       fills)));
    scene->World.Add(Ptr<Model>(*CreateModel(Vector3f(0,0,0),  &Floor,      fills)));
    scene->World.Add(Ptr<Model>(*CreateModel(Vector3f(0,0,0),  &Ceiling,    fills)));
    scene->World.Add(Ptr<Model>(*CreateModel(Vector3f(0,0,0),  &Fixtures,   fills)));
    scene->World.Add(Ptr<Model>(*CreateModel(Vector3f(0,0,0),  &Furniture,  fills)));
    scene->World.Add(Ptr<Model>(*CreateModel(Vector3f(0,0,4),  &Furniture,  fills)));
    scene->World.Add(Ptr<Model>(*CreateModel(Vector3f(-3,0,3), &Posts,      fills)));
  
	Model *m = (Model*)CreateSphere(Color(0.0f,0.6f,0.0f,1.0f), Vector3f(0,0,0), 150, 50);
	m->Fill = fills.LitTextures[Tex_Sky];
	scene->World.Add(Ptr<Model>(m));

    scene->SetAmbient(Vector4f(0.15f,0.15f,0.15f,1));
    scene->AddLight(Vector3f(-2,4,-2), Vector4f(8,8,8,1));
    scene->AddLight(Vector3f(3,4,-3),  Vector4f(2,1,1,1));
    scene->AddLight(Vector3f(-4,3,25), Vector4f(3,6,3,1));
	scene->AddLight(Vector3f(0,10,25), Vector4f(10,10,10,1));

	walls[0] = -10.0;
	walls[1] = 10.0;
	walls[2] = 20.0;
	walls[3] = -20.0;
}




