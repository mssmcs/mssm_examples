// Makes everything dark blue, except around the lamp. It returns light, not a color: see
// EffectBlend::light.

// The same as Night in main.cpp
struct Night {
    size: vec2f, // of the window
    lamp: vec2f, // where the lamp is in the window
    darkness: f32, // 0 is day, and 1 is night
}

@group(1) @binding(0) var<uniform> night: Night;

fn effect(uv: vec2f) -> vec4f {
    let near = clamp(1.0 - distance(uv * night.size, night.lamp) / 220.0, 0.0, 1.0);
    let lampLight = vec3f(1.0, 0.72, 0.32) * near * near;
    return vec4f(mix(vec3f(1.0), vec3f(0.30, 0.38, 0.62) + lampLight, night.darkness), 1.0);
}
