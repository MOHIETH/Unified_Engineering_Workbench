# Sample Input Datasets

This folder contains validated sample input datasets for testing the Unified Engineering Workbench.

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

---

## 2. `sample_temperature.csv`

- **Filename:** `sample_temperature.csv`
- **Format:** Comma-Separated Values (CSV), ASCII text.
- **Origin / Type:** **Synthetic benchmark data.** Generated mathematically for testing the 3D temperature point-cloud parser, colormap scaling, and Three.js visualization. **This dataset is entirely synthetic and does NOT represent experimental or physical measurements.**
- **Header Specification:**
  ```csv
  node_id,x_m,y_m,z_m,temperature_C
  ```
  The header row is mandatory and must match exact column names, lowercase formatting, and order.

### Column Definitions and Physical Units

| Column | Data Type | Physical Unit | Description |
| :--- | :--- | :--- | :--- |
| `node_id` | Positive Integer | Unitless Index | Unique identifier for each spatial measurement point ($1, 2, \dots$). |
| `x_m` | Floating Point (Double) | Metres ($\text{m}$) | Cartesian X-coordinate in 3D space. |
| `y_m` | Floating Point (Double) | Metres ($\text{m}$) | Cartesian Y-coordinate in 3D space. |
| `z_m` | Floating Point (Double) | Metres ($\text{m}$) | Cartesian Z-coordinate in 3D space. |
| `temperature_C` | Floating Point (Double) | Degrees Celsius ($^\circ\text{C}$) | Local scalar temperature. |

### Validation Rules Enforced by C++ Backend

1. **Header Requirement:** Exactly 5 columns named `node_id,x_m,y_m,z_m,temperature_C` in exact order.
2. **Data Rows:** At least one valid data row is required.
3. **Node IDs:** Must be positive integers ($> 0$). Duplicate `node_id` entries across rows are rejected.
4. **Finite Values:** All coordinate values (`x_m`, `y_m`, `z_m`) and temperatures (`temperature_C`) must be finite real numbers. Special tokens (`NaN`, `inf`, `-inf`) and non-numeric characters are strictly rejected.
5. **Row Structure:** Every data row must contain exactly 5 comma-separated fields. Rows with missing or extra fields are rejected.
6. **Limits:**
   - Maximum upload file size: **10 MB** (`10,485,760` bytes).
   - Maximum dataset node count: **50,000 nodes**.

### Synthetic Generation Method

The sample dataset comprises **125 nodes** arranged on a regular $5 \times 5 \times 5$ Cartesian lattice spanning $x, y, z \in [0.0, 1.0]\text{ m}$ with spatial grid spacing $\Delta x = \Delta y = \Delta z = 0.25\text{ m}$.

The temperature profile simulates steady-state radial heat dissipation from a hot core at the cube center $(x_0, y_0, z_0) = (0.5, 0.5, 0.5)\text{ m}$:
$$T(x, y, z) = T_{\text{ambient}} + \Delta T \left(1 - \frac{(x - 0.5)^2 + (y - 0.5)^2 + (z - 0.5)^2}{R_{\text{max}}^2}\right)$$
where:
- $T_{\text{ambient}} = 20.0^\circ\text{C}$
- $\Delta T = 80.0^\circ\text{C}$ (Peak core temperature = $100.0^\circ\text{C}$)
- $R_{\text{max}}^2 = 0.5^2 + 0.5^2 + 0.5^2 = 0.75\text{ m}^2$

This results in a smooth, continuous thermal gradient from $20.0^\circ\text{C}$ at the extreme outer corners to $100.0^\circ\text{C}$ at the center.
