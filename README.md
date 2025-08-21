# opengl-terrain-demo

## Procedural Terrain Generation
This project generates a procedural terrain mesh entirely on the CPU. The terrain is built from a grid of resolution m × n, and shaped using mathematical displacement functions, Perlin noise, and Bezier curve deformation. The final mesh supports dynamic lighting using deferred rendering.

## Terrain Features
The terrain starts as a flat grid in the XZ plane. Each vertex is displaced based on its distance from the center of the mesh and other spatial features.

Features:
1. Concave and Convex Displacement
- Vertices within a defined radius are displaced using a parabolic function to simulate a lake (convex) or mountain base (concave).
- Formula used:
```c
d = sqrt(x*x + z*z) / radius;
if (d < 1)
    y = (d*d / 2.0) * hmax;
else
    y = (1 - ((2 - d)^2 / 2.0)) * hmax;
```

2. Mountain Noise
- Perlin noise is applied to simulate natural elevation variation.
- Noise is blended using smoothstep and lerp for smooth transitions.

```c
glm::vec3 noiseInput(x * noiseScale, z * noiseScale, 0.0f);
float noise = glm::perlin(noiseInput);
float t = glm::smoothstep(transitionStart, transitionEnd, d);
y = glm::lerp(baseHeight, baseHeight + noise * noiseAmplitude, t);
```

3. Waterfall Curvature via Bezier Curve
- A cubic Bezier curve defines the path of a waterfall.
- Each vertex is projected onto the XZ plane and the closest point on the curve is found by sampling.
- The vertex height is interpolated using a sinusoidal function for smooth deformation:

```c
float normalizedDistance = glm::clamp(dBezier / radiusCascade, 0.0f, 1.0f);
float influence = 1.0f - sin((M_PI / 2.0f) - normalizedDistance * (M_PI / 2.0f));
y = glm::lerp(yb, originalHeight, influence);
```

## Lighting System
The scene includes multiple dynamic spherical lights:
- Each light has a random position, color, and radius.
- Lights orbit the center of the scene in the XZ plane.
- Lighting is implemented using deferred rendering with multiple passes:
  - Geometry Pass: stores position, normal, and color.
  - Lighting Pass: accumulates light contributions.
  - Composition Pass: combines buffers for final output.
