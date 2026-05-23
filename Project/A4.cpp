// Termm--Fall 2020

// UNCOMMENT THIS TO ENABLE 3x3 SUPERSAMPLING
#define SUPERSAMPLE
// #define PHONG


#include <glm/ext.hpp>
#include <vector>
#include <map>
#include <thread>
#include <random>
#include <algorithm>
#include <set>
#include <filesystem>
#include <iostream>

#include "A4.hpp"
#include "SceneNode.hpp"
#include "GeometryNode.hpp"
#include "PhongMaterial.hpp"
#include "Mesh.hpp"
#include "polyroots.hpp"
#include "PerlinNoise.hpp"

const float LENS_RADIUS = 0.12f;
const float FOCAL_LENGTH = 18.0f;
const int DOF_NUM_SAMPLES = 5;
// good number: 15
const float BUMP_SCALE = 0.02f;

using namespace glm;
using namespace std;
namespace fs = std::filesystem;


// perlin noise for bump
const siv::PerlinNoise::seed_type seed = 123456u;
const siv::PerlinNoise my_perlin{ seed };

inline float get_perlin_noise(vec3 xyz, int octaves = 8){
	const float SCALE = 0.5;
	xyz *= SCALE;
	return my_perlin.normalizedOctave3D_01(xyz[0], xyz[1], xyz[2], octaves);
}


struct Intersection{
	bool intersected;
	vec3 location;
	vec3 normal;
	GeometryNode* object;
	float t;

	Intersection(): intersected(false), location(vec3(0)), normal(vec3(0)), object(nullptr), t(0) {}

	Intersection(bool i, vec3 l, vec3 n, GeometryNode* ob, float t): t(t), intersected(i), location(l), normal(n), object(ob) {}

};

// l is going in
inline vec3 my_reflect(const vec3& l, const vec3& n){
	return l - 2.0f * glm::dot(l, n) * n;
}

// l is going in
inline vec3 my_refract(const vec3& l, const vec3& n, const float& eta){

    float cosi = -glm::dot(l, n);
    float k = 1.0f - eta * eta * (1.0f - cosi * cosi);

    if (k < 0.0f) return vec3(0.0f); // total internal reflection

    return eta * (l) + (eta * cosi - sqrt(k)) * n;
}

// schlick approximation
inline float fresnel(const float& n1, const float& n2, const vec3& l, const vec3& n, const float& reflectiveness){
	float r0 = glm::pow((n1-n2) / (n1+n2), 2);
	float cosX = -dot(l, n);
	if (n1 > n2)
	{
		float sinT2 = glm::pow(n1/n2, 2)*(1.0-cosX*cosX);
		//TIR
		if (sinT2 > 1.0) return 1.0;
		cosX = sqrt(1.0-sinT2);
	}
	float ret = r0+(1.0-r0)*glm::pow(1.0 - cosX, 5);

	// adjust reflect multiplier for object reflectivity
	ret = (reflectiveness + (1.0-reflectiveness) * ret);
	return ret;
}

const float eps = 0.000001f;

inline vec3 kd_to_absorbance(const vec3& kd){
	return -glm::log(glm::max(kd, eps));
}

inline vec3 transform(const mat4& M, const vec3& v){
	return vec3(M * vec4(v, 1.0f));
}

inline vec3 itransform(const vec3& v, const mat4& M){
	return vec3(vec4(v, 1.0f) * M);
}

inline vec3 transform_normal(const mat3& M, const vec3&v){
	return glm::transpose(M) * v;
}

class RayCaster{
public:
	// What to render  
	SceneNode * root;

	// Image to write to, set to a given width and height  
	Image & image;

	// Viewing parameters  
	 glm::vec3 & eye;
	 glm::vec3 & view;
	const glm::vec3 & up;
	double fovy;

	// Lighting parameters  
	const glm::vec3 & ambient;
	const std::list<Light *> & lights;

	// const vec3 brown = vec3(87, 69, 51)/255.0f;
	const vec3 brown = vec3(211.0f/255.0f, 242.0f/255.0f, 242.0f/255.0f);
	const vec3 white = vec3(1.0f);
	const vec3 blue = vec3(71, 108, 201)/255.0f;

	vector<GeometryNode*> geos;

	map<GeometryNode*, mat4> transformations;
	map<GeometryNode*, mat4> inv_transformations;

	vector<mat4> transformation_stack;
	vector<mat4> inv_transformation_stack;
	// Bake all transformations needed for hierarchical ray tracing
	void bake(SceneNode* node){
		if (node->m_nodeType == NodeType::GeometryNode){
			// GEOMETRY NODE
			GeometryNode * geometryNode = static_cast<GeometryNode *>(node);
			// if already seen, make a copy
			if(transformations.count(geometryNode)){
				GeometryNode* newNode = new GeometryNode(geometryNode->m_name,
				geometryNode->m_primitive, geometryNode->m_material);
				geometryNode = newNode;
			}
			transformation_stack.push_back(node->invtrans);
			inv_transformation_stack.push_back(node->trans);

			mat4 W = mat4(1.0f);
			mat4 Wi = mat4(1.0f);
			for(auto trans: transformation_stack){
				W = trans * W;
			}
			for(auto trans: inv_transformation_stack){
				Wi = Wi * trans;
			}
			transformations[geometryNode] = W;
			inv_transformations[geometryNode] = Wi;
			geos.push_back(geometryNode);
		}
		else{
			// NODE NODE
			transformation_stack.push_back(node->invtrans);
			inv_transformation_stack.push_back(node->trans);
		}

		for(SceneNode* s: node->children){
			bake(s);
		}

		transformation_stack.pop_back();
		inv_transformation_stack.pop_back();
	}



	RayCaster(
		// What to render  
		SceneNode * root,

		// Image to write to, set to a given width and height  
		Image & image,

		// Viewing parameters  
		 glm::vec3 & eye,
		 glm::vec3 & view,
		const glm::vec3 & up,
		double fovy,

		// Lighting parameters  
		const glm::vec3 & ambient,
		const std::list<Light *> & lights
	): root(root), image(image), eye(eye), view(view), up(up), fovy(fovy), ambient(ambient), lights(lights){
		
		bake(root);
	}

	vec3 get_background_color(vec3 to){
		// compute simple background color
		float yt = glm::degrees(glm::asin(to[1]/glm::length(to)));

		// vec3 background_color = brown;
		vec3 background_color = brown;
		float r_down = 5;
		float r_up = 20;
		if(yt >= 0 && yt <= r_up) background_color = white + glm::smoothstep(0.0f, 1.0f, (yt)/r_up) * (blue - white);
		else if(yt < 0 && yt >= - r_down) background_color = white + glm::smoothstep(0.0f, 1.0f, (- yt)/r_down) * (brown - white);
		else if(yt >= r_up) background_color = blue;
		else background_color = brown;

		return background_color;
	}

	const float RAYCAST_MIN_DIST = 0.0001f;


	// NOTE: DOES NOT RETURN GEOMETRTY NODE POINTER
	Intersection computeIntersectionTri(const vec3& from, const vec3& to, const vec3& p0, const vec3& p1, const vec3& p2, bool quad=false){
		// system of equations:
		vec3 B = from - p0;
		vec3 c1 = p1 - p0;
		vec3 c2 = p2 - p0;
		vec3 d = from - to;
		// mat3 M = mat3(
		// 	p1 - p0, p2 - p0, -(to - from)
		// );

		float detM = glm::determinant(mat3(c1, c2, d));
		float detX = glm::determinant(mat3(B,  c2, d));
		float detY = glm::determinant(mat3(c1, B,  d));
		float detT = glm::determinant(mat3(c1, c2,  B));

		if (glm::abs(detM) < 1e-6f) return Intersection();

		float x = detX/detM;
		float y = detY/detM;
		float t = detT/detM;

		if(t * glm::distance(from, to) <= RAYCAST_MIN_DIST) return Intersection();

		if(quad == false && x + y <= 1 && x >= 0 && y >= 0){
			return Intersection(true, p0 + (p1 - p0) * x + (p2 - p0) * y, 
			glm::cross(p1 - p0, p2 - p0), nullptr, t);
		} else if(quad == true && 0 <= x && x <= 1 && 0 <= y && y <= 1){
			return Intersection{true, p0 + (p1 - p0) * x + (p2 - p0) * y, 
			glm::cross(p1 - p0, p2 - p0), nullptr, t};
		}

		return Intersection();
	}

	inline Intersection computeIntersectionBox(const vec3& from, const vec3& to, const vec3& c, const vec3& x, const vec3& y, const vec3& z, const float& t_min){
		// c is lower coordinates
		const vector<vector<vec3>> triples = {
			{c + x, c, c + z},
			{c + y, c, c + x},
			{c + z, c, c + y},
			{c+y + z, c+y, c+y + x},
			{c+z + x, c+z, c+z + y},
			{c+x + y, c+x, c+x + z}
		};

		Intersection res = Intersection();
		res.t = FLT_MAX;

		for(auto& triple: triples){
			Intersection b = computeIntersectionTri(from, to, triple[1], triple[0], triple[2], true);
			if(b.intersected && b.t > t_min && b.t < res.t){
				res = b;
			}
		}
		return res;
	}

	inline bool is_negative_geo(GeometryNode* object){
		PhongMaterial* mat = static_cast<PhongMaterial*>(object->m_material);
		return mat->m_kd == vec3(0.0f);
	}

	Intersection computeIntersection(vec3 _from, vec3 _to){
		bool render_bb = false;
		#ifdef RENDER_BOUNDING_VOLUMES
			render_bb = true;
		#endif

		Intersection res{};
		res.t = FLT_MAX;
		for(auto geo: geos){
			mat4 trans = transformations[geo];
			mat4 invtrans = inv_transformations[geo];
			mat3 normaltrans = mat3(trans);
			vec3 from = transform(trans, _from);
			vec3 to = transform(trans, _to);

			const float t_min = RAYCAST_MIN_DIST/glm::distance(from, to);

			// NH SPHERE
			if (NonhierSphere* sphere = dynamic_cast<NonhierSphere*>(geo->m_primitive)) {
				float rad = sphere->m_radius;
				vec3 pos = sphere->m_pos;

				float A = glm::dot(to - from, to - from);
				float B = 2.0f * glm::dot(to - from, from - pos);
				float C = glm::dot(from - pos, from - pos) - rad * rad;

				double roots[2];

				size_t num_roots = quadraticRoots(A, B, C, roots);

				if(num_roots == 0) continue;
				float t = roots[0];
				if(num_roots == 2){
					if(glm::min(roots[1], roots[0]) > t_min) t = glm::min(roots[1], roots[0]);
					else t = glm::max(roots[1], roots[0]);
				}
				if(t > t_min && t < res.t){
					res.intersected = true;
					res.t = t;
					res.location = transform(invtrans, from + t * (to - from));
					res.normal = transform_normal(normaltrans, from + t * (to - from) - pos);
					res.object = geo;
				}
			}
			else if(NonhierBox* cube = dynamic_cast<NonhierBox*>(geo->m_primitive)){
				// NH BOX
				const vec3 c = cube->m_pos;
				const float len = cube->m_size;
				const vec3 x(len, 0, 0);
				const vec3 y(0, len, 0);
				const vec3 z(0, 0, len);

				Intersection b = computeIntersectionBox(from, to, c, x, y, z, t_min);
				if(b.intersected && b.t > t_min && b.t < res.t){
					res = b;
					res.object = geo;
					res.location = transform(invtrans, res.location);
					res.normal = transform_normal(normaltrans, res.normal);
				}
			}
			else if(Mesh* mesh = dynamic_cast<Mesh*>(geo->m_primitive)){
				const vec3 c = mesh->lower;
				const vec3 x = vec3(mesh->upper[0] - mesh->lower[0], 0.0f, 0.0f);
				const vec3 y = vec3(0.0f, mesh->upper[1] - mesh->lower[1], 0.0f);
				const vec3 z = vec3(0.0f, 0.0f, mesh->upper[2] - mesh->lower[2]);

				Intersection b = computeIntersectionBox(from, to, c, x, y, z, t_min);

				if(render_bb){
					if(b.intersected && b.t > t_min && b.t < res.t){
						res = b;
						res.object = geo;
						res.location = transform(invtrans, res.location);
						res.normal = transform_normal(normaltrans, res.normal);
					}
				}
				else{
					if(b.intersected && b.t > 0 && b.t < res.t){
						// MESH
						for(auto& tri: mesh->m_faces){
							Intersection b = computeIntersectionTri(from, to, 
								mesh->m_vertices[tri.v1], mesh->m_vertices[tri.v2], mesh->m_vertices[tri.v3]);
							if(b.intersected && b.t > t_min && b.t < res.t){
								res = b;
								res.object = geo;
								res.location = transform(invtrans, res.location);
								res.normal = transform_normal(normaltrans, res.normal);
							}
						}
					}
				}
			}
			else if(Sphere* sphere = dynamic_cast<Sphere*>(geo->m_primitive)){
				float A = glm::dot(to - from, to - from);
				float B = 2.0f * glm::dot(to - from, from);
				float C = glm::dot(from, from) - 1;

				double roots[2];

				size_t num_roots = quadraticRoots(A, B, C, roots);

				if(num_roots == 0) continue;
				float t = roots[0];
				if(num_roots == 2){
					if(glm::min(roots[1], roots[0]) > t_min) t = glm::min(roots[1], roots[0]);
					else t = glm::max(roots[1], roots[0]);
				}
				if(t > t_min && t < res.t){
					res.intersected = true;
					res.t = t;
					res.location = transform(invtrans, from + t * (to - from));
					res.normal = transform_normal(normaltrans, from + t * (to - from));
					res.object = geo;
				}
			}
			else if(Cube* cube = dynamic_cast<Cube*>(geo->m_primitive)){
				// NH BOX
				const vec3 x(1, 0, 0);
				const vec3 y(0, 1, 0);
				const vec3 z(0, 0, 1);
				const vec3 c(0, 0, 0);

				Intersection b = computeIntersectionBox(from, to, c, x, y, z, t_min);
				if(b.intersected && b.t > t_min && b.t < res.t){
					res = b;
					res.object = geo;
					res.location = transform(invtrans, res.location);
					res.normal = transform_normal(normaltrans, res.normal);
				}
			}
		}
		return res;
	}

	Intersection computeIntersectionCSG(vec3 _from, vec3 _to, set<GeometryNode*>& inside){
		Intersection intersection = computeIntersection(_from, _to);
		if(intersection.intersected){
			vec3 dir = glm::normalize(_to - _from);
			vec3 nnorm = glm::normalize(intersection.normal);
			bool exiting = glm::dot(nnorm, dir) > 0;

			// if entering a positive and alr inside negative, or entering a negative and alr inside positive
			string name = intersection.object->m_name;
			bool is_negative = is_negative_geo(intersection.object);
			GeometryNode* other_pos = nullptr;
			bool alr_in_pos = false;
			bool alr_in_neg = false;
			for(auto node: inside){
				if(node->m_name == name && node->m_nodeId != intersection.object->m_nodeId){
					if(is_negative_geo(node)){
						alr_in_neg = true;
					}
					else{
						alr_in_pos = true;
						other_pos = node;
					}
				}
			}

			if(alr_in_neg){
				// just go thru
				if(exiting) inside.erase(intersection.object);
				else inside.insert(intersection.object);
				return computeIntersectionCSG(intersection.location, intersection.location + (_to - _from), inside);
			}
			else if(alr_in_pos){
				if(is_negative){
					// intersected negative, alr in positive
					intersection.object = other_pos;
					return intersection;
				}
				else{
					// intersected positive, alr in positive (SHOULDNT HAPPEN MUCH)
					cout << "EDGE CASE" << endl;
					return intersection;
				}	
			}
			else{
				// regular behavior
				if(is_negative){
					// go thru
					if(exiting) inside.erase(intersection.object);
					else inside.insert(intersection.object);
					return computeIntersectionCSG(intersection.location, intersection.location + (_to - _from), inside);
				}	
				else{
					return intersection;
				}
			}
		}
		// no intersection
		return intersection;
	}

	Intersection computeIntersectionCSGBump(vec3 _from, vec3 _to, set<GeometryNode*>& inside){
		Intersection res = computeIntersectionCSG(_from, _to, inside);
				// PERLIN NOISE BUMP MAP
		if(res.intersected && res.object->m_name[0] == 'B'){
			float eps = 0.001;
			mat4 trans = transformations[res.object];
			vec3 p = transform(trans, res.location);
			float nx = get_perlin_noise(p + vec3(eps,0,0)) - get_perlin_noise(p - vec3(eps,0,0));
			float ny = get_perlin_noise(p + vec3(0,eps,0)) - get_perlin_noise(p - vec3(0,eps,0));
			float nz = get_perlin_noise(p + vec3(0,0,eps)) - get_perlin_noise(p - vec3(0,0,eps));
    
    		vec3 grad = vec3(nx, ny, nz) / (2.0 * eps);
    
			res.normal = res.normal - grad * BUMP_SCALE;
		}
		return res;
	}

	const int MAX_BOUNCES = 5;
	vec3 get_color(vec3 from, vec3 to, int bounces, set<GeometryNode*>& inside){
		Intersection intersection = computeIntersectionCSGBump(from, to, inside);
		// Intersection intersection = computeIntersection(from, to);

		if(intersection.intersected){
			PhongMaterial* mat = static_cast<PhongMaterial*>(intersection.object->m_material);
			vec3 color;
			vec3 specular = vec3(0.0f);
			vec3 diffuse = vec3(0.0f);
			vec3 nnorm = glm::normalize(intersection.normal);

			vec3 dir = glm::normalize(to - from);
			bool exiting = glm::dot(nnorm, dir) > 0;
			if(exiting) nnorm = -nnorm;

			for(Light* light: lights){
				// cast shadow ray
				// set<GeometryNode*> inside_shadow_copy = set<GeometryNode*>();
				set<GeometryNode*> inside_shadow_copy = inside;
				Intersection shadow_intersection = computeIntersectionCSGBump(intersection.location, light->position, inside_shadow_copy);
				
				if((!shadow_intersection.intersected) || shadow_intersection.t > 1){
					vec3 l = glm::normalize(light->position - intersection.location);
					vec3 view_v = glm::normalize(eye - intersection.location);
					// vec3 half = glm::normalize(l + view_v);
					float d = glm::distance(light->position, intersection.location);
					float att = light->falloff[0] + light->falloff[1] * d + light->falloff[2] * d * d;
					diffuse +=  (mat->m_kd * glm::clamp(glm::dot(l, nnorm), 0.0f, 1.0f) * light->colour)/att;
					// PHONG-BLINN
						// specular += (mat->m_ks * glm::pow(glm::dot(nnorm, half), mat->m_shininess) * light->colour)/att;
					// PHONG
					specular += (mat->m_ks * glm::pow(glm::clamp(glm::dot(view_v, my_reflect(-l, nnorm)), 0.0f, 1.0f), mat->m_shininess) * light->colour)/att;
				}
			}

			#ifdef PHONG
				vec3 local_color = diffuse +  specular + ambient * mat->m_kd;
				return local_color;
			#endif

			vec3 reflected_color = vec3(0.0f);
			vec3 transmitted_color = vec3(0.0f);

			float n1 = 1.0;
			float n2 = mat->refractive_index;
			if(exiting) std::swap(n1, n2);

			float reflected = fresnel(n1, n2, dir, nnorm, mat->reflectiveness);
			float transmitted = 1 - reflected;

			// reflections
			if(bounces < MAX_BOUNCES && reflected > 0.0){
				vec3 r = my_reflect(dir, nnorm);
				set<GeometryNode*> inside_copy = inside;
				reflected_color = get_color(intersection.location, intersection.location + r, bounces + 1, inside_copy);
			}
			else{
				// out of bounces
				reflected_color = diffuse + ambient * mat->m_kd;
			}
			reflected_color += specular;

			if(mat->transparency > 0.0){
				// REFRACTED
				if(bounces < MAX_BOUNCES && transmitted > 0.0){
					vec3 r = my_refract(dir, nnorm, n1/n2);
					if(glm::length(r) > 1e-6f){
						// make of copy of inside
						set<GeometryNode*> inside_copy = inside;
						if(exiting) inside_copy.erase(intersection.object);
						else inside_copy.insert(intersection.object);
						transmitted_color = get_color(intersection.location, intersection.location + r, bounces + 1, inside_copy);
					}
					else{
						// TIR should be already handled in reflection, but just in case
						reflected = 1.0f;
						transmitted = 0.0f;
					}
				}
				else{
					// out of bounces
					transmitted_color = get_background_color(to - from);
				}
				// return distance used in beers law
				if(exiting){
					vec3 absorbance = kd_to_absorbance(mat->m_kd);
					float distance = glm::distance(from, intersection.location);
					vec3 absorb = exp(-absorbance * distance / mat->transparency);
					transmitted_color *= absorb;
				}
			}
			else{
				// DIFFUSE
				transmitted_color = diffuse + ambient * mat->m_kd;
			}
			

			// float local_i = glm::clamp(1.0f - reflected - transmitted, 0.0f, 1.0f);
			// if(!exiting) refracted_color *= mat->m_kd;
			// color =  local_color * local_i + reflected * reflected_color
			// 	 + transmitted * refracted_color;
			color = reflected * reflected_color + transmitted * transmitted_color;

			color = glm::clamp(color, 0.0f, 1.0f);
			return color;
		}
		return get_background_color(to - from);
	}

	vec3 raycast(vec3 from, vec3 _to){
		set<GeometryNode*> inside;
		return get_color(from, _to, 0, inside);
	}
};

std::mt19937 rng(std::random_device{}());
std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
vec3 random_in_unit_disk() {
    while (true) {
        vec3 p = vec3(dist(rng), dist(rng), 0);
        if (dot(p,p) >= 1) continue;
        return p;
    }
}


void render_rows(vector<int> y_coords, size_t w, size_t h, Image& image, RayCaster& RC, int& progress){
	vector<vector<float>> offsets = {
		{0.0f, 0.0f}
	};
	#ifdef SUPERSAMPLE
		const int div = 3;
		const float THIRD = 1.0f/(float(div));
		offsets = {};
		for(int i = -(div/2); i < div/2 + 1; i ++){
			for(int j = -(div/2); j < div/2 + 1; j ++){
				offsets.push_back({THIRD * (float) i, THIRD * (float) j});
			}
		}
	#endif

	vec3 ww = glm::normalize(RC.view - RC.eye);
	vec3 uu = glm::normalize(glm::cross(RC.up, ww));
	vec3 vv = glm::cross(ww, uu);
	mat4 ROT_MAT = glm::mat4(
					glm::vec4(uu, 0.0f),
					glm::vec4(vv, 0.0f),
					glm::vec4(ww, 0.0f),
					glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));


	for(uint _y: y_coords){

		for (uint _x = 0; _x < w; ++_x) {
			vec3 pixel_sum = vec3(0.0f);
			for(auto& offset: offsets){
				for(int _i = 0; _i < DOF_NUM_SAMPLES; _i ++){

				
					float x = _x + offset[0];
					float y = _y + offset[1];
					float d = glm::distance(RC.eye, RC.view);
					float hh = 2.0f * d * glm::tan(glm::radians(RC.fovy/2.0f));
					float ratio = hh / (float) h;

					// translate and scale
					vec4 vc = vec4(
						((float)x - ((float)w)/2.0f) * (-ratio), 
						((float) y - ((float)h)/2.0f) * (-ratio), 
						glm::distance(RC.eye, RC.view) * 1.0f,
						1.0f);
					
					
					// rotate
					vec4 wc = ROT_MAT * vc;
					
					// final translation
					for(int i = 0; i < 3; i ++){
						wc[i] += RC.eye[i];
					}

					// offset by lens for DoF blur
					// DEERMINISTIC
					float rng_scale = 2.0f;
					float phi = (_i + dist(rng)/rng_scale) * 2.399963f; // golden angle in radians
					float r = sqrt((_i+0.5f + dist(rng)/rng_scale)/DOF_NUM_SAMPLES);
					vec3 offset = LENS_RADIUS * r * (cos(phi) * uu + sin(phi) * vv);
					vec3 eye_offset = RC.eye + offset;
					// RANDOM
					// vec3 offset_2d = LENS_RADIUS * random_in_unit_disk();
					// vec3 eye_offset = RC.eye + offset_2d.x * uu + offset_2d.y * vv;

					vec3 dir = vec3(wc) - RC.eye;
					// Project onto focal plane
					float t = FOCAL_LENGTH / dot(ww, dir);
					vec3 focal_point = RC.eye + t * dir;
					vec3 color = RC.raycast(eye_offset, focal_point);
					pixel_sum += color;
				}
			}
			for(int i = 0; i < 3; i ++){ 
				image(_x, _y, i) = ((double) pixel_sum[i])/((double) (offsets.size() * DOF_NUM_SAMPLES));
			}

			progress += 1;
			// if(progress % (2024 * 32) == 0){
			// 	cout << "Progress: " << ((float)(progress))/(w * h) << endl;
			// }
		}
	}
}


const int NUM_THREADS = std::thread::hardware_concurrency();
void A4_Render_Frame(
		// What to render  
		SceneNode * root,

		// Image to write to, set to a given width and height  
		Image & image,

		// Viewing parameters  
		 glm::vec3 & eye,
		 glm::vec3 & view,
		const glm::vec3 & up,
		double fovy,

		// Lighting parameters  
		const glm::vec3 & ambient,
		const std::list<Light *> & lights,
		bool lerp_cam = false,
		GeometryNode* lerp_target = nullptr,
		vec3 cam_offset = vec3(0.0f),
		bool should_render = true
) {
	RayCaster RAYCASTER(root, image, eye, view, up, fovy, ambient, lights);

	float cam_lerp = 0.03f;
	float view_lerp = 0.045f;
	if(lerp_cam){
		vec3 ball_position = vec3(RAYCASTER.inv_transformations[lerp_target][3]);
		cout << glm::to_string(ball_position) << endl;
		eye = cam_lerp * (ball_position + cam_offset) + (1 - cam_lerp) * eye;
		view = view_lerp * (ball_position) + (1 - view_lerp) * view;
	}
	RAYCASTER.eye = eye;
	RAYCASTER.view = view;

	if(!should_render) return;

	size_t h = image.height();
	size_t w = image.width();

	float total_pixels = h * w;

	int progress = 0;
	std::vector<std::thread> threads;
	int num_threads = std::min((int)h, NUM_THREADS);
	int rows_per_thread = h / num_threads;
	std::vector<int> y_coords(h);
	for(int i = 0; i < h; i ++) y_coords[i] = i;
	std::shuffle(y_coords.begin(), y_coords.end(), rng);

	for (int i = 0; i < num_threads; ++i) {
        int start_y = i * rows_per_thread;
        int end_y = (i == num_threads - 1) ? h : start_y + rows_per_thread;
		std::vector<int> slice(y_coords.begin() + start_y, y_coords.begin() + end_y);
        threads.emplace_back(render_rows, slice, w, h, std::ref(image), std::ref(RAYCASTER), std::ref(progress));
    }

	for (auto& t : threads) {
        t.join();
    }

    // std::cout << "Rendering complete!\n";

}

// find node with name
GeometryNode* find_geo_node(SceneNode* root, const string& name){
	if(!root) return nullptr; 
	if(root->m_name == name && root->m_nodeType == NodeType::GeometryNode){
		return dynamic_cast<GeometryNode*>(root);
	}

	for(auto child: root->children){
		auto k = find_geo_node(child, name);
		if(k) return k;
	}

	return nullptr;
}
// find node with name
SceneNode* find_node(SceneNode* root, const string& name){
	if(!root) return nullptr; 
	if(root->m_name == name ){
		return root;
	}

	for(auto child: root->children){
		auto k = find_node(child, name);
		if(k) return k;
	}

	return nullptr;
}

string pad_zeroes(int i){
	string s = to_string(i);
	while(s.size() < 4){
		s = "0" + s;
	}
	return s;
}


// render whole anim
void A4_Render(
		// What to render  
		SceneNode * root,

		// Image to write to, set to a given width and height  
		Image & image,

		// Viewing parameters  
		const glm::vec3 & _eye,
		const glm::vec3 & _view,
		const glm::vec3 & up,
		double fovy,

		// Lighting parameters  
		const glm::vec3 & ambient,
		const std::list<Light *> & lights 
){
	vec3 eye = _eye;
	vec3 view = _view;
	std::cout << "F20: Calling A4_Render_Frame(\n" <<
		"\t" << *root <<
		"\t" << "Image(width:" << image.width() << ", height:" << image.height() << ")\n"
		"\t" << "eye:  " << glm::to_string(eye) << std::endl <<
		"\t" << "view: " << glm::to_string(view) << std::endl <<
		"\t" << "up:   " << glm::to_string(up) << std::endl <<
		"\t" << "fovy: " << fovy << std::endl <<
		"\t" << "ambient: " << glm::to_string(ambient) << std::endl <<
		"\t" << "lights{" << std::endl;

	for(const Light * light : lights) {
		std::cout << "\t\t" <<  *light << std::endl;
	}
	std::cout << "\t}" << std::endl;
	std:: cout <<")" << std::endl;

	std::cout << "NUMBER OF THREADS: " << NUM_THREADS << std::endl;

	// TODO make at least 512
	const uint width = 512;
	const uint height = width;

	SceneNode* pendulum = find_node(root, "pendulum");
	SceneNode* disk = find_node(root, "Bdisk");
	SceneNode* ball = find_node(root, "Ball");
	SceneNode* pendulum_end = find_node(root, "pend");
	SceneNode* ball_pos = find_node(root, "ball_pos");
	SceneNode* ball2 = find_node(root, "ball2");
	SceneNode* polisher = find_node(root, "polisher");
	SceneNode* polisher_pos = find_node(root, "polisher_pos");
	// SceneNode* polisher2 = find_node(root, "polisher2");
	// SceneNode* polisher2_pos = find_node(root, "polisher2_pos");
	SceneNode* landing_n = find_node(root, "Blanding");
	SceneNode* ball3 = find_node(root, "ball3");



	if(!polisher_pos) cout << "HIHIHIHI";

	vec3 cam_offset = eye - view;
	const float G = 9.0f;


	// ========================== DEFINE ANIMATION =======================
	vector<map<SceneNode*, mat4>> frame_transformations;



	// SWINGING
	float theta = 3.141592f/4; // 45 deg
	float pend_len = 6.0f;
    float ang_vel = 0.0;
    float prevTheta = theta;

	int FPS_MULTIPLIER = 2;
	const float dt = 1.0f/24.0f / (float) FPS_MULTIPLIER;
	const int swing_frames = 256 * FPS_MULTIPLIER;

    for(int f = 0; f < swing_frames; f++){
        // ang_vel += (-(G/pend_len) * sin(theta)) * dt;
        // theta += ang_vel * dt;

        // // Compute change in angle
        // float deltaTheta = theta - prevTheta;
        // prevTheta = theta;

		map<SceneNode*, mat4> frame;
		// frame[pendulum] = glm::rotate(mat4(1.0f), deltaTheta, vec3(0.0f, 0.0f, 1.0f));
		frame_transformations.push_back(frame);
    }

	// FALLING
	const int falling_frames = 40  * FPS_MULTIPLIER;
	vec3 velocity = vec3(0.0f);
	for(int i = 0; i < falling_frames; i ++){
		map<SceneNode*, mat4> frame;
		frame[ball_pos] = glm::translate(mat4(1.0f), velocity * dt);
		velocity += vec3(0.0f, -G, 0.0f) * dt;
		frame_transformations.push_back(frame);
	}

	// BOUNCING
	float speed = glm::length(velocity);
	float angle = glm::radians(70.0f);
	velocity = glm::normalize(vec3(glm::cos(angle), glm::sin(angle), 0.0f)) * speed;

	const int bouncing_frames = 40  * FPS_MULTIPLIER;
	for(int i = 0; i < bouncing_frames; i ++){
		map<SceneNode*, mat4> frame;
		frame[ball_pos] = glm::translate(mat4(1.0f), velocity * dt);
		velocity += vec3(0.0f, -G, 0.0f) * dt;
		frame_transformations.push_back(frame);
	}

	// stay still, other ball falls
	const int stay_still_frames = 30  * FPS_MULTIPLIER;
	for(int i = 0; i < stay_still_frames; i ++){
		map<SceneNode*, mat4> frame;
		frame[ball2] = glm::translate(mat4(1.0f), velocity * dt);
		velocity += vec3(0.0f, -G, 0.0f) * dt;
		frame_transformations.push_back(frame);
	}

	// polish
	const int enlarge_frames = 20  * FPS_MULTIPLIER;
	float prev_scale = 0.0001;
	for(int i = 0; i < enlarge_frames; i ++){
		float ratio = (float) (i + 1) / (float) (enlarge_frames);
		map<SceneNode*, mat4> frame;
		float desired_scale = (1.0f - glm::cos(ratio * 3.141592))/2.0f / prev_scale;
		frame[polisher] = glm::scale(mat4(1.0f), vec3(desired_scale, 1.0f, desired_scale));
		prev_scale = desired_scale * prev_scale;
		// cout << prev_scale << endl;

		frame_transformations.push_back(frame);
	}
	const int drop_frames = 50  * FPS_MULTIPLIER;
	float total_dist = 3.02f;
	float prev = 0.0f;
		for(int i = 0; i < drop_frames; i ++){
		float ratio = (float) (i + 1) / (float) (drop_frames);
		map<SceneNode*, mat4> frame;
		float delta = (-(1.0f - glm::cos(ratio * 3.141592))/2.0f) * total_dist - prev;
		frame[polisher_pos] = glm::translate(mat4(1.0f), vec3(0.0f, delta, 0.0f));
		prev = prev + delta;

		frame_transformations.push_back(frame);
	}
	const int delarge_frames = 20  * FPS_MULTIPLIER;
	prev_scale = 1.0;
	for(int i = 0; i < delarge_frames; i ++){
		float ratio = (float) (i + 1) / (float) (enlarge_frames);
		map<SceneNode*, mat4> frame;
		float desired_scale = (1.0f + glm::cos(ratio * 3.141592))/2.0f / prev_scale;
		frame[polisher] = glm::scale(mat4(1.0f), vec3(desired_scale, 1.0f, desired_scale));
		prev_scale = desired_scale * prev_scale;
		// cout << prev_scale << endl;

		frame_transformations.push_back(frame);
	}

	// // cut again
	// prev_scale = 0.0001;
	// for(int i = 0; i < enlarge_frames; i ++){
	// 	float ratio = (float) (i + 1) / (float) (enlarge_frames);
	// 	map<SceneNode*, mat4> frame;
	// 	float desired_scale = (1.0f - glm::cos(ratio * 3.141592))/2.0f / prev_scale;
	// 	frame[polisher2] = glm::scale(mat4(1.0f), vec3(desired_scale, 1.0f, desired_scale));
	// 	prev_scale = desired_scale * prev_scale;

	// 	frame_transformations.push_back(frame);
	// }
	// total_dist = 5.0f;
	// prev = 0.0f;
	// 	for(int i = 0; i < drop_frames; i ++){
	// 	float ratio = (float) (i + 1) / (float) (drop_frames);
	// 	map<SceneNode*, mat4> frame;
	// 	float delta = (-(1.0f - glm::cos(ratio * 3.141592))/2.0f) * total_dist - prev;
	// 	frame[polisher2_pos] = glm::translate(mat4(1.0f), vec3(0.0f, 0.0f, delta));
	// 	prev = prev + delta;

	// 	frame_transformations.push_back(frame);
	// }
	// prev_scale = 1.0;
	// for(int i = 0; i < delarge_frames; i ++){
	// 	float ratio = (float) (i + 1) / (float) (enlarge_frames);
	// 	map<SceneNode*, mat4> frame;
	// 	float desired_scale = (1.0f + glm::cos(ratio * 3.141592))/2.0f / prev_scale;
	// 	frame[polisher2] = glm::scale(mat4(1.0f), vec3(desired_scale, 1.0f, desired_scale));
	// 	prev_scale = desired_scale * prev_scale;

	// 	frame_transformations.push_back(frame);
	// }

	// disintegrate landing
	total_dist = 4.0f;
	prev = 0.0f;
	const int disintegrate_frames = 40  * FPS_MULTIPLIER;
	for(int i = 0; i < disintegrate_frames; i ++){
		float ratio = (float) (i + 1) / (float) (disintegrate_frames);
		map<SceneNode*, mat4> frame;
		float delta = (-(1.0f - glm::cos(ratio * 3.141592))/2.0f) * total_dist - prev;
		frame[landing_n] = glm::translate(mat4(1.0f), vec3(0.0f, -delta, 0.0f));
		prev = prev + delta;
		frame_transformations.push_back(frame);
	}


	// fall into home
	const int falling_frames2 = 35  * FPS_MULTIPLIER;
	velocity = vec3(0.0f);
	for(int i = 0; i < falling_frames2; i ++){
		map<SceneNode*, mat4> frame;
		frame[ball3] = glm::translate(mat4(1.0f), velocity * dt);
		frame[ball_pos] = glm::translate(mat4(1.0f), velocity * dt);
		frame[polisher_pos] = glm::translate(mat4(1.0f), velocity * dt);

		velocity += vec3(0.0f, -G, 0.0f) * dt;
		frame_transformations.push_back(frame);
	}

	// peace
	const int peace_frames = 40 * FPS_MULTIPLIER;
	for(int i = 0; i < peace_frames; i ++){
		map<SceneNode*, mat4> frame;
		frame_transformations.push_back(frame);
	}
	


	// SPINNING
	int TOTAL_FRAMES = frame_transformations.size();
	float disk_speed = 1.0f/glm::sqrt(pend_len/G) * dt * 0.96;
	for(int f = 0; f < TOTAL_FRAMES; f ++){
		frame_transformations[f][disk] = glm::rotate(mat4(1.0f), disk_speed, vec3(1.0f, 0.0f, 0.0f));
	}
	// SWINGING
		// const int swing_frames = 256;

    for(int f = 0; f < TOTAL_FRAMES; f++){
        ang_vel += (-(G/pend_len) * sin(theta)) * dt;
        theta += ang_vel * dt;

        // Compute change in angle
        float deltaTheta = theta - prevTheta;
        prevTheta = theta;

		frame_transformations[f][pendulum] = glm::rotate(mat4(1.0f), deltaTheta, vec3(0.0f, 0.0f, 1.0f));
    }


	// ====================================================================
	// first frame
	int frame_idx = 0;
	string prefix = "FinalFrames/f_";
	// string file_name = prefix + pad_zeroes(frame_idx) + ".png";
	// Image first_image(width, height);
	// A4_Render_Frame(root, first_image, eye, view, up, fovy, ambient, lights);
	// first_image.savePng(file_name);

	int cam_start_move = (192 + 48) * FPS_MULTIPLIER;
	
	int START_FRAME = 0;
	int END_FRAME = std::min((int) frame_transformations.size(), 9999);


	// Find what frame to continue on
	std::vector<std::string> files;
	for (const auto& entry : fs::directory_iterator("FinalFrames/")) {
        if (entry.is_regular_file()) {
            files.push_back(entry.path().filename().string());
        }
    }
	START_FRAME = glm::max((int)files.size() - 1, 0);
	cout << "RESUMING FROM FRAME " << START_FRAME << endl;




	bool detached = false;
	for(int i = 0; i < frame_transformations.size(); i ++){
		auto transformations = frame_transformations[i];
		cout << "Finished Frame " << i << " ==================================" << endl;
		frame_idx += 1;
		string file_name = prefix +  pad_zeroes(i + 1) + ".png";

		for(const auto& pair : transformations) {
			SceneNode* node = pair.first;
			mat4 transformation = pair.second;
			
			node->set_transform(transformation * node->get_transform());
		}

		// DETACH
		if(i == 256 * FPS_MULTIPLIER){
			detached = true;
			pendulum_end->children = {};
			root->children.push_back(ball_pos);
			ball_pos->translate(vec3(4.242905f, 1.75767f, 0.0f));
		}

		bool lerp_cam = false;
		if(i >= cam_start_move){
			lerp_cam = true;
		}

		bool should_render = (i >= START_FRAME) && (i < END_FRAME);
		if(!should_render) cout << "SKIPPING " << i + 1 << endl;

		if(should_render){
			Image _image(width, height);
			A4_Render_Frame(root, _image, eye, view, up, fovy, ambient, lights, 
				lerp_cam,static_cast<GeometryNode*>(ball), cam_offset, should_render);
			if(should_render) _image.savePng(file_name);
		}
		else{
			A4_Render_Frame(root, image, eye, view, up, fovy, ambient, lights, 
			lerp_cam,static_cast<GeometryNode*>(ball), cam_offset, should_render);
		}
	}

}