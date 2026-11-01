# Sample Input Datasets

This folder contains validated sample input models for testing the Unified Engineering Workbench.

---

## 1. `sample_cube_ascii.stl`

- **Filename:** `sample_cube_ascii.stl`
- **Format:** Standard ASCII STL (Stereolithography).
- **Origin / Type:** Synthetic benchmark geometry generated mathematically for unit and integration testing.
- **Geometry Description:** A 3D rectangular box (cube) centered at `(0.0, 0.0, 0.0)` spanning from `(-5.0, -5.0, -5.0)` to `(+5.0, +5.0, +5.0)`.
- **Triangle Count:** 12 facets (6 square faces $\times$ 2 triangles per face).
- **Physical Units:** **Unitless.** The STL specification does not embed physical units or scale factors. Until the user or downstream simulation configuration explicitly specifies a unit convention (e.g. millimeters, centimeters, or meters), all coordinate values must be interpreted strictly as abstract unitless Cartesian scalar lengths.
- **Bounding Box:**
  - $\text{Min} = [-5.0, -5.0, -5.0]$
  - $\text{Max} = [5.0, 5.0, 5.0]$
  - $\text{Size} = [10.0, 10.0, 10.0]$
  - $\text{Center} = [0.0, 0.0, 0.0]$
