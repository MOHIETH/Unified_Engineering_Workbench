import React, { useState, useEffect } from 'react';
import { solveThermalFem } from '../services/api';

// Default benchmark values matching PASS Science Works Task C
const DEFAULT_PARAMS = {
  length: 1.0,           // m
  area: 0.0001,          // m^2 (1.0e-4)
  conductivity: 10.0,    // W/(m K)
  heat_generation: 10000.0, // W/m^3
  t_left: 100.0,         // °C
  t_right: 20.0,         // °C
  elements: 40,          // 10 | 20 | 40 | 80
};

export default function ThermalAnalysis() {
  const [params, setParams] = useState(DEFAULT_PARAMS);
  const [solutionData, setSolutionData] = useState(null);
  const [isLoading, setIsLoading] = useState(false);
  const [errorMessage, setErrorMessage] = useState('');
  const [successMessage, setSuccessMessage] = useState('');
  const [hoveredPoint, setHoveredPoint] = useState(null);

  // Auto-solve default configuration on initial mount
  useEffect(() => {
    handleSolve(DEFAULT_PARAMS);
  }, []);

  const handleInputChange = (field, value) => {
    setParams(prev => ({ ...prev, [field]: value }));
  };

  const handleSolve = async (runParams = params) => {
    setIsLoading(true);
    setErrorMessage('');
    setSuccessMessage('');

    // Pre-validate numeric values
    const p = {
      length: parseFloat(runParams.length),
      area: parseFloat(runParams.area),
      conductivity: parseFloat(runParams.conductivity),
      heat_generation: parseFloat(runParams.heat_generation),
      t_left: parseFloat(runParams.t_left),
      t_right: parseFloat(runParams.t_right),
      elements: parseInt(runParams.elements, 10),
    };

    if (isNaN(p.length) || p.length <= 0) {
      setErrorMessage('Length L must be a positive number.');
      setIsLoading(false);
      return;
    }
    if (isNaN(p.area) || p.area <= 0) {
      setErrorMessage('Cross-sectional area A must be a positive number.');
      setIsLoading(false);
      return;
    }
    if (isNaN(p.conductivity) || p.conductivity <= 0) {
      setErrorMessage('Thermal conductivity k must be a positive number.');
      setIsLoading(false);
      return;
    }
    if (isNaN(p.heat_generation) || p.heat_generation < 0) {
      setErrorMessage('Heat generation q must be a non-negative number.');
      setIsLoading(false);
      return;
    }
    if (isNaN(p.t_left) || isNaN(p.t_right)) {
      setErrorMessage('Boundary temperatures must be valid finite numbers.');
      setIsLoading(false);
      return;
    }

    const result = await solveThermalFem(p);

    if (result.ok && result.data && result.data.status === 'ok') {
      setSolutionData(result.data);
      const maxErr = result.data.selected_mesh?.max_absolute_error_C;
      setSuccessMessage(
        `FEM solution computed successfully by C++ engine (${p.elements} elements, ` +
        `Max error = ${maxErr !== undefined ? maxErr.toFixed(6) : 'N/A'} °C).`
      );
    } else {
      setErrorMessage(result.error || 'Failed to solve thermal FEM system.');
    }

    setIsLoading(false);
  };

  const handleResetDefaults = () => {
    setParams(DEFAULT_PARAMS);
    handleSolve(DEFAULT_PARAMS);
  };

  // Export computed results to CSV
  const handleExportCsv = () => {
    if (!solutionData || !solutionData.selected_mesh) return;

    const sol = solutionData.selected_mesh;
    const lines = [
      '# 1D Steady-State Thermal FEM Solution Export',
      `# Length_m: ${solutionData.parameters.length}, Area_m2: ${solutionData.parameters.area}, Conductivity_W_mK: ${solutionData.parameters.conductivity}`,
      `# HeatGeneration_W_m3: ${solutionData.parameters.heat_generation}, T_left_C: ${solutionData.parameters.t_left}, T_right_C: ${solutionData.parameters.t_right}`,
      `# Elements: ${sol.element_count}, Max_Absolute_Error_C: ${sol.max_absolute_error_C}`,
      '',
      '# NODAL TEMPERATURES',
      'node_index,x_m,t_fem_C',
    ];

    sol.nodes.forEach(n => {
      lines.push(`${n.index},${n.x_m.toFixed(6)},${n.t_fem_C.toFixed(6)}`);
    });

    lines.push('');
    lines.push('# ELEMENT MIDPOINT VERIFICATION');
    lines.push('element_index,x_mid_m,t_fem_C,t_analytical_C,absolute_error_C');

    sol.midpoints.forEach(m => {
      lines.push(
        `${m.element_index},${m.x_m.toFixed(6)},${m.t_fem_C.toFixed(6)},` +
        `${m.t_analytical_C.toFixed(6)},${m.absolute_error_C.toFixed(8)}`
      );
    });

    const blob = new Blob([lines.join('\n')], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.setAttribute('href', url);
    link.setAttribute('download', `thermal_fem_solution_Ne${sol.element_count}.csv`);
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
    URL.revokeObjectURL(url);
  };

  // Render SVG Temperature vs Position Profile Graph
  const renderProfileChart = () => {
    if (!solutionData || !solutionData.selected_mesh) return null;

    const nodes = solutionData.selected_mesh.nodes;
    const midpoints = solutionData.selected_mesh.midpoints;
    if (!nodes || nodes.length === 0) return null;

    const svgWidth = 620;
    const svgHeight = 320;
    const margin = { top: 30, right: 30, bottom: 45, left: 60 };
    const chartW = svgWidth - margin.left - margin.right;
    const chartH = svgHeight - margin.top - margin.bottom;

    // Determine coordinate and temperature ranges
    const minX = 0.0;
    const maxX = solutionData.parameters.length || 1.0;

    let minT = Math.min(...nodes.map(n => n.t_fem_C), ...midpoints.map(m => m.t_analytical_C));
    let maxT = Math.max(...nodes.map(n => n.t_fem_C), ...midpoints.map(m => m.t_analytical_C));
    const padT = Math.max((maxT - minT) * 0.1, 5.0);
    minT -= padT;
    maxT += padT;

    const scaleX = x => margin.left + ((x - minX) / (maxX - minX)) * chartW;
    const scaleY = t => margin.top + chartH - ((t - minT) / (maxT - minT)) * chartH;

    // Analytical curve points (sampled densely across rod)
    const analyticalPathPoints = [];
    const numSamples = 100;
    for (let i = 0; i <= numSamples; i++) {
      const x = (i / numSamples) * maxX;
      const t = solutionData.parameters.t_left -
                (solutionData.parameters.t_left - solutionData.parameters.t_right) * (x / maxX) +
                (solutionData.parameters.heat_generation / (2 * solutionData.parameters.conductivity)) * x * (maxX - x);
      analyticalPathPoints.push(`${scaleX(x).toFixed(1)},${scaleY(t).toFixed(1)}`);
    }
    const analyticalPathD = 'M ' + analyticalPathPoints.join(' L ');

    // FEM piecewise-linear curve points
    const femPathPoints = nodes.map(n => `${scaleX(n.x_m).toFixed(1)},${scaleY(n.t_fem_C).toFixed(1)}`);
    const femPathD = 'M ' + femPathPoints.join(' L ');

    // Y-axis ticks
    const numYTicks = 5;
    const yTicks = [];
    for (let i = 0; i <= numYTicks; i++) {
      const tVal = minT + (i / numYTicks) * (maxT - minT);
      yTicks.push(tVal);
    }

    // X-axis ticks
    const numXTicks = 5;
    const xTicks = [];
    for (let i = 0; i <= numXTicks; i++) {
      const xVal = minX + (i / numXTicks) * (maxX - minX);
      xTicks.push(xVal);
    }

    return (
      <svg
        viewBox={`0 0 ${svgWidth} ${svgHeight}`}
        style={{ width: '100%', height: 'auto', display: 'block', overflow: 'visible' }}
      >
        {/* Background Grid */}
        {yTicks.map((yVal, i) => (
          <line
            key={`y-grid-${i}`}
            x1={margin.left}
            y1={scaleY(yVal)}
            x2={margin.left + chartW}
            y2={scaleY(yVal)}
            stroke="#E5EAF2"
            strokeDasharray="3 3"
          />
        ))}

        {xTicks.map((xVal, i) => (
          <line
            key={`x-grid-${i}`}
            x1={scaleX(xVal)}
            y1={margin.top}
            x2={scaleX(xVal)}
            y2={margin.top + chartH}
            stroke="#E5EAF2"
            strokeDasharray="3 3"
          />
        ))}

        {/* Axes Lines */}
        <line
          x1={margin.left}
          y1={margin.top + chartH}
          x2={margin.left + chartW}
          y2={margin.top + chartH}
          stroke="#718096"
          strokeWidth="1.5"
        />
        <line
          x1={margin.left}
          y1={margin.top}
          x2={margin.left}
          y2={margin.top + chartH}
          stroke="#718096"
          strokeWidth="1.5"
        />

        {/* Y-Axis Labels */}
        {yTicks.map((yVal, i) => (
          <text
            key={`y-lbl-${i}`}
            x={margin.left - 8}
            y={scaleY(yVal) + 4}
            textAnchor="end"
            fontSize="11"
            fill="#718096"
            fontFamily="sans-serif"
          >
            {yVal.toFixed(0)}
          </text>
        ))}

        {/* X-Axis Labels */}
        {xTicks.map((xVal, i) => (
          <text
            key={`x-lbl-${i}`}
            x={scaleX(xVal)}
            y={margin.top + chartH + 18}
            textAnchor="middle"
            fontSize="11"
            fill="#718096"
            fontFamily="sans-serif"
          >
            {xVal.toFixed(2)}
          </text>
        ))}

        {/* Axis Titles */}
        <text
          x={margin.left + chartW / 2}
          y={margin.top + chartH + 36}
          textAnchor="middle"
          fontSize="12"
          fontWeight="600"
          fill="#202B45"
          fontFamily="sans-serif"
        >
          Rod Axial Position x (m)
        </text>
        <text
          transform={`rotate(-90 ${margin.left - 42} ${margin.top + chartH / 2})`}
          x={margin.left - 42}
          y={margin.top + chartH / 2}
          textAnchor="middle"
          fontSize="12"
          fontWeight="600"
          fill="#202B45"
          fontFamily="sans-serif"
        >
          Temperature T (°C)
        </text>

        {/* Analytical Solution Curve (Smooth Line) */}
        <path
          d={analyticalPathD}
          fill="none"
          stroke="#528BFF"
          strokeWidth="2.5"
        />

        {/* FEM Piecewise-Linear Solution Curve */}
        <path
          d={femPathD}
          fill="none"
          stroke="#16A36A"
          strokeWidth="2"
          strokeDasharray="4 3"
        />

        {/* FEM Nodes (Dots) */}
        {nodes.map(n => (
          <circle
            key={`node-${n.index}`}
            cx={scaleX(n.x_m)}
            cy={scaleY(n.t_fem_C)}
            r={nodes.length > 45 ? 2.5 : 4}
            fill="#16A36A"
            stroke="#FFFFFF"
            strokeWidth="1.5"
            style={{ cursor: 'pointer' }}
            onMouseEnter={() => setHoveredPoint({ x: n.x_m, t_fem: n.t_fem_C, type: 'node', index: n.index })}
            onMouseLeave={() => setHoveredPoint(null)}
          />
        ))}

        {/* Tooltip */}
        {hoveredPoint && (
          <g transform={`translate(${scaleX(hoveredPoint.x)}, ${scaleY(hoveredPoint.t_fem) - 12})`}>
            <rect
              x="-65"
              y="-30"
              width="130"
              height="28"
              rx="4"
              fill="#202B45"
              fillOpacity="0.92"
            />
            <text
              x="0"
              y="-12"
              textAnchor="middle"
              fill="#FFFFFF"
              fontSize="10.5"
              fontWeight="600"
              fontFamily="sans-serif"
            >
              x: {hoveredPoint.x.toFixed(3)} m | T: {hoveredPoint.t_fem.toFixed(2)} °C
            </text>
          </g>
        )}
      </svg>
    );
  };

  // Render SVG Convergence Chart
  const renderConvergenceChart = () => {
    if (!solutionData || !solutionData.convergence || solutionData.convergence.length === 0) return null;

    const data = solutionData.convergence;
    const svgWidth = 480;
    const svgHeight = 240;
    const margin = { top: 25, right: 30, bottom: 40, left: 65 };
    const chartW = svgWidth - margin.left - margin.right;
    const chartH = svgHeight - margin.top - margin.bottom;

    // Use logarithmic scale for error representation
    const minErr = 0.01;
    const maxErr = 2.0;

    const scaleLogY = val => {
      const clamped = Math.max(minErr, Math.min(maxErr, val));
      const logMin = Math.log10(minErr);
      const logMax = Math.log10(maxErr);
      const frac = (Math.log10(clamped) - logMin) / (logMax - logMin);
      return margin.top + chartH - frac * chartH;
    };

    const scaleXIdx = idx => margin.left + (idx / (data.length - 1)) * chartW;

    const linePoints = data.map((d, i) => `${scaleXIdx(i).toFixed(1)},${scaleLogY(d.max_error_C).toFixed(1)}`);
    const lineD = 'M ' + linePoints.join(' L ');

    const yValues = [0.01, 0.05, 0.1, 0.5, 1.0, 2.0];

    return (
      <svg
        viewBox={`0 0 ${svgWidth} ${svgHeight}`}
        style={{ width: '100%', height: 'auto', display: 'block', overflow: 'visible' }}
      >
        {/* Y Grid */}
        {yValues.map((v, i) => (
          <line
            key={`c-grid-${i}`}
            x1={margin.left}
            y1={scaleLogY(v)}
            x2={margin.left + chartW}
            y2={scaleLogY(v)}
            stroke="#E5EAF2"
            strokeDasharray="3 3"
          />
        ))}

        {/* Axes */}
        <line
          x1={margin.left}
          y1={margin.top + chartH}
          x2={margin.left + chartW}
          y2={margin.top + chartH}
          stroke="#718096"
          strokeWidth="1.5"
        />
        <line
          x1={margin.left}
          y1={margin.top}
          x2={margin.left}
          y2={margin.top + chartH}
          stroke="#718096"
          strokeWidth="1.5"
        />

        {/* Y Labels */}
        {yValues.map((v, i) => (
          <text
            key={`c-y-${i}`}
            x={margin.left - 8}
            y={scaleLogY(v) + 3}
            textAnchor="end"
            fontSize="10"
            fill="#718096"
            fontFamily="sans-serif"
          >
            {v < 0.1 ? v.toFixed(2) : v.toFixed(1)}
          </text>
        ))}

        {/* X Labels */}
        {data.map((d, i) => (
          <text
            key={`c-x-${i}`}
            x={scaleXIdx(i)}
            y={margin.top + chartH + 16}
            textAnchor="middle"
            fontSize="10.5"
            fontWeight={params.elements === d.elements ? '700' : '500'}
            fill={params.elements === d.elements ? '#528BFF' : '#718096'}
            fontFamily="sans-serif"
          >
            {d.elements} elem
          </text>
        ))}

        {/* Titles */}
        <text
          x={margin.left + chartW / 2}
          y={margin.top + chartH + 34}
          textAnchor="middle"
          fontSize="11"
          fontWeight="600"
          fill="#202B45"
          fontFamily="sans-serif"
        >
          Mesh Resolution (Elements)
        </text>
        <text
          transform={`rotate(-90 ${margin.left - 48} ${margin.top + chartH / 2})`}
          x={margin.left - 48}
          y={margin.top + chartH / 2}
          textAnchor="middle"
          fontSize="11"
          fontWeight="600"
          fill="#202B45"
          fontFamily="sans-serif"
        >
          Max Absolute Error (°C)
        </text>

        {/* Convergence Curve */}
        <path
          d={lineD}
          fill="none"
          stroke="#528BFF"
          strokeWidth="2.5"
        />

        {/* Data Points */}
        {data.map((d, i) => (
          <circle
            key={`c-dot-${i}`}
            cx={scaleXIdx(i)}
            cy={scaleLogY(d.max_error_C)}
            r={params.elements === d.elements ? 6 : 4.5}
            fill={params.elements === d.elements ? '#528BFF' : '#FFFFFF'}
            stroke="#528BFF"
            strokeWidth="2.5"
          />
        ))}
      </svg>
    );
  };

  return (
    <div style={{ display: 'flex', flexDirection: 'column', gap: '1.25rem' }}>
      
      {/* ── Page Header / Problem Definition Card ───────────────── */}
      <div style={{
        backgroundColor: 'var(--bg-app)',
        border: '1px solid var(--border-color)',
        borderRadius: '8px',
        padding: '1rem 1.25rem',
        display: 'flex',
        flexDirection: 'column',
        gap: '0.4rem',
      }}>
        <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', flexWrap: 'wrap', gap: '0.5rem' }}>
          <h3 style={{ fontSize: '1.05rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
            1D Steady-State Thermal Finite Element Solver (Task C)
          </h3>
          <span className="app-version" style={{ backgroundColor: 'var(--bg-light-blue)', color: 'var(--color-primary)' }}>
            Linear Two-Node Elements · O(h²) Convergence
          </span>
        </div>
        <p style={{ fontSize: '0.825rem', color: 'var(--text-secondary)', margin: 0, lineHeight: 1.5 }}>
          Solves the steady-state heat conduction equation <code>-d/dx (k A dT/dx) = q A</code> in a 1D uniform rod 
          with internal heat generation. All numerical matrix assemblies and linear solvers execute in the C++17 backend.
        </p>
      </div>

      {/* ── Parameter Controls Form Card ────────────────────────── */}
      <div className="card" style={{ padding: '1.25rem' }}>
        <h4 style={{ fontSize: '0.9rem', fontWeight: 700, marginBottom: '0.85rem', color: 'var(--text-heading)' }}>
          Physical & Discretization Parameters
        </h4>

        <div style={{
          display: 'grid',
          gridTemplateColumns: 'repeat(auto-fit, minmax(170px, 1fr))',
          gap: '0.85rem',
          marginBottom: '1rem',
        }}>
          {/* Length */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.25rem' }}>
              Rod Length L (m)
            </label>
            <input
              type="number"
              step="0.1"
              value={params.length}
              onChange={e => handleInputChange('length', e.target.value)}
              style={{
                width: '100%',
                padding: '0.4rem 0.6rem',
                borderRadius: '6px',
                border: '1px solid var(--border-color)',
                fontSize: '0.875rem',
                color: 'var(--text-heading)',
                backgroundColor: '#FFFFFF',
              }}
            />
          </div>

          {/* Area */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.25rem' }}>
              Cross-Section A (m²)
            </label>
            <input
              type="number"
              step="0.00001"
              value={params.area}
              onChange={e => handleInputChange('area', e.target.value)}
              style={{
                width: '100%',
                padding: '0.4rem 0.6rem',
                borderRadius: '6px',
                border: '1px solid var(--border-color)',
                fontSize: '0.875rem',
                color: 'var(--text-heading)',
                backgroundColor: '#FFFFFF',
              }}
            />
          </div>

          {/* Thermal Conductivity */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.25rem' }}>
              Conductivity k (W/m·K)
            </label>
            <input
              type="number"
              step="1.0"
              value={params.conductivity}
              onChange={e => handleInputChange('conductivity', e.target.value)}
              style={{
                width: '100%',
                padding: '0.4rem 0.6rem',
                borderRadius: '6px',
                border: '1px solid var(--border-color)',
                fontSize: '0.875rem',
                color: 'var(--text-heading)',
                backgroundColor: '#FFFFFF',
              }}
            />
          </div>

          {/* Heat Generation */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.25rem' }}>
              Generation q (W/m³)
            </label>
            <input
              type="number"
              step="500"
              value={params.heat_generation}
              onChange={e => handleInputChange('heat_generation', e.target.value)}
              style={{
                width: '100%',
                padding: '0.4rem 0.6rem',
                borderRadius: '6px',
                border: '1px solid var(--border-color)',
                fontSize: '0.875rem',
                color: 'var(--text-heading)',
                backgroundColor: '#FFFFFF',
              }}
            />
          </div>

          {/* Left BC */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.25rem' }}>
              Left BC T(0) (°C)
            </label>
            <input
              type="number"
              step="5.0"
              value={params.t_left}
              onChange={e => handleInputChange('t_left', e.target.value)}
              style={{
                width: '100%',
                padding: '0.4rem 0.6rem',
                borderRadius: '6px',
                border: '1px solid var(--border-color)',
                fontSize: '0.875rem',
                color: 'var(--text-heading)',
                backgroundColor: '#FFFFFF',
              }}
            />
          </div>

          {/* Right BC */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.25rem' }}>
              Right BC T(L) (°C)
            </label>
            <input
              type="number"
              step="5.0"
              value={params.t_right}
              onChange={e => handleInputChange('t_right', e.target.value)}
              style={{
                width: '100%',
                padding: '0.4rem 0.6rem',
                borderRadius: '6px',
                border: '1px solid var(--border-color)',
                fontSize: '0.875rem',
                color: 'var(--text-heading)',
                backgroundColor: '#FFFFFF',
              }}
            />
          </div>
        </div>

        {/* Mesh Selection and Action Buttons */}
        <div style={{
          display: 'flex',
          justifyContent: 'space-between',
          alignItems: 'center',
          flexWrap: 'wrap',
          gap: '0.75rem',
          paddingTop: '0.75rem',
          borderTop: '1px solid var(--border-color)',
        }}>
          <div style={{ display: 'flex', alignItems: 'center', gap: '0.5rem', flexWrap: 'wrap' }}>
            <span style={{ fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-secondary)' }}>
              Mesh Resolution:
            </span>
            {[10, 20, 40, 80].map(ne => (
              <button
                key={`mesh-btn-${ne}`}
                className={params.elements === ne ? 'btn-primary' : 'btn-secondary'}
                style={{ padding: '0.3rem 0.65rem', fontSize: '0.8rem' }}
                onClick={() => {
                  handleInputChange('elements', ne);
                  handleSolve({ ...params, elements: ne });
                }}
              >
                {ne} Elements
              </button>
            ))}
          </div>

          <div style={{ display: 'flex', alignItems: 'center', gap: '0.5rem' }}>
            <button
              className="btn-secondary"
              onClick={handleResetDefaults}
              disabled={isLoading}
            >
              Reset Benchmark
            </button>
            <button
              className="btn-primary"
              onClick={() => handleSolve()}
              disabled={isLoading}
            >
              {isLoading ? 'Solving in C++...' : '⚡ Solve Thermal FEM'}
            </button>
          </div>
        </div>
      </div>

      {/* ── Status Alerts ───────────────────────────────────────── */}
      {isLoading && (
        <div className="alert alert-info">
          Sending parameters to C++ backend and assembling finite element matrices...
        </div>
      )}

      {errorMessage && (
        <div className="alert alert-error">
          <strong>Validation / Solver Error:</strong> {errorMessage}
        </div>
      )}

      {successMessage && (
        <div className="alert alert-info" style={{ borderColor: 'rgba(22, 163, 106, 0.35)', backgroundColor: 'rgba(22, 163, 106, 0.08)', color: 'var(--color-success)' }}>
          <strong>Solver Status:</strong> {successMessage}
        </div>
      )}

      {/* ── Solution Charts Section ─────────────────────────────── */}
      {solutionData && solutionData.selected_mesh && (
        <div style={{ display: 'grid', gridTemplateColumns: 'repeat(auto-fit, minmax(360px, 1fr))', gap: '1rem' }}>
          
          {/* Temperature Profile Graph Card */}
          <div className="card">
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.75rem' }}>
              <div>
                <h4 style={{ fontSize: '0.925rem', fontWeight: 700, margin: 0, color: 'var(--text-heading)' }}>
                  Temperature Profile T(x)
                </h4>
                <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
                  Active Mesh: {solutionData.selected_mesh.element_count} Linear Elements ({solutionData.selected_mesh.node_count} Nodes)
                </span>
              </div>
              <div style={{ display: 'flex', gap: '0.8rem', fontSize: '0.75rem' }}>
                <span style={{ display: 'inline-flex', alignItems: 'center', gap: '0.3rem', color: '#528BFF', fontWeight: 600 }}>
                  <span style={{ width: '12px', height: '3px', backgroundColor: '#528BFF', display: 'inline-block' }} /> Analytical
                </span>
                <span style={{ display: 'inline-flex', alignItems: 'center', gap: '0.3rem', color: '#16A36A', fontWeight: 600 }}>
                  <span style={{ width: '8px', height: '8px', borderRadius: '50%', backgroundColor: '#16A36A', display: 'inline-block' }} /> FEM Nodes
                </span>
              </div>
            </div>

            {renderProfileChart()}
          </div>

          {/* Convergence Study Card */}
          <div className="card">
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.75rem' }}>
              <div>
                <h4 style={{ fontSize: '0.925rem', fontWeight: 700, margin: 0, color: 'var(--text-heading)' }}>
                  Mesh Convergence Study (10 to 80 Elements)
                </h4>
                <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
                  Maximum Absolute Error at Element Midpoints
                </span>
              </div>
              <span className="app-version" style={{ backgroundColor: 'var(--bg-light-blue)', color: 'var(--color-primary)' }}>
                Order p ≈ 2.00
              </span>
            </div>

            {renderConvergenceChart()}
          </div>
        </div>
      )}

      {/* ── Convergence Results Table & Export Card ─────────────── */}
      {solutionData && solutionData.convergence && (
        <div className="card">
          <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.75rem', flexWrap: 'wrap', gap: '0.5rem' }}>
            <div>
              <h4 style={{ fontSize: '0.925rem', fontWeight: 700, margin: 0, color: 'var(--text-heading)' }}>
                Grid Refinement Verification & Error Analysis
              </h4>
              <p style={{ fontSize: '0.78rem', color: 'var(--text-secondary)', margin: '0.15rem 0 0' }}>
                Theoretical midpoint error for linear elements with uniform generation is <code>q / (8k) * h² = 125 * h²</code>.
              </p>
            </div>

            <button
              className="btn-secondary"
              onClick={handleExportCsv}
              style={{ display: 'inline-flex', alignItems: 'center', gap: '0.35rem', fontSize: '0.8rem' }}
            >
              📥 Export Solution to CSV
            </button>
          </div>

          <div style={{ overflowX: 'auto' }}>
            <table style={{ width: '100%', borderCollapse: 'collapse', fontSize: '0.825rem', textAlign: 'left' }}>
              <thead>
                <tr style={{ backgroundColor: 'var(--bg-app)', borderBottom: '1px solid var(--border-color)', color: 'var(--text-secondary)' }}>
                  <th style={{ padding: '0.6rem 0.8rem' }}>Mesh (Elements)</th>
                  <th style={{ padding: '0.6rem 0.8rem' }}>Node Count</th>
                  <th style={{ padding: '0.6rem 0.8rem' }}>Element Length h (m)</th>
                  <th style={{ padding: '0.6rem 0.8rem' }}>Max Midpoint Error (°C)</th>
                  <th style={{ padding: '0.6rem 0.8rem' }}>Error Ratio (Eₖ₋₁ / Eₖ)</th>
                  <th style={{ padding: '0.6rem 0.8rem' }}>Observed Order (p)</th>
                  <th style={{ padding: '0.6rem 0.8rem' }}>Theoretical Error (°C)</th>
                </tr>
              </thead>
              <tbody>
                {solutionData.convergence.map((row, idx) => {
                  const isSelected = params.elements === row.elements;
                  const theoreticalErr = (solutionData.parameters.heat_generation / (8 * solutionData.parameters.conductivity)) * Math.pow(row.h_m, 2);
                  const prevRow = idx > 0 ? solutionData.convergence[idx - 1] : null;
                  const ratio = prevRow ? (prevRow.max_error_C / row.max_error_C).toFixed(3) : '—';

                  return (
                    <tr
                      key={`conv-row-${row.elements}`}
                      style={{
                        backgroundColor: isSelected ? 'var(--bg-light-blue)' : 'transparent',
                        borderBottom: '1px solid var(--border-color)',
                        fontWeight: isSelected ? '600' : 'normal',
                      }}
                    >
                      <td style={{ padding: '0.55rem 0.8rem', color: isSelected ? 'var(--color-primary)' : 'inherit' }}>
                        {row.elements} Elements {isSelected && '★ (Active)'}
                      </td>
                      <td style={{ padding: '0.55rem 0.8rem' }}>{row.nodes}</td>
                      <td style={{ padding: '0.55rem 0.8rem' }}>{row.h_m.toFixed(4)}</td>
                      <td style={{ padding: '0.55rem 0.8rem', fontFamily: 'Consolas, monospace' }}>
                        {row.max_error_C.toFixed(8)}
                      </td>
                      <td style={{ padding: '0.55rem 0.8rem' }}>{ratio}</td>
                      <td style={{ padding: '0.55rem 0.8rem' }}>
                        {row.has_rate ? row.convergence_rate.toFixed(3) : '—'}
                      </td>
                      <td style={{ padding: '0.55rem 0.8rem', fontFamily: 'Consolas, monospace', color: 'var(--text-secondary)' }}>
                        {theoreticalErr.toFixed(8)}
                      </td>
                    </tr>
                  );
                })}
              </tbody>
            </table>
          </div>
        </div>
      )}

      {/* ── Mathematical Theory & Assumptions Card ──────────────── */}
      <div className="card" style={{ backgroundColor: 'var(--bg-app)', borderStyle: 'dashed' }}>
        <h4 style={{ fontSize: '0.875rem', fontWeight: 700, marginBottom: '0.4rem', color: 'var(--text-heading)' }}>
          Mathematical Model & Numerical Formulation
        </h4>
        <div style={{ fontSize: '0.8rem', color: 'var(--text-secondary)', lineHeight: 1.6 }}>
          <p style={{ margin: '0 0 0.35rem 0' }}>
            <strong>Governing Equation:</strong> <code>-d/dx (k · A · dT/dx) = q · A</code>. For constant conductivity <code>k = 10 W/(m·K)</code> and area <code>A = 10⁻⁴ m²</code>, 
            this simplifies to the 1D Poisson equation <code>d²T/dx² = -q/k</code> with <code>q = 10000 W/m³</code>.
          </p>
          <p style={{ margin: '0 0 0.35rem 0' }}>
            <strong>Boundary Conditions:</strong> Perfectly prescribed Dirichlet temperatures at both rod ends: <code>T(0) = 100.0 °C</code> and <code>T(L) = 20.0 °C</code>.
          </p>
          <p style={{ margin: '0 0 0.35rem 0' }}>
            <strong>Exact Analytical Solution:</strong> <code>T(x) = 100 - 80·(x/L) + [q / (2·k)] · x · (L - x)</code>. Peak temperature occurs inside the rod at <code>x = 0.42 m</code> with <code>T_max = 188.2 °C</code> due to internal generation.
          </p>
          <p style={{ margin: 0 }}>
            <strong>Convergence Behavior:</strong> Because linear shape functions exact-match the linear conduction term, nodal values are superconvergent. The element midpoint error is strictly <code>ΔT = [q / (8·k)] · h² = 125 · h²</code>, exhibiting quadratic <code>O(h²)</code> reduction when the mesh resolution doubles.
          </p>
        </div>
      </div>

    </div>
  );
}
