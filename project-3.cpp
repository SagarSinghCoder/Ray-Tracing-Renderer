#include <iostream>
#include <fstream>
#include <cmath>
#include <algorithm>

const float EPSILON = 1e-4f;

struct Vec3 {
    float x, y, z;
    Vec3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x - v.x, y - v.y, z - v.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    Vec3 operator/(float s) const { return Vec3(x / s, y / s, z / s); }

    float dot(const Vec3& v) const { return x * v.x + y * v.y + z * v.z; };
    Vec3 normalize() const { float len = std::sqrt(dot(*this)); return *this / len; }
    Vec3 reflect(const Vec3& normal) const { return *this - normal * (2 * this->dot(normal)); }
};

struct Ray {
    Vec3 origin, direction;
    Ray(const Vec3& o, const Vec3& d) : origin(o), direction(d.normalize()) {}
};

struct Sphere {
    Vec3 center;
    float radius;
    Vec3 color;

    Sphere(const Vec3& c, float r, const Vec3& col) : center(c), radius(r), color(col) {}

    bool intersect(const Ray& ray, float& t) const {
        Vec3 oc = ray.origin - center;
        float a = ray.direction.dot(ray.direction);
        float b = 2.0f * oc.dot(ray.direction);
        float c = oc.dot(oc) - radius * radius;
        float discriminant = b * b - 4 * a * c;
        if (discriminant < 0) return false;

        float temp = (-b - std::sqrt(discriminant)) / (2.0f * a);
        if (temp > EPSILON) {
            t = temp;
            return true;
        }
        return false;
    }
};

class RayTracer {
private:
    const int width = 800;
    const int height = 600;
    Sphere spheres[2] = {
        Sphere(Vec3(-0.7, 0, -3), 0.5, Vec3(255, 0, 0)),
        Sphere(Vec3(0.7, -0.3, -4), 0.7, Vec3(0, 0, 255))
    };

    int num_spheres = 2;

    bool is_in_shadow(const Vec3& point, const Vec3& light_dir) {
        Vec3 origin = point + light_dir * EPSILON;  // Shift origin slightly
        Ray shadow_ray(origin, light_dir);
        for (int i = 0; i < num_spheres; i++) {
            float t;
            if (spheres[i].intersect(shadow_ray, t)) {
                return true;
            }
        }
        return false;
    }

    Vec3 compute_lighting(const Vec3& point, const Vec3& normal, const Vec3& light_dir) {
        if (is_in_shadow(point, light_dir)) {
            return Vec3(30, 30, 30); // dim ambient in shadow
        }
        float intensity = std::max(0.0f, normal.dot(light_dir));
        return Vec3(255, 255, 255) * intensity;
    }

    Vec3 trace_ray(const Ray& ray, int depth) {
        if (depth > 3) return Vec3(0, 0, 0);

        float closest_t = 1e9;
        const Sphere* hit_sphere = nullptr;
        for (int i = 0; i < num_spheres; i++) {
            float t;
            if (spheres[i].intersect(ray, t) && t < closest_t) {
                closest_t = t;
                hit_sphere = &spheres[i];
            }
        }

        if (hit_sphere) {
            Vec3 hit_point = ray.origin + ray.direction * closest_t;
            Vec3 normal = (hit_point - hit_sphere->center).normalize();
            Vec3 light_dir = Vec3(-1, -1, -1).normalize();

            Vec3 direct_color = compute_lighting(hit_point, normal, light_dir) * 0.8f;
            Vec3 object_color = hit_sphere->color * 0.6f;

            Vec3 reflected_dir = ray.direction.reflect(normal);
            Vec3 reflected_origin = hit_point + normal * EPSILON;
            Ray reflected_ray(reflected_origin, reflected_dir);
            Vec3 reflected_color = trace_ray(reflected_ray, depth + 1) * 0.3f;

            return direct_color + object_color + reflected_color;
        }
        return Vec3(0, 0, 0); // background color
    }

public:
    void render() {
        std::ofstream image("output.ppm");
        image << "P3\n" << width << " " << height << "\n255\n";

        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                float u = (x - width / 2.0f) / width;
                float v = (height / 2.0f - y) / height;
                Ray ray(Vec3(0, 0, 0), Vec3(u, v, -1));
                Vec3 color = trace_ray(ray, 0);

                image << (int)std::min(255.0f, color.x) << " "
                      << (int)std::min(255.0f, color.y) << " "
                      << (int)std::min(255.0f, color.z) << " ";
            }
            image << "\n";
        }

        image.close();
        std::cout << "Rendered image saved as output.ppm\n";
    }
};

int main() {
    RayTracer renderer;
    renderer.render();
    return 0;
}
