#include "Renderer.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
Color shadeLight(const Scene& scene,
                 const HitRecord& hit,
                 const Vec3& viewDir,
                 const Color& texDiffuse,
                 const Vec3& L,
                 float lightDist,
                 const Color& lightColor) {
    float ndotl = hit.normal.dot(L);
    if (ndotl <= 0.0f) return {0.0f, 0.0f, 0.0f};

    constexpr float kShadowEps = 1e-3f;
    Ray shadowRay{hit.point + hit.normal * kShadowEps, L};
    if (scene.anyHit(shadowRay, kShadowEps, lightDist - kShadowEps)) {
        return {0.0f, 0.0f, 0.0f};
    }

    const Material& mat = hit.object->material();
    Vec3 R = (hit.normal * (2.0f * ndotl) - L).normalized();
    float spec = std::pow(std::max(0.0f, R.dot(viewDir)), mat.shininess);

    Color diffuse = (texDiffuse * lightColor) * ndotl;
    Color specular = (mat.ks * lightColor) * spec;
    return diffuse + specular;
}
} // namespace

void Renderer::render(const Scene& scene,
                      const Camera& camera,
                      Framebuffer& fb,
                      const Object* selectedRoot) const {
    const int width = fb.width();
    const int height = fb.height();
    const Camera camSnapshot = camera;

#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic, 4)
#endif
    for (int py = 0; py < height; ++py) {
        for (int px = 0; px < width; ++px) {
            Ray ray = camSnapshot.generateRay(px, py, width, height);
            HitRecord hit;
            if (!scene.closestHit(ray, 1e-4f, std::numeric_limits<float>::infinity(), hit)) {
                // Degradê de céu dinâmico conforme a hora do dia
                float tSky = std::clamp(0.55f * (ray.dir.y + 0.16f), 0.0f, 1.0f);
                Color sky = scene.skyHorizon * (1.0f - tSky) + scene.skyZenith * tSky;
                fb.setPixel(px, py, sky);
                continue;
            }

            const Material& mat = hit.object->material();
            Color texDiff = mat.diffuseAt(hit.u, hit.v);
            Vec3 V = (-ray.dir).normalized();

            // Componente ambiente (modulada pela textura sem zerar ka) + emissão (globo do poste)
            Color finalColor = (mat.ka * texDiff) * scene.ambientLight;
            if (scene.lampActive()) {
                finalColor = finalColor + mat.emissive;
            }

            // Luz Pontual com atenuação suave por distância
            if (scene.pointLight.enabled) {
                Vec3 toL = scene.pointLight.position - hit.point;
                float dist = toL.length();
                float atten = 1.0f / (1.0f + 0.035f * dist + 0.008f * dist * dist);
                finalColor = finalColor + shadeLight(
                    scene, hit, V, texDiff, toL / dist, dist, scene.pointLight.intensity * atten);
            }

            // Luz Spot (verifica cone antes de disparar shadow ray)
            if (scene.spotLight.enabled) {
                float spotFactor = scene.spotLight.factorAt(hit.point);
                if (spotFactor > 1e-4f) {
                    Vec3 toL = scene.spotLight.position - hit.point;
                    float dist = toL.length();
                    float atten = 1.0f / (1.0f + 0.02f * dist + 0.004f * dist * dist);
                    finalColor = finalColor + shadeLight(
                        scene, hit, V, texDiff, toL / dist, dist,
                        scene.spotLight.intensity * (spotFactor * atten));
                }
            }

            // Luz Direcional (Sol)
            if (scene.dirLight.enabled) {
                Vec3 L = (-scene.dirLight.direction).normalized();
                finalColor = finalColor + shadeLight(
                    scene, hit, V, texDiff, L, std::numeric_limits<float>::infinity(),
                    scene.dirLight.intensity);
            }

            // Destaque sutil no objeto selecionado via Pick
            if (selectedRoot && hit.rootObject == selectedRoot) {
                finalColor = finalColor * 0.78f + Color{0.22f, 0.20f, 0.04f};
            }

            fb.setPixel(px, py, finalColor);
        }
    }
}

bool Renderer::pick(const Scene& scene,
                    const Camera& camera,
                    int px, int py,
                    int width, int height,
                    HitRecord& outHit) const {
    Ray ray = camera.generateRay(px, py, width, height);
    return scene.closestHit(ray, 1e-4f, std::numeric_limits<float>::infinity(), outHit);
}
