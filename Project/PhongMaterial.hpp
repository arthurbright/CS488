// Termm--Fall 2020

#pragma once

#include <glm/glm.hpp>

#include "Material.hpp"

class PhongMaterial : public Material {
public:
  PhongMaterial(const glm::vec3& kd, const glm::vec3& ks, double shininess, double reflectiveness, double transparency, double refractive_index);
  virtual ~PhongMaterial();

// private:
  glm::vec3 m_kd;
  glm::vec3 m_ks;

  double m_shininess;
  double reflectiveness;
  double refractive_index;
  double transparency;
};
