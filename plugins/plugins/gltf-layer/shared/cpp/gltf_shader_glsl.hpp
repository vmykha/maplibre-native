// GLSL source for the `gltf` plugin layer, the OpenGL ES 3.0 and Vulkan translation of gltf_shader_metal.hpp.
//
// One source serves both: MLN_GLTF_VULKAN, defined first, picks the Vulkan declarations, which give every input and
// output a location and the uniform block a descriptor set. The algorithm is the same, so it is written once.
#pragma once

#define MLN_GLTF_GLSL_DECLARATIONS \
    R"SHADER(
#if MLN_GLTF_VULKAN
#define GLTF_LOCATION(n) layout(location = n)
#define GLTF_UNIFORM_LAYOUT layout(std140, set = DRAWABLE_UBO_SET_INDEX, binding = MLN_PLUGIN_UNIFORM_0_BINDING)
#else
#define GLTF_LOCATION(n)
#define GLTF_UNIFORM_LAYOUT layout(std140)
#endif
)SHADER"

#define MLN_GLTF_GLSL_VERTEX \
    R"SHADER(
#if MLN_GLTF_VULKAN
layout(location = 0) in ivec2 a_position;   // the anchor's tile coordinate, repeated for every mesh vertex
#else
in vec2 a_position;
#endif
#if !MLN_PLUGIN_PROPERTY_MODEL_HEADING_IS_UNIFORM
GLTF_LOCATION(1) in vec2 a_heading;
#endif
#if !MLN_PLUGIN_PROPERTY_MODEL_SCALE_IS_UNIFORM
GLTF_LOCATION(2) in vec2 a_scale;
#endif
#if !MLN_PLUGIN_PROPERTY_MODEL_OPACITY_IS_UNIFORM
GLTF_LOCATION(3) in vec2 a_opacity;
#endif
GLTF_LOCATION(4) in vec3 a_model;           // mesh vertex, in mesh units
GLTF_LOCATION(5) in vec3 a_normal;
GLTF_LOCATION(6) in vec4 a_color;           // straight alpha

GLTF_UNIFORM_LAYOUT uniform GltfUBO {
    mat4 matrix;
    vec4 camera;        // pixels_to_gl_units.xy, pixels_to_tile_units, unused
    vec4 view;          // bearing, pixel_ratio, pixels_per_meter, unused
    float heading;
    float scale;
    float opacity;
    float padding;
    vec4 interpolation; // heading, scale, opacity, unused
} u;

GLTF_LOCATION(0) out vec3 v_normal;
GLTF_LOCATION(1) out vec4 v_color;

void main() {
    float heading = u.heading;
#if !MLN_PLUGIN_PROPERTY_MODEL_HEADING_IS_UNIFORM
    heading = mix(a_heading.x, a_heading.y, u.interpolation.x);
#endif
    float scale = u.scale;
#if !MLN_PLUGIN_PROPERTY_MODEL_SCALE_IS_UNIFORM
    scale = mix(a_scale.x, a_scale.y, u.interpolation.y);
#endif
    float opacity = u.opacity;
#if !MLN_PLUGIN_PROPERTY_MODEL_OPACITY_IS_UNIFORM
    opacity = mix(a_opacity.x, a_opacity.y, u.interpolation.z);
#endif

    vec2 center = vec2(a_position);
    // The projection reads z as meters and scales it by pixels-per-meter.
    float pixelsPerMeter = u.view.z;

    float tileUnitsPerMeshUnit = scale * pixelsPerMeter * u.camera.z;

    // glTF is right-handed with +Y up and its front facing +Z, which leaves +X on the model's left. At heading 0
    // the front faces north, so +Z is north, +Y up and +X west: a rotation, where +X east would mirror the model.
    // Tile y grows southwards, and the heading turns clockwise.
    float b = heading * 0.017453292519943295;
    float c = cos(b);
    float s = sin(b);
    vec2 ground = vec2(-c * a_model.x + s * a_model.z, -s * a_model.x - c * a_model.z);

    gl_Position = u.matrix * vec4(center + ground * tileUnitsPerMeshUnit, a_model.y * scale, 1.0);
    v_normal = vec3(-c * a_normal.x + s * a_normal.z, -s * a_normal.x - c * a_normal.z, a_normal.y);
    v_color = vec4(a_color.rgb, a_color.a * clamp(opacity, 0.0, 1.0));
#if MLN_GLTF_VULKAN
    applySurfaceTransform();
#endif
}
)SHADER"

#define MLN_GLTF_GLSL_FRAGMENT \
    R"SHADER(
GLTF_LOCATION(0) in vec3 v_normal;
GLTF_LOCATION(1) in vec4 v_color;
#if MLN_GLTF_VULKAN
layout(location = 0) out vec4 fragColor;
#endif

void main() {
    float light = 0.32 + 0.68 * max(dot(normalize(v_normal), normalize(vec3(0.35, -0.45, 0.82))), 0.0);
    fragColor = vec4(v_color.rgb * light * v_color.a, v_color.a);
}
)SHADER"

inline constexpr char gltfOpenGLVertex[] =
    "#define MLN_GLTF_VULKAN 0\n" MLN_GLTF_GLSL_DECLARATIONS MLN_GLTF_GLSL_VERTEX;
inline constexpr char gltfOpenGLFragment[] =
    "#define MLN_GLTF_VULKAN 0\n" MLN_GLTF_GLSL_DECLARATIONS MLN_GLTF_GLSL_FRAGMENT;
inline constexpr char gltfVulkanVertex[] =
    "#define MLN_GLTF_VULKAN 1\n" MLN_GLTF_GLSL_DECLARATIONS MLN_GLTF_GLSL_VERTEX;
inline constexpr char gltfVulkanFragment[] =
    "#define MLN_GLTF_VULKAN 1\n" MLN_GLTF_GLSL_DECLARATIONS MLN_GLTF_GLSL_FRAGMENT;

#undef MLN_GLTF_GLSL_DECLARATIONS
#undef MLN_GLTF_GLSL_VERTEX
#undef MLN_GLTF_GLSL_FRAGMENT
