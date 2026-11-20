# Statement of Ownership, Authorship, and Academic Integrity

**Project:** Unified Engineering Workbench  
**Assignment:** PASS Science Works R&D Internship 2026–2027  
**Candidate Name:** R&D Software Engineering Intern  
**Submission Date:** November 20, 2026  
**Repository State:** `main` branch (`Engineering_Workbench.bundle`)  

---

## 1. Declaration of Authorship & Originality

I hereby declare that the **Unified Engineering Workbench** codebase, simulation solvers, mathematical algorithms, user interface components, and technical documentation submitted under this repository are my own original work, developed specifically for the **PASS Science Works R&D Internship 2026–2027**.

Specifically:
1. **Architecture & Engine (Task A):** The decoupled client-server architecture, native C++17 REST backend (`workbench_backend.exe`), Winsock2 networking layer, and standalone Windows launcher were engineered from the ground up to satisfy zero-external-dependency constraints.
2. **CAD Discretization & Thermal Field Parsers (Task B):** The strict streaming ASCII STL parser with right-hand-rule facet normal validation and the 5-column ANSYS temperature field CSV parser were implemented directly in C++ without external parsing libraries. The interactive Three.js 3D CAD mesh and 3D point cloud viewers were custom-built in React.
3. **1D Thermal FEM Solver & ASME V&V 20 Study (Task C):** The linear two-node finite element solver, tridiagonal matrix assembly, Gaussian elimination linear solver, closed-form analytical benchmark equations, and quadratic $\mathcal{O}(h^2)$ grid refinement convergence studies were formulated, coded, and numerically verified independently.
4. **Multicore CPU Benchmark & Concurrency Harness (Task D):** The multithreaded benchmarking engine utilizing `std::thread`, dynamic lock-free atomic work dispatching, high-resolution steady clock instrumentation, and strict node-by-node numerical agreement checking ($\le 10^{-8}\,^\circ\text{C}$) was designed and verified from scratch.
5. **Embedded Hardware Emulation (Task E):** The simulated tri-device embedded hardware adapter architecture representing an STM32H743ZI ARM Cortex-M7 MCU, a Xilinx Artix-7 XC7A100T FPGA, and an FTDI FT2232H high-speed JTAG/SWD probe—including state machine handshaking, telemetry streams, and programmatic fault injection/recovery—is an original mock architecture designed for hardware-in-the-loop validation.
6. **Scalar Backpropagation Optimization Engine (Task F):** The native C++ scalar backpropagation neural engine, the calculus chain-rule analytical gradient derivations, the central finite-difference gradient checking harness ($\epsilon = 10^{-6}, \text{error} \le 1.13\times 10^{-10}$), and the simultaneous parameter update step were implemented and proven mathematically by the author.

---

## 2. Third-Party Libraries & Permissive Open-Source Attribution

All third-party code and open-source dependencies incorporated into the workbench are strictly limited to industry-standard permissive open-source libraries:
- **`backend/include/httplib.hpp`:** Custom in-house single-header C++17 HTTP server utilizing Windows Sockets 2 (`ws2_32`), distributed under the permissive MIT License.
- **Frontend Presentation Layer:** React 18 (MIT License), Three.js (MIT License), and Vite (MIT License), installed transparently via locked npm manifests (`package.json` and `package-lock.json`).

No proprietary, confidential, or copyleft (GPL) code from previous employers or academic institutions has been utilized.

---

## 3. Artificial Intelligence Assistance Transparency Disclosure

In strict compliance with academic and professional ethics standards:
- Generative AI tools (Antigravity / Gemini) were utilized as interactive development assistants for brainstorming, boilerplate scaffolding, syntax verification, and test case suggestions.
- All AI interactions have been systematically logged, dated, and documented in [`AI_USE_LOG.md`](./AI_USE_LOG.md) for full auditability.
- Every architectural decision, mathematical formulation, numerical algorithm, and test assertion was reviewed, compiled, and verified directly by the author on native Windows x64 hardware.
- No fabricated simulation results, synthetic screenshots, or falsified timestamps were generated. All demonstration evidence reflects the actual running workbench application.

---

## 4. Formal Sign-Off

I certify that the statements made above are true, complete, and accurate. I understand that any misrepresentation of authorship constitutes a violation of the PASS Science Works evaluation code of conduct.

**Candidate Signature:**  
*R&D Software Engineering Intern*  
Unified Engineering Workbench Development Team  
PASS Science Works R&D Internship 2026–2027  
Date: November 20, 2026
