// Termm--Fall 2020

#include "PhongMaterial.hpp"

PhongMaterial::PhongMaterial(
	const glm::vec3& kd, const glm::vec3& ks, double shininess, double reflectiveness, double transparency, double refractive_index)
	: m_kd(kd)
	, m_ks(ks)
	, m_shininess(shininess), reflectiveness(reflectiveness),
	transparency(transparency), refractive_index(refractive_index)
{}

PhongMaterial::~PhongMaterial()
{}
