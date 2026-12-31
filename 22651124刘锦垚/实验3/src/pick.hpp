#pragma once
#include "camera.hpp"
#include "motion.hpp"
#include <limits>

// 鼠标双击时只计算一次。用渲染时相同的物体变换，取射线最先碰到的三角形。
inline bool focusAt(Camera& cam, const Model& model, bool train, float phase,
                    float ndcX, float ndcY, float aspect) {
    float k = std::tan(.5f * cam.fovy);
    Vec3 ray = unit(cam.forward() + cam.right()*(ndcX*aspect*k) + cam.up()*(ndcY*k));
    float nearest = std::numeric_limits<float>::max();
    for (const auto& batch : model.batches) {
        Mat4 m = model.transform();
        if (train) m = m * motion::transform(batch.group, phase);
        for (int i=batch.first; i<batch.first+batch.count; i+=3) {
            Vec3 a = m.point(model.vertices[i].position);
            Vec3 e1 = m.point(model.vertices[i+1].position) - a;
            Vec3 e2 = m.point(model.vertices[i+2].position) - a;
            Vec3 p = cross(ray, e2);
            float det = dot(e1,p);
            if (std::abs(det)<1e-10f) continue;
            Vec3 s = cam.eye-a;
            float u = dot(s,p)/det;
            if (u<0 || u>1) continue;
            Vec3 q = cross(s,e1);
            float v = dot(ray,q)/det;
            if (v<0 || u+v>1) continue;
            float t = dot(e2,q)/det;
            if (t>.018f && t<nearest) nearest=t;
        }
    }
    if (nearest==std::numeric_limits<float>::max()) return false;
    Vec3 hit = cam.eye + ray*nearest;
    float d = std::clamp(.48f*nearest, .25f, 4.25f);
    cam.aim(hit-ray*d, hit, 36, false);
    return true;
}
