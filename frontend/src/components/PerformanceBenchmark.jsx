import React, { useState, useEffect } from 'react';
import { runParallelBenchmark } from '../services/api';

const DEFAULT_CONFIG = {
  cases: 100,
  elements: 40,
  repetitions: 5,
  warmup_runs: 1,
  seed: 42,
  worker_counts: [1, 2, 4],
};

export default function PerformanceBenchmark() {
  const [config, setConfig] = useState(DEFAULT_CONFIG);
  const [benchmarkResult, setBenchmarkResult] = useState(null);
  const [isRunning, setIsRunning] = useState(false);
  const [errorMessage, setErrorMessage] = useState('');
  const [successMessage, setSuccessMessage] = useState('');
  const [activeTab, setActiveTab] = useState('speedup'); // 'speedup' | 'runtime' | 'efficiency' | 'table' | 'cases'

  // Execute benchmark on mount to populate initial live data
  useEffect(() => {
    handleRunBenchmark(DEFAULT_CONFIG);
  }, []);

  const handleConfigChange = (field, value) => {
    setConfig(prev => ({ ...prev, [field]: value }));
  };

  const handleToggleWorker = (worker) => {
    setConfig(prev => {
      const exists = prev.worker_counts.includes(worker);
      let nextCounts = exists
        ? prev.worker_counts.filter(w => w !== worker)
        : [...prev.worker_counts, worker].sort((a, b) => a - b);
      if (nextCounts.length === 0) nextCounts = [1];
      return { ...prev, worker_counts: nextCounts };
    });
  };

  const handleRunBenchmark = async (cfgToRun = config) => {
    setIsRunning(true);
    setErrorMessage('');
    setSuccessMessage('');

    const parsedConfig = {
      cases: parseInt(cfgToRun.cases, 10),
      elements: parseInt(cfgToRun.elements, 10),
      repetitions: parseInt(cfgToRun.repetitions, 10),
      warmup_runs: parseInt(cfgToRun.warmup_runs, 10),
      seed: parseInt(cfgToRun.seed, 10),
      worker_counts: cfgToRun.worker_counts.map(w => parseInt(w, 10)),
    };

    if (isNaN(parsedConfig.cases) || parsedConfig.cases < 1 || parsedConfig.cases > 2000) {
      setErrorMessage('Case count must be between 1 and 2,000.');
      setIsRunning(false);
      return;
    }
    if (isNaN(parsedConfig.elements) || parsedConfig.elements < 5 || parsedConfig.elements > 500) {
      setErrorMessage('Mesh elements must be between 5 and 500.');
      setIsRunning(false);
      return;
    }
    if (isNaN(parsedConfig.repetitions) || parsedConfig.repetitions < 1 || parsedConfig.repetitions > 20) {
      setErrorMessage('Repetitions must be between 1 and 20.');
      setIsRunning(false);
      return;
    }

    const response = await runParallelBenchmark(parsedConfig);

    if (response.ok && response.data && response.data.status === 'ok') {
      setBenchmarkResult(response.data);
      const serialMed = response.data.serial_timing?.median_time_ms;
      const bestPar = response.data.parallel_timings?.reduce(
        (best, curr) => (curr.speedup > best.speedup ? curr : best),
        response.data.parallel_timings[0] || {}
      );

      setSuccessMessage(
        `Benchmark completed: ${parsedConfig.cases} cases (${parsedConfig.elements} elements) evaluated ` +
        `across ${parsedConfig.repetitions} timed runs. Peak speedup: ${bestPar?.speedup?.toFixed(2) ?? '1.00'}x ` +
        `(${bestPar?.worker_count ?? 1} workers).`
      );
    } else {
      setErrorMessage(response.error || 'Failed to execute CPU benchmark.');
    }

    setIsRunning(false);
  };

  const handleResetDefaults = () => {
    setConfig(DEFAULT_CONFIG);
    handleRunBenchmark(DEFAULT_CONFIG);
  };

  // Export benchmark raw timings & statistics as CSV
  const handleExportCsv = () => {
    if (!benchmarkResult) return;

    const lines = [
      '# Unified Engineering Workbench - Multicore Benchmark Export',
      `# System: ${benchmarkResult.system_info?.os || 'Unknown'} | Compiler: ${benchmarkResult.system_info?.compiler || 'Unknown'}`,
      `# Hardware Concurrency: ${benchmarkResult.system_info?.hardware_concurrency || 1} threads`,
      `# Cases: ${benchmarkResult.config?.cases} | Mesh Elements: ${benchmarkResult.config?.elements} | Repetitions: ${benchmarkResult.config?.repetitions}`,
      'mode,workers,repetition,time_ms,median_ms,min_ms,max_ms,speedup,efficiency',
    ];

    // Serial runs
    const ser = benchmarkResult.serial_timing;
    if (ser) {
      const med = ser.median_time_ms ?? ser.median_ms ?? 0;
      const min = ser.min_time_ms ?? ser.min_ms ?? 0;
      const max = ser.max_time_ms ?? ser.max_ms ?? 0;
      ser.raw_times_ms.forEach((t, idx) => {
        lines.push(`Serial,1,${idx + 1},${t.toFixed(4)},${med.toFixed(4)},${min.toFixed(4)},${max.toFixed(4)},1.0000,1.0000`);
      });
    }

    // Parallel runs
    (benchmarkResult.parallel_timings || []).forEach(pt => {
      const med = pt.median_time_ms ?? pt.median_ms ?? 0;
      const min = pt.min_time_ms ?? pt.min_ms ?? 0;
      const max = pt.max_time_ms ?? pt.max_ms ?? 0;
      pt.raw_times_ms.forEach((t, idx) => {
        lines.push(`Parallel,${pt.worker_count},${idx + 1},${t.toFixed(4)},${med.toFixed(4)},${min.toFixed(4)},${max.toFixed(4)},${pt.speedup.toFixed(4)},${pt.efficiency.toFixed(4)}`);
      });
    });

    const blob = new Blob([lines.join('\n')], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `multicore_benchmark_${benchmarkResult.config?.cases}cases_${Date.now()}.csv`;
    a.click();
    URL.revokeObjectURL(url);
  };

  // Extract metrics for dashboard
  const serialTime = benchmarkResult?.serial_timing?.median_time_ms ?? benchmarkResult?.serial_timing?.median_ms ?? 0;
  const parallelTimings = benchmarkResult?.parallel_timings || [];
  const bestParallel = parallelTimings.reduce(
    (best, curr) => (curr.speedup > (best?.speedup || 0) ? curr : best),
    parallelTimings[0] || null
  );

  const hwThreads = benchmarkResult?.system_info?.hardware_concurrency || 8;
  const availableWorkers = [1, 2, 4, 8, 16].filter(w => w <= Math.max(hwThreads, 4));

  // Chart rendering helpers
  const maxTime = Math.max(
    serialTime,
    ...parallelTimings.map(p => (p.max_time_ms ?? p.max_ms ?? p.median_time_ms ?? p.median_ms ?? 0)),
    1
  );

  const maxWorkersInResult = Math.max(
    ...parallelTimings.map(p => p.worker_count),
    4
  );

  return (
    <div className="performance-benchmark">
      {/* ── Section Header ─────────────────────────────────────────── */}
      <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'flex-start', flexWrap: 'wrap', gap: '1rem', marginBottom: '1.25rem' }}>
        <div>
          <h3 style={{ fontSize: '1.25rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
            Multicore CPU Parallel Benchmark
          </h3>
          <p style={{ fontSize: '0.875rem', color: 'var(--text-secondary)', margin: '0.25rem 0 0' }}>
            Empirical benchmarking comparing serial execution against multi-threaded C++17 solver pools with strict numerical verification.
          </p>
        </div>

        {/* System Hardware Badge */}
        {benchmarkResult?.system_info && (
          <div style={{
            display: 'flex',
            alignItems: 'center',
            gap: '0.75rem',
            background: 'var(--bg-light-blue)',
            padding: '0.4rem 0.85rem',
            borderRadius: '6px',
            border: '1px solid #D2E3FC',
            fontSize: '0.8rem',
            color: 'var(--text-heading)',
          }}>
            <span>🖥 <strong>{benchmarkResult.system_info.hardware_concurrency} CPU Cores</strong></span>
            <span>•</span>
            <span>{benchmarkResult.system_info.compiler}</span>
            <span>•</span>
            <span>{benchmarkResult.system_info.os}</span>
          </div>
        )}
      </div>

      {/* ── Alerts & Status Messages ──────────────────────────────── */}
      {errorMessage && (
        <div className="alert alert-error" style={{ marginBottom: '1rem' }}>
          <strong>Benchmark Error:</strong> {errorMessage}
        </div>
      )}
      {successMessage && (
        <div className="alert alert-success" style={{ marginBottom: '1rem' }}>
          <strong>Success:</strong> {successMessage}
        </div>
      )}

      {/* ── Configuration Form Card ───────────────────────────────── */}
      <div style={{
        background: 'var(--bg-surface)',
        border: '1px solid var(--border-color)',
        borderRadius: '8px',
        padding: '1.25rem',
        marginBottom: '1.25rem',
        boxShadow: 'var(--shadow-sm)',
      }}>
        <h4 style={{ fontSize: '0.9rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.85rem' }}>
          Benchmark Parameters
        </h4>

        <div style={{
          display: 'grid',
          gridTemplateColumns: 'repeat(auto-fit, minmax(160px, 1fr))',
          gap: '1rem',
          marginBottom: '1.25rem',
        }}>
          {/* Simulation Cases */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.3rem' }}>
              Simulation Cases:
            </label>
            <input
              type="number"
              min="10"
              max="2000"
              step="10"
              value={config.cases}
              onChange={(e) => handleConfigChange('cases', e.target.value)}
              style={{
                width: '100%',
                padding: '0.45rem 0.6rem',
                border: '1px solid var(--border-color)',
                borderRadius: '5px',
                fontSize: '0.85rem',
              }}
            />
          </div>

          {/* Mesh Elements */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.3rem' }}>
              Mesh Elements per Case:
            </label>
            <select
              value={config.elements}
              onChange={(e) => handleConfigChange('elements', parseInt(e.target.value, 10))}
              style={{
                width: '100%',
                padding: '0.45rem 0.6rem',
                border: '1px solid var(--border-color)',
                borderRadius: '5px',
                fontSize: '0.85rem',
                background: '#FFFFFF',
              }}
            >
              <option value="10">10 elements</option>
              <option value="20">20 elements</option>
              <option value="40">40 elements (Standard)</option>
              <option value="80">80 elements (Fine)</option>
              <option value="160">160 elements (Ultra Fine)</option>
            </select>
          </div>

          {/* Timed Repetitions */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.3rem' }}>
              Timed Repetitions (Median):
            </label>
            <input
              type="number"
              min="1"
              max="20"
              value={config.repetitions}
              onChange={(e) => handleConfigChange('repetitions', e.target.value)}
              style={{
                width: '100%',
                padding: '0.45rem 0.6rem',
                border: '1px solid var(--border-color)',
                borderRadius: '5px',
                fontSize: '0.85rem',
              }}
            />
          </div>

          {/* Warm-up Runs */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.3rem' }}>
              Warm-up Runs (Cache Prep):
            </label>
            <input
              type="number"
              min="0"
              max="5"
              value={config.warmup_runs}
              onChange={(e) => handleConfigChange('warmup_runs', e.target.value)}
              style={{
                width: '100%',
                padding: '0.45rem 0.6rem',
                border: '1px solid var(--border-color)',
                borderRadius: '5px',
                fontSize: '0.85rem',
              }}
            />
          </div>

          {/* Seed */}
          <div>
            <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.3rem' }}>
              RNG Seed:
            </label>
            <input
              type="number"
              min="1"
              value={config.seed}
              onChange={(e) => handleConfigChange('seed', e.target.value)}
              style={{
                width: '100%',
                padding: '0.45rem 0.6rem',
                border: '1px solid var(--border-color)',
                borderRadius: '5px',
                fontSize: '0.85rem',
              }}
            />
          </div>
        </div>

        {/* Worker Threads Selector */}
        <div style={{ marginBottom: '1.25rem' }}>
          <label style={{ display: 'block', fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)', marginBottom: '0.4rem' }}>
            Worker Counts to Test:
          </label>
          <div style={{ display: 'flex', gap: '0.5rem', flexWrap: 'wrap' }}>
            {availableWorkers.map((w) => {
              const isSelected = config.worker_counts.includes(w);
              return (
                <button
                  key={w}
                  type="button"
                  onClick={() => handleToggleWorker(w)}
                  style={{
                    padding: '0.35rem 0.75rem',
                    borderRadius: '20px',
                    fontSize: '0.8rem',
                    fontWeight: 600,
                    cursor: 'pointer',
                    border: isSelected ? '1px solid var(--color-primary)' : '1px solid var(--border-color)',
                    background: isSelected ? 'var(--bg-light-blue)' : '#FFFFFF',
                    color: isSelected ? 'var(--color-primary)' : 'var(--text-secondary)',
                    transition: 'all 0.15s ease',
                  }}
                >
                  {w} {w === 1 ? 'Worker' : 'Workers'} {isSelected ? '✓' : ''}
                </button>
              );
            })}
          </div>
        </div>

        {/* Action Buttons */}
        <div style={{ display: 'flex', gap: '0.75rem', flexWrap: 'wrap', alignItems: 'center' }}>
          <button
            className="btn-primary"
            onClick={() => handleRunBenchmark()}
            disabled={isRunning}
            style={{ minWidth: '200px' }}
          >
            {isRunning ? 'Benchmarking CPU…' : '⚡ Run Multicore Benchmark'}
          </button>

          <button
            className="btn-secondary"
            onClick={handleResetDefaults}
            disabled={isRunning}
          >
            Reset Defaults
          </button>

          {benchmarkResult && (
            <button
              className="btn-secondary"
              onClick={handleExportCsv}
              disabled={isRunning}
              style={{ marginLeft: 'auto' }}
            >
              📥 Export Benchmark CSV
            </button>
          )}
        </div>
      </div>

      {/* ── KPI Summary Cards ─────────────────────────────────────── */}
      {benchmarkResult && (
        <div style={{
          display: 'grid',
          gridTemplateColumns: 'repeat(auto-fit, minmax(200px, 1fr))',
          gap: '1rem',
          marginBottom: '1.25rem',
        }}>
          {/* Card 1: Serial Baseline */}
          <div style={{
            background: 'var(--bg-surface)',
            border: '1px solid var(--border-color)',
            borderRadius: '8px',
            padding: '1rem',
            boxShadow: 'var(--shadow-sm)',
          }}>
            <div style={{ fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)' }}>
              SERIAL BASELINE (1 CORE)
            </div>
            <div style={{ fontSize: '1.6rem', fontWeight: 800, color: 'var(--text-heading)', margin: '0.2rem 0' }}>
              {serialTime.toFixed(2)} <span style={{ fontSize: '0.9rem', fontWeight: 500 }}>ms</span>
            </div>
            <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
              Sequential execution of {benchmarkResult.config?.cases} cases
            </div>
          </div>

          {/* Card 2: Peak Parallel Time */}
          <div style={{
            background: 'var(--bg-surface)',
            border: '1px solid var(--border-color)',
            borderRadius: '8px',
            padding: '1rem',
            boxShadow: 'var(--shadow-sm)',
          }}>
            <div style={{ fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)' }}>
              PARALLEL TIME ({bestParallel?.worker_count ?? 1} WORKERS)
            </div>
            <div style={{ fontSize: '1.6rem', fontWeight: 800, color: 'var(--color-primary)', margin: '0.2rem 0' }}>
              {(bestParallel ? (bestParallel.median_time_ms ?? bestParallel.median_ms ?? 0) : 0).toFixed(2)} <span style={{ fontSize: '0.9rem', fontWeight: 500 }}>ms</span>
            </div>
            <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
              Runtime reduction of {serialTime > 0 && bestParallel ? ((1 - (bestParallel.median_time_ms ?? bestParallel.median_ms ?? 0) / serialTime) * 100).toFixed(1) : 0}%
            </div>
          </div>

          {/* Card 3: Speedup */}
          <div style={{
            background: 'var(--bg-surface)',
            border: '1px solid var(--border-color)',
            borderRadius: '8px',
            padding: '1rem',
            boxShadow: 'var(--shadow-sm)',
          }}>
            <div style={{ fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)' }}>
              PEAK SPEEDUP (S = T_seq / T_par)
            </div>
            <div style={{ fontSize: '1.6rem', fontWeight: 800, color: 'var(--color-success)', margin: '0.2rem 0' }}>
              {bestParallel?.speedup.toFixed(2) ?? '1.00'}x
            </div>
            <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
              Efficiency: {((bestParallel?.efficiency || 0) * 100).toFixed(1)}% of ideal scaling
            </div>
          </div>

          {/* Card 4: Verification */}
          <div style={{
            background: benchmarkResult.verification?.passed ? '#F0FDF4' : '#FEF2F2',
            border: `1px solid ${benchmarkResult.verification?.passed ? '#BBF7D0' : '#FECACA'}`,
            borderRadius: '8px',
            padding: '1rem',
            boxShadow: 'var(--shadow-sm)',
          }}>
            <div style={{
              fontSize: '0.75rem',
              fontWeight: 600,
              color: benchmarkResult.verification?.passed ? 'var(--color-success)' : 'var(--color-error)',
            }}>
              NUMERICAL VERIFICATION
            </div>
            <div style={{
              fontSize: '1.4rem',
              fontWeight: 800,
              color: benchmarkResult.verification?.passed ? 'var(--color-success)' : 'var(--color-error)',
              margin: '0.2rem 0',
            }}>
              {benchmarkResult.verification?.passed ? '✓ PASSED' : '✗ FAILED'}
            </div>
            <div style={{ fontSize: '0.75rem', color: benchmarkResult.verification?.passed ? '#15803D' : '#B91C1C' }}>
              ΔT_max = {benchmarkResult.verification?.max_temperature_diff_C?.toExponential(2) ?? '0.00e+0'} °C (tol ≤ 1e-8)
            </div>
          </div>
        </div>
      )}

      {/* ── Visualizations & Detailed Results Card ─────────────────── */}
      {benchmarkResult && (
        <div style={{
          background: 'var(--bg-surface)',
          border: '1px solid var(--border-color)',
          borderRadius: '8px',
          padding: '1.25rem',
          marginBottom: '1.25rem',
          boxShadow: 'var(--shadow-sm)',
        }}>
          {/* Sub-tabs */}
          <div style={{
            display: 'flex',
            gap: '0.5rem',
            borderBottom: '1px solid var(--border-color)',
            paddingBottom: '0.75rem',
            marginBottom: '1.25rem',
            flexWrap: 'wrap',
          }}>
            <button
              className={activeTab === 'speedup' ? 'btn-primary' : 'btn-secondary'}
              onClick={() => setActiveTab('speedup')}
            >
              📈 Speedup Curve
            </button>
            <button
              className={activeTab === 'runtime' ? 'btn-primary' : 'btn-secondary'}
              onClick={() => setActiveTab('runtime')}
            >
              ⏱ Runtime Comparison
            </button>
            <button
              className={activeTab === 'efficiency' ? 'btn-primary' : 'btn-secondary'}
              onClick={() => setActiveTab('efficiency')}
            >
              ⚙ Parallel Efficiency
            </button>
            <button
              className={activeTab === 'table' ? 'btn-primary' : 'btn-secondary'}
              onClick={() => setActiveTab('table')}
            >
              📋 Timing Table
            </button>
            <button
              className={activeTab === 'cases' ? 'btn-primary' : 'btn-secondary'}
              onClick={() => setActiveTab('cases')}
            >
              🔬 Sample Cases & Physics
            </button>
          </div>

          {/* TAB 1: Speedup Curve */}
          {activeTab === 'speedup' && (
            <div>
              <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.5rem' }}>
                <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
                  Speedup Scaling S(W) vs Ideal Linear Scaling
                </h4>
                <div style={{ display: 'flex', gap: '1rem', fontSize: '0.75rem' }}>
                  <span style={{ display: 'flex', alignItems: 'center', gap: '0.3rem' }}>
                    <span style={{ width: '12px', height: '12px', background: 'var(--color-primary)', borderRadius: '2px' }} />
                    Measured Speedup
                  </span>
                  <span style={{ display: 'flex', alignItems: 'center', gap: '0.3rem' }}>
                    <span style={{ width: '12px', height: '2px', background: '#94A3B8', borderTop: '2px dashed #94A3B8' }} />
                    Ideal Linear (S = W)
                  </span>
                </div>
              </div>

              {/* Responsive SVG Speedup Chart */}
              <div style={{ width: '100%', overflowX: 'auto' }}>
                <svg viewBox="0 0 700 320" style={{ width: '100%', maxHeight: '350px', background: '#F8FAFC', borderRadius: '6px' }}>
                  {/* Grid Lines */}
                  {[0, 1, 2, 3, 4].map(step => {
                    const yVal = (step / 4) * maxWorkersInResult;
                    const yPos = 270 - (step / 4) * 220;
                    return (
                      <g key={step}>
                        <line x1="60" y1={yPos} x2="660" y2={yPos} stroke="#E2E8F0" strokeDasharray="3 3" />
                        <text x="50" y={yPos + 4} textAnchor="end" fontSize="10" fill="#64748B">
                          {yVal.toFixed(1)}x
                        </text>
                      </g>
                    );
                  })}

                  {/* Ideal Linear Line */}
                  <line
                    x1="60"
                    y1="270"
                    x2={60 + (maxWorkersInResult / maxWorkersInResult) * 600}
                    y2={270 - (maxWorkersInResult / maxWorkersInResult) * 220}
                    stroke="#94A3B8"
                    strokeWidth="2"
                    strokeDasharray="4 4"
                  />

                  {/* Serial Point (1, 1.0) */}
                  {(() => {
                    // Compute points for polygon and polyline
                    const points = [
                      { w: 1, s: 1.0, label: 'Serial' },
                      ...parallelTimings.map(p => ({ w: p.worker_count, s: p.speedup, label: `${p.worker_count}W` }))
                    ].sort((a, b) => a.w - b.w);

                    const svgPoints = points.map(pt => {
                      const cx = 60 + ((pt.w - 1) / Math.max(maxWorkersInResult - 1, 1)) * 600;
                      const cy = 270 - (pt.s / maxWorkersInResult) * 220;
                      return `${cx},${cy}`;
                    }).join(' ');

                    return (
                      <g>
                        {/* Area Fill */}
                        <polygon
                          points={`60,270 ${svgPoints} ${60 + 600},270`}
                          fill="url(#speedupGradient)"
                          opacity="0.25"
                        />
                        {/* Line */}
                        <polyline
                          points={svgPoints}
                          fill="none"
                          stroke="var(--color-primary)"
                          strokeWidth="3"
                          strokeLinecap="round"
                          strokeLinejoin="round"
                        />
                        {/* Points */}
                        {points.map((pt, i) => {
                          const cx = 60 + ((pt.w - 1) / Math.max(maxWorkersInResult - 1, 1)) * 600;
                          const cy = 270 - (pt.s / maxWorkersInResult) * 220;
                          return (
                            <g key={i}>
                              <circle cx={cx} cy={cy} r="6" fill="#FFFFFF" stroke="var(--color-primary)" strokeWidth="3" />
                              <text x={cx} y={cy - 12} textAnchor="middle" fontSize="11" fontWeight="700" fill="var(--text-heading)">
                                {pt.s.toFixed(2)}x
                              </text>
                              <text x={cx} y="290" textAnchor="middle" fontSize="10" fill="#64748B">
                                {pt.w} {pt.w === 1 ? 'Core' : 'Cores'}
                              </text>
                            </g>
                          );
                        })}
                      </g>
                    );
                  })()}

                  {/* Definitions */}
                  <defs>
                    <linearGradient id="speedupGradient" x1="0" y1="0" x2="0" y2="1">
                      <stop offset="0%" stopColor="#528BFF" />
                      <stop offset="100%" stopColor="#EEE9FF" />
                    </linearGradient>
                  </defs>

                  {/* Axes */}
                  <line x1="60" y1="270" x2="660" y2="270" stroke="#CBD5E1" strokeWidth="1.5" />
                  <line x1="60" y1="50" x2="60" y2="270" stroke="#CBD5E1" strokeWidth="1.5" />
                  <text x="360" y="312" textAnchor="middle" fontSize="11" fontWeight="600" fill="var(--text-secondary)">
                    Thread Pool Size (Worker Threads)
                  </text>
                </svg>
              </div>
            </div>
          )}

          {/* TAB 2: Runtime Comparison */}
          {activeTab === 'runtime' && (
            <div>
              <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.5rem' }}>
                Median Execution Time per Configuration (ms)
              </h4>

              <div style={{ width: '100%', overflowX: 'auto' }}>
                <svg viewBox="0 0 700 280" style={{ width: '100%', maxHeight: '320px', background: '#F8FAFC', borderRadius: '6px' }}>
                  {/* Bars */}
                  {(() => {
                    const allConfigs = [
                      { label: 'Serial Baseline', time: serialTime, workers: 1, color: '#94A3B8' },
                      ...parallelTimings.map(p => ({
                        label: `Parallel (${p.worker_count} Workers)`,
                        time: p.median_time_ms,
                        workers: p.worker_count,
                        color: 'var(--color-primary)'
                      }))
                    ];

                    const barWidth = 70;
                    const spacing = (600 - allConfigs.length * barWidth) / (allConfigs.length + 1);

                    return (
                      <g>
                        {/* Horizontal Grid */}
                        {[0, 0.25, 0.5, 0.75, 1.0].map((frac, idx) => {
                          const y = 230 - frac * 180;
                          const tVal = frac * maxTime;
                          return (
                            <g key={idx}>
                              <line x1="60" y1={y} x2="660" y2={y} stroke="#E2E8F0" strokeDasharray="3 3" />
                              <text x="50" y={y + 4} textAnchor="end" fontSize="10" fill="#64748B">
                                {tVal.toFixed(1)} ms
                              </text>
                            </g>
                          );
                        })}

                        {allConfigs.map((item, idx) => {
                          const x = 70 + spacing + idx * (barWidth + spacing);
                          const barHeight = (item.time / maxTime) * 180;
                          const y = 230 - barHeight;

                          return (
                            <g key={idx}>
                              <rect
                                x={x}
                                y={y}
                                width={barWidth}
                                height={barHeight}
                                rx="4"
                                fill={item.color}
                                opacity="0.9"
                              />
                              <text
                                x={x + barWidth / 2}
                                y={y - 8}
                                textAnchor="middle"
                                fontSize="11"
                                fontWeight="700"
                                fill="var(--text-heading)"
                              >
                                {item.time.toFixed(1)} ms
                              </text>
                              <text
                                x={x + barWidth / 2}
                                y="248"
                                textAnchor="middle"
                                fontSize="10"
                                fontWeight="600"
                                fill="var(--text-heading)"
                              >
                                {item.workers === 1 && idx === 0 ? 'Serial' : `${item.workers} Workers`}
                              </text>
                            </g>
                          );
                        })}

                        <line x1="60" y1="230" x2="660" y2="230" stroke="#CBD5E1" strokeWidth="1.5" />
                      </g>
                    );
                  })()}
                </svg>
              </div>
            </div>
          )}

          {/* TAB 3: Parallel Efficiency */}
          {activeTab === 'efficiency' && (
            <div>
              <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.5rem' }}>
                Parallel Efficiency E = S / W (%)
              </h4>
              <p style={{ fontSize: '0.8rem', color: 'var(--text-secondary)', marginBottom: '1rem' }}>
                Ideal scaling is 100%. Deviations reflect thread scheduling overhead, memory bus saturation, and Amdahl serialization fractions.
              </p>

              <div style={{ width: '100%', overflowX: 'auto' }}>
                <svg viewBox="0 0 700 280" style={{ width: '100%', maxHeight: '320px', background: '#F8FAFC', borderRadius: '6px' }}>
                  {/* Grid 0 to 100% */}
                  {[0, 25, 50, 75, 100].map(pct => {
                    const y = 230 - (pct / 100) * 180;
                    return (
                      <g key={pct}>
                        <line x1="60" y1={y} x2="660" y2={y} stroke="#E2E8F0" strokeDasharray="3 3" />
                        <text x="50" y={y + 4} textAnchor="end" fontSize="10" fill="#64748B">
                          {pct}%
                        </text>
                      </g>
                    );
                  })}

                  {/* 100% Reference Line */}
                  <line x1="60" y1={50} x2="660" y2={50} stroke="#16A36A" strokeWidth="1.5" strokeDasharray="4 4" />

                  {/* Efficiency points */}
                  {(() => {
                    const pts = parallelTimings.map(p => ({
                      w: p.worker_count,
                      eff: Math.min(Math.max(p.efficiency * 100, 0), 100)
                    }));

                    if (pts.length === 0) return null;

                    const svgLine = pts.map(p => {
                      const cx = 60 + ((p.w - 1) / Math.max(maxWorkersInResult - 1, 1)) * 600;
                      const cy = 230 - (p.eff / 100) * 180;
                      return `${cx},${cy}`;
                    }).join(' ');

                    return (
                      <g>
                        <polyline
                          points={svgLine}
                          fill="none"
                          stroke="#16A36A"
                          strokeWidth="3"
                          strokeLinecap="round"
                        />
                        {pts.map((p, i) => {
                          const cx = 60 + ((p.w - 1) / Math.max(maxWorkersInResult - 1, 1)) * 600;
                          const cy = 230 - (p.eff / 100) * 180;
                          return (
                            <g key={i}>
                              <circle cx={cx} cy={cy} r="6" fill="#FFFFFF" stroke="#16A36A" strokeWidth="3" />
                              <text x={cx} y={cy - 12} textAnchor="middle" fontSize="11" fontWeight="700" fill="#15803D">
                                {p.eff.toFixed(1)}%
                              </text>
                              <text x={cx} y="250" textAnchor="middle" fontSize="10" fill="#64748B">
                                {p.w} Workers
                              </text>
                            </g>
                          );
                        })}
                      </g>
                    );
                  })()}

                  <line x1="60" y1="230" x2="660" y2="230" stroke="#CBD5E1" strokeWidth="1.5" />
                  <text x="360" y="272" textAnchor="middle" fontSize="11" fontWeight="600" fill="var(--text-secondary)">
                    Worker Count
                  </text>
                </svg>
              </div>
            </div>
          )}

          {/* TAB 4: Timing Table */}
          {activeTab === 'table' && (
            <div>
              <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.75rem' }}>
                Statistical Timing & Scalability Breakdown
              </h4>

              <div style={{ overflowX: 'auto' }}>
                <table style={{ width: '100%', borderCollapse: 'collapse', fontSize: '0.85rem' }}>
                  <thead>
                    <tr style={{ background: 'var(--bg-light-blue)', borderBottom: '2px solid var(--border-color)', textAlign: 'left' }}>
                      <th style={{ padding: '0.6rem 0.75rem', color: 'var(--text-heading)' }}>Execution Mode</th>
                      <th style={{ padding: '0.6rem 0.75rem', color: 'var(--text-heading)' }}>Workers</th>
                      <th style={{ padding: '0.6rem 0.75rem', color: 'var(--text-heading)' }}>Median (ms)</th>
                      <th style={{ padding: '0.6rem 0.75rem', color: 'var(--text-heading)' }}>Min (ms)</th>
                      <th style={{ padding: '0.6rem 0.75rem', color: 'var(--text-heading)' }}>Max (ms)</th>
                      <th style={{ padding: '0.6rem 0.75rem', color: 'var(--text-heading)' }}>Speedup (S)</th>
                      <th style={{ padding: '0.6rem 0.75rem', color: 'var(--text-heading)' }}>Efficiency (E)</th>
                      <th style={{ padding: '0.6rem 0.75rem', color: 'var(--text-heading)' }}>Raw Runs (ms)</th>
                    </tr>
                  </thead>
                  <tbody>
                    {/* Serial row */}
                    {benchmarkResult.serial_timing && (
                      <tr style={{ borderBottom: '1px solid var(--border-color)' }}>
                        <td style={{ padding: '0.6rem 0.75rem', fontWeight: 600 }}>Serial Baseline</td>
                        <td style={{ padding: '0.6rem 0.75rem' }}>1</td>
                        <td style={{ padding: '0.6rem 0.75rem', fontWeight: 700 }}>
                          {(benchmarkResult.serial_timing.median_time_ms ?? benchmarkResult.serial_timing.median_ms ?? 0).toFixed(2)}
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem' }}>
                          {(benchmarkResult.serial_timing.min_time_ms ?? benchmarkResult.serial_timing.min_ms ?? 0).toFixed(2)}
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem' }}>
                          {(benchmarkResult.serial_timing.max_time_ms ?? benchmarkResult.serial_timing.max_ms ?? 0).toFixed(2)}
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem' }}>1.00x</td>
                        <td style={{ padding: '0.6rem 0.75rem' }}>100.0%</td>
                        <td style={{ padding: '0.6rem 0.75rem', fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
                          {benchmarkResult.serial_timing.raw_times_ms.map(t => t.toFixed(1)).join(', ')}
                        </td>
                      </tr>
                    )}

                    {/* Parallel rows */}
                    {parallelTimings.map((pt, idx) => (
                      <tr key={idx} style={{ borderBottom: '1px solid var(--border-color)', background: idx % 2 === 0 ? '#FAFAFD' : '#FFFFFF' }}>
                        <td style={{ padding: '0.6rem 0.75rem', fontWeight: 600, color: 'var(--color-primary)' }}>
                          Parallel Pool
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem', fontWeight: 600 }}>{pt.worker_count}</td>
                        <td style={{ padding: '0.6rem 0.75rem', fontWeight: 700, color: 'var(--color-primary)' }}>
                          {(pt.median_time_ms ?? pt.median_ms ?? 0).toFixed(2)}
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem' }}>
                          {(pt.min_time_ms ?? pt.min_ms ?? 0).toFixed(2)}
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem' }}>
                          {(pt.max_time_ms ?? pt.max_ms ?? 0).toFixed(2)}
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem', fontWeight: 700, color: 'var(--color-success)' }}>
                          {pt.speedup.toFixed(2)}x
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem', fontWeight: 600 }}>
                          {(pt.efficiency * 100).toFixed(1)}%
                        </td>
                        <td style={{ padding: '0.6rem 0.75rem', fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
                          {pt.raw_times_ms.map(t => t.toFixed(1)).join(', ')}
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            </div>
          )}

          {/* TAB 5: Sample Cases */}
          {activeTab === 'cases' && (
            <div>
              <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.5rem' }}>
                Deterministic Case Generation Preview & Physical Solutions
              </h4>
              <p style={{ fontSize: '0.8rem', color: 'var(--text-secondary)', marginBottom: '0.75rem' }}>
                Cases are generated using standard pseudo-random distributions seeded deterministically ({benchmarkResult.config?.seed}).
              </p>

              <div style={{ overflowX: 'auto' }}>
                <table style={{ width: '100%', borderCollapse: 'collapse', fontSize: '0.85rem' }}>
                  <thead>
                    <tr style={{ background: 'var(--bg-light-blue)', borderBottom: '2px solid var(--border-color)', textAlign: 'left' }}>
                      <th style={{ padding: '0.5rem 0.75rem' }}>Case ID</th>
                      <th style={{ padding: '0.5rem 0.75rem' }}>Peak Temp T_max (°C)</th>
                      <th style={{ padding: '0.5rem 0.75rem' }}>Midpoint Temp (°C)</th>
                      <th style={{ padding: '0.5rem 0.75rem' }}>Max Error vs Analytical (°C)</th>
                      <th style={{ padding: '0.5rem 0.75rem' }}>Nodal Values</th>
                    </tr>
                  </thead>
                  <tbody>
                    {(benchmarkResult.sample_cases || []).map((sc) => (
                      <tr key={sc.case_id} style={{ borderBottom: '1px solid var(--border-color)' }}>
                        <td style={{ padding: '0.5rem 0.75rem', fontWeight: 600 }}>Case #{sc.case_id}</td>
                        <td style={{ padding: '0.5rem 0.75rem', fontWeight: 700, color: 'var(--color-primary)' }}>
                          {sc.max_temperature_C.toFixed(2)} °C
                        </td>
                        <td style={{ padding: '0.5rem 0.75rem' }}>
                          {sc.midpoint_temperature_C.toFixed(2)} °C
                        </td>
                        <td style={{ padding: '0.5rem 0.75rem', fontFamily: 'monospace' }}>
                          {sc.max_error_C.toExponential(4)} °C
                        </td>
                        <td style={{ padding: '0.5rem 0.75rem', fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
                          {sc.nodal_temperatures ? `${sc.nodal_temperatures.length} nodes solved` : 'N/A'}
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            </div>
          )}
        </div>
      )}

      {/* ── Engineering Insights & Amdahl's Law Card ──────────────── */}
      <div style={{
        background: 'linear-gradient(135deg, #EAF2FF, #EEE9FF)',
        border: '1px solid #D2E3FC',
        borderRadius: '8px',
        padding: '1.25rem',
      }}>
        <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.5rem' }}>
          📐 Theoretical Scalability Analysis & Amdahl's Law
        </h4>
        <div style={{ fontSize: '0.85rem', color: 'var(--text-body)', lineHeight: 1.6 }}>
          <p style={{ margin: '0 0 0.5rem' }}>
            According to <strong>Amdahl's Law</strong>, the theoretical speedup $S$ attainable by parallelizing a workload across $W$ workers is bounded by:
          </p>
          <div style={{
            background: '#FFFFFF',
            padding: '0.5rem 1rem',
            borderRadius: '6px',
            border: '1px solid #D2E3FC',
            fontFamily: 'monospace',
            fontSize: '0.9rem',
            display: 'inline-block',
            margin: '0.25rem 0 0.75rem',
          }}>
            S(W) = 1 / [ (1 - p) + (p / W) ]
          </div>
          <p style={{ margin: '0 0 0.5rem' }}>
            where <em>p</em> is the parallel fraction of execution time. For our thermal FEM simulation suite:
          </p>
          <ul style={{ paddingLeft: '1.25rem', margin: '0 0 0.5rem' }}>
            <li><strong>Embarrassingly Parallel Domain:</strong> Because each simulation case solves an independent boundary value problem, the parallel fraction <em>p</em> approaches ~99%.</li>
            <li><strong>Dynamic Index Dispatch:</strong> Thread scheduling uses an atomic counter (<code>std::atomic&lt;size_t&gt;</code>) to avoid lock contention, ensuring optimal thread utilization across heterogeneous core speeds.</li>
            <li><strong>Diminishing Returns:</strong> Sub-linear scaling at higher worker counts is driven by memory bus bandwidth, CPU cache eviction (L1/L2 per core, shared L3 cache), and thread context-switch overhead.</li>
          </ul>
        </div>
      </div>
    </div>
  );
}
