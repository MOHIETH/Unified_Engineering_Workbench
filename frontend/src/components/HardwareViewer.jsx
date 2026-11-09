import React, { useState, useEffect } from 'react';
import { getHardwareInfo, runCacheBenchmark } from '../services/api';

export default function HardwareViewer() {
  const [hardwareInfo, setHardwareInfo] = useState(null);
  const [isLoadingInfo, setIsLoadingInfo] = useState(true);
  const [infoError, setInfoError] = useState('');

  const [benchmarkResult, setBenchmarkResult] = useState(null);
  const [isBenchmarking, setIsBenchmarking] = useState(false);
  const [benchmarkError, setBenchmarkError] = useState('');
  const [benchmarkSuccess, setBenchmarkSuccess] = useState('');

  const [selectedBufferSizeMb, setSelectedBufferSizeMb] = useState(8);
  const [activeTab, setActiveTab] = useState('bandwidth'); // 'bandwidth' | 'latency' | 'table'

  // Fetch real CPU hardware specs and initial benchmark on mount
  useEffect(() => {
    fetchHardwareInfo();
    handleRunBenchmark(8);
  }, []);

  const fetchHardwareInfo = async () => {
    setIsLoadingInfo(true);
    setInfoError('');

    const res = await getHardwareInfo();
    if (res.ok && res.data && res.data.status === 'ok') {
      setHardwareInfo(res.data);
    } else {
      setInfoError(res.error || 'Failed to retrieve hardware information from C++ backend.');
    }
    setIsLoadingInfo(false);
  };

  const handleRunBenchmark = async (bufferMb = selectedBufferSizeMb) => {
    setIsBenchmarking(true);
    setBenchmarkError('');
    setBenchmarkSuccess('');

    const res = await runCacheBenchmark({
      buffer_size_mb: bufferMb,
      repetitions: 3,
      warmup_passes: 1,
      strides: [1, 2, 4, 8, 16, 32, 64],
    });

    if (res.ok && res.data && res.data.status === 'ok') {
      setBenchmarkResult(res.data);
      const stride1 = res.data.stride_results?.find(s => s.stride === 1);
      const stride32 = res.data.stride_results?.find(s => s.stride === 32);
      const slowdown = stride32 ? stride32.relative_slowdown.toFixed(2) : 'N/A';
      setBenchmarkSuccess(
        `Memory benchmark completed: ${res.data.configuration?.buffer_size_mb} MB array (${res.data.configuration?.total_elements?.toLocaleString()} elements). ` +
        `Peak Bandwidth: ${stride1 ? stride1.bandwidth_gb_per_sec.toFixed(2) : 'N/A'} GB/s (Cache line miss slowdown: ${slowdown}x).`
      );
    } else {
      setBenchmarkError(res.error || 'Failed to execute memory cache benchmark.');
    }

    setIsBenchmarking(false);
  };

  // CSV Export using live benchmark results
  const handleExportCsv = () => {
    if (!benchmarkResult || !benchmarkResult.stride_results) return;

    const cpuModel = hardwareInfo?.cpu?.brand_model || 'Unknown CPU';
    const cpuVendor = hardwareInfo?.cpu?.vendor || 'Unknown Vendor';

    const lines = [
      '# Unified Engineering Workbench - Cache & Memory Access Benchmark Export',
      `# CPU: ${cpuModel} (${cpuVendor})`,
      `# Buffer Size: ${benchmarkResult.configuration?.buffer_size_mb} MB (${benchmarkResult.configuration?.total_elements} Float64 elements)`,
      `# Measured At: ${new Date().toISOString()}`,
      'stride_elements,bytes_per_step,elements_accessed,bytes_accessed,median_time_ms,bandwidth_gb_per_sec,latency_ns_per_access,relative_slowdown',
    ];

    benchmarkResult.stride_results.forEach(s => {
      lines.push(
        `${s.stride},${s.bytes_per_step},${s.elements_accessed},${s.bytes_accessed},` +
        `${s.median_time_ms.toFixed(4)},${s.bandwidth_gb_per_sec.toFixed(4)},` +
        `${s.ns_per_access.toFixed(4)},${s.relative_slowdown.toFixed(4)}`
      );
    });

    const blob = new Blob([lines.join('\n')], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `hardware_cache_benchmark_${benchmarkResult.configuration?.buffer_size_mb}MB_${Date.now()}.csv`;
    a.click();
    URL.revokeObjectURL(url);
  };

  const stridesData = benchmarkResult?.stride_results || [];
  const maxBandwidth = stridesData.length > 0 ? Math.max(...stridesData.map(s => s.bandwidth_gb_per_sec), 2.5) : 2.5;
  const maxLatency = stridesData.length > 0 ? Math.max(...stridesData.map(s => s.ns_per_access), 8.0) : 8.0;

  return (
    <div className="hardware-viewer">
      {/* ── Section Header ─────────────────────────────────────────── */}
      <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'flex-start', flexWrap: 'wrap', gap: '1rem', marginBottom: '1.25rem' }}>
        <div>
          <h3 style={{ fontSize: '1.25rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
            Hardware Capability & Cache Optimization
          </h3>
          <p style={{ fontSize: '0.875rem', color: 'var(--text-secondary)', margin: '0.25rem 0 0' }}>
            CPU architecture inspection, multi-level cache memory hierarchy (L1/L2/L3), vector math instruction support, and memory stride benchmarking.
          </p>
        </div>

        {/* Live Hardware Telemetry Badge */}
        <div style={{
          display: 'flex',
          alignItems: 'center',
          gap: '0.5rem',
          background: hardwareInfo ? '#F0FDF4' : 'var(--bg-light-blue)',
          padding: '0.4rem 0.85rem',
          borderRadius: '6px',
          border: `1px solid ${hardwareInfo ? '#BBF7D0' : '#D2E3FC'}`,
          fontSize: '0.8rem',
          color: hardwareInfo ? 'var(--color-success)' : 'var(--color-primary)',
          fontWeight: 600,
        }}>
          <span>{hardwareInfo ? '● Live Hardware Telemetry (C++ Engine Connected)' : (isLoadingInfo ? 'Probing CPU Hardware…' : 'Hardware Offline')}</span>
        </div>
      </div>

      {/* ── Status Alerts ─────────────────────────────────────────── */}
      {infoError && (
        <div className="alert alert-error" style={{ marginBottom: '1rem' }}>
          <strong>Hardware Query Error:</strong> {infoError}
        </div>
      )}
      {benchmarkError && (
        <div className="alert alert-error" style={{ marginBottom: '1rem' }}>
          <strong>Memory Benchmark Error:</strong> {benchmarkError}
        </div>
      )}
      {benchmarkSuccess && (
        <div className="alert alert-success" style={{ marginBottom: '1rem' }}>
          <strong>Success:</strong> {benchmarkSuccess}
        </div>
      )}

      {/* ── CPU & Cache Topology Cards ────────────────────────────── */}
      <div style={{
        display: 'grid',
        gridTemplateColumns: 'repeat(auto-fit, minmax(320px, 1fr))',
        gap: '1.25rem',
        marginBottom: '1.25rem',
      }}>
        {/* Card 1: CPU Architecture Profile */}
        <div style={{
          background: 'var(--bg-surface)',
          border: '1px solid var(--border-color)',
          borderRadius: '8px',
          padding: '1.25rem',
          boxShadow: 'var(--shadow-sm)',
        }}>
          <div style={{ display: 'flex', alignItems: 'center', gap: '0.6rem', marginBottom: '0.85rem' }}>
            <span style={{ fontSize: '1.3rem' }}>⚙</span>
            <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
              CPU Architecture & Execution Units
            </h4>
          </div>

          {isLoadingInfo && !hardwareInfo ? (
            <div style={{ padding: '1.5rem', textAlign: 'center', color: 'var(--text-secondary)', fontSize: '0.85rem' }}>
              Probing CPU processor registers via CPUID…
            </div>
          ) : hardwareInfo ? (
            <div style={{ display: 'grid', gridTemplateColumns: '1fr 1fr', gap: '0.75rem', fontSize: '0.85rem' }}>
              <div style={{ background: '#F8FAFC', padding: '0.6rem 0.75rem', borderRadius: '6px', border: '1px solid var(--border-color)' }}>
                <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>Processor Model</div>
                <div style={{ fontWeight: 700, color: 'var(--text-heading)', marginTop: '0.2rem' }}>
                  {hardwareInfo.cpu?.brand_model || 'Unknown CPU'}
                </div>
              </div>

              <div style={{ background: '#F8FAFC', padding: '0.6rem 0.75rem', borderRadius: '6px', border: '1px solid var(--border-color)' }}>
                <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>Vendor & ISA</div>
                <div style={{ fontWeight: 700, color: 'var(--text-heading)', marginTop: '0.2rem' }}>
                  {hardwareInfo.cpu?.vendor || 'Unknown'} ({hardwareInfo.cpu?.architecture || 'x86_64'})
                </div>
              </div>

              <div style={{ background: '#F8FAFC', padding: '0.6rem 0.75rem', borderRadius: '6px', border: '1px solid var(--border-color)' }}>
                <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>Physical Cores</div>
                <div style={{ fontWeight: 700, color: 'var(--color-primary)', fontSize: '1.1rem', marginTop: '0.2rem' }}>
                  {hardwareInfo.cpu?.physical_cores ?? 0} Cores
                </div>
              </div>

              <div style={{ background: '#F8FAFC', padding: '0.6rem 0.75rem', borderRadius: '6px', border: '1px solid var(--border-color)' }}>
                <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>Logical Threads</div>
                <div style={{ fontWeight: 700, color: 'var(--color-primary)', fontSize: '1.1rem', marginTop: '0.2rem' }}>
                  {hardwareInfo.cpu?.logical_cores ?? 0} Threads
                </div>
              </div>
            </div>
          ) : (
            <div style={{ padding: '1rem', color: 'var(--text-secondary)', fontSize: '0.85rem' }}>
              Hardware details unavailable. Ensure C++ backend is running.
            </div>
          )}
        </div>

        {/* Card 2: Cache Memory Hierarchy */}
        <div style={{
          background: 'var(--bg-surface)',
          border: '1px solid var(--border-color)',
          borderRadius: '8px',
          padding: '1.25rem',
          boxShadow: 'var(--shadow-sm)',
        }}>
          <div style={{ display: 'flex', alignItems: 'center', gap: '0.6rem', marginBottom: '0.85rem' }}>
            <span style={{ fontSize: '1.3rem' }}>⚡</span>
            <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
              Cache Memory Topology & Sizes
            </h4>
          </div>

          {isLoadingInfo && !hardwareInfo ? (
            <div style={{ padding: '1.5rem', textAlign: 'center', color: 'var(--text-secondary)', fontSize: '0.85rem' }}>
              Querying processor cache topology…
            </div>
          ) : hardwareInfo ? (
            <>
              <div style={{ display: 'grid', gridTemplateColumns: 'repeat(3, 1fr)', gap: '0.6rem', fontSize: '0.85rem' }}>
                <div style={{ background: 'var(--bg-light-blue)', padding: '0.6rem', borderRadius: '6px', border: '1px solid #D2E3FC', textAlign: 'center' }}>
                  <div style={{ fontSize: '0.7rem', fontWeight: 600, color: 'var(--color-primary)' }}>L1 DATA CACHE</div>
                  <div style={{ fontSize: '1.2rem', fontWeight: 800, color: 'var(--text-heading)', margin: '0.15rem 0' }}>
                    {hardwareInfo.cache?.l1_data_kb ?? 0} KB
                  </div>
                  <div style={{ fontSize: '0.68rem', color: 'var(--text-secondary)' }}>Fastest per-core</div>
                </div>

                <div style={{ background: '#F8FAFC', padding: '0.6rem', borderRadius: '6px', border: '1px solid var(--border-color)', textAlign: 'center' }}>
                  <div style={{ fontSize: '0.7rem', fontWeight: 600, color: 'var(--text-secondary)' }}>L2 CACHE</div>
                  <div style={{ fontSize: '1.2rem', fontWeight: 800, color: 'var(--text-heading)', margin: '0.15rem 0' }}>
                    {hardwareInfo.cache ? (hardwareInfo.cache.l2_kb >= 1024 ? `${(hardwareInfo.cache.l2_kb / 1024).toFixed(0)} MB` : `${hardwareInfo.cache.l2_kb} KB`) : '0 KB'}
                  </div>
                  <div style={{ fontSize: '0.68rem', color: 'var(--text-secondary)' }}>Mid-level buffer</div>
                </div>

                <div style={{ background: 'var(--bg-lavender)', padding: '0.6rem', borderRadius: '6px', border: '1px solid #DDD6FE', textAlign: 'center' }}>
                  <div style={{ fontSize: '0.7rem', fontWeight: 600, color: '#7C3AED' }}>L3 SHARED CACHE</div>
                  <div style={{ fontSize: '1.2rem', fontWeight: 800, color: 'var(--text-heading)', margin: '0.15rem 0' }}>
                    {hardwareInfo.cache?.l3_mb ? `${hardwareInfo.cache.l3_mb.toFixed(1)} MB` : '0 MB'}
                  </div>
                  <div style={{ fontSize: '0.68rem', color: 'var(--text-secondary)' }}>Shared pool</div>
                </div>
              </div>

              <div style={{ marginTop: '0.75rem', display: 'flex', justifyContent: 'space-between', alignItems: 'center', background: '#F8FAFC', padding: '0.5rem 0.75rem', borderRadius: '6px', border: '1px solid var(--border-color)', fontSize: '0.8rem' }}>
                <span style={{ color: 'var(--text-secondary)', fontWeight: 600 }}>Standard Hardware Cache Line:</span>
                <span style={{ fontWeight: 800, color: 'var(--color-success)' }}>{hardwareInfo.cache?.line_size_bytes ?? 64} Bytes (8 × Float64)</span>
              </div>
            </>
          ) : (
            <div style={{ padding: '1rem', color: 'var(--text-secondary)', fontSize: '0.85rem' }}>
              Cache information unavailable.
            </div>
          )}
        </div>
      </div>

      {/* ── Supported Hardware Features (SIMD Badges) ─────────────── */}
      <div style={{
        background: 'var(--bg-surface)',
        border: '1px solid var(--border-color)',
        borderRadius: '8px',
        padding: '1.1rem 1.25rem',
        marginBottom: '1.25rem',
        boxShadow: 'var(--shadow-sm)',
      }}>
        <div style={{ display: 'flex', alignItems: 'center', gap: '0.6rem', marginBottom: '0.65rem' }}>
          <span style={{ fontSize: '1.1rem' }}>🚀</span>
          <h4 style={{ fontSize: '0.9rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
            Detected SIMD Vector Math Accelerators
          </h4>
        </div>

        {hardwareInfo?.simd_features ? (
          <div style={{ display: 'flex', gap: '0.5rem', flexWrap: 'wrap' }}>
            {Object.entries(hardwareInfo.simd_features).map(([key, supported]) => (
              <div
                key={key}
                style={{
                  display: 'inline-flex',
                  alignItems: 'center',
                  gap: '0.35rem',
                  padding: '0.3rem 0.65rem',
                  borderRadius: '16px',
                  fontSize: '0.78rem',
                  fontWeight: 600,
                  border: supported ? '1px solid #BBF7D0' : '1px solid var(--border-color)',
                  background: supported ? '#F0FDF4' : '#F8FAFC',
                  color: supported ? 'var(--color-success)' : '#94A3B8',
                }}
              >
                <span>{supported ? '✓' : '✗'}</span>
                <span>{key.toUpperCase()}</span>
              </div>
            ))}
          </div>
        ) : (
          <div style={{ fontSize: '0.8rem', color: 'var(--text-secondary)' }}>
            SIMD features will display once hardware telemetry is loaded.
          </div>
        )}
      </div>

      {/* ── Benchmark Interactive Controls Card ───────────────────── */}
      <div style={{
        background: 'var(--bg-surface)',
        border: '1px solid var(--border-color)',
        borderRadius: '8px',
        padding: '1.25rem',
        marginBottom: '1.25rem',
        boxShadow: 'var(--shadow-sm)',
      }}>
        <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', flexWrap: 'wrap', gap: '1rem', marginBottom: '1rem' }}>
          <div>
            <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
              Cache & Memory Access Stride Benchmark
            </h4>
            <p style={{ fontSize: '0.8rem', color: 'var(--text-secondary)', margin: '0.2rem 0 0' }}>
              Measures memory read throughput and latency as data is accessed sequentially vs jumping across 64-byte cache lines.
            </p>
          </div>

          <div style={{ display: 'flex', gap: '0.6rem', alignItems: 'center', flexWrap: 'wrap' }}>
            <label style={{ fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-secondary)' }}>
              Buffer Size:
            </label>
            <select
              value={selectedBufferSizeMb}
              onChange={(e) => setSelectedBufferSizeMb(Number(e.target.value))}
              disabled={isBenchmarking}
              style={{
                padding: '0.4rem 0.65rem',
                border: '1px solid var(--border-color)',
                borderRadius: '5px',
                fontSize: '0.85rem',
                background: '#FFFFFF',
              }}
            >
              <option value="2">2 MB (fits in L2 cache)</option>
              <option value="8">8 MB (fits in L3 cache)</option>
              <option value="16">16 MB (exceeds L3 cache)</option>
              <option value="32">32 MB (stresses main RAM)</option>
            </select>

            <button
              className="btn-primary"
              onClick={() => handleRunBenchmark(selectedBufferSizeMb)}
              disabled={isBenchmarking}
              style={{ minWidth: '190px' }}
            >
              {isBenchmarking ? 'Measuring CPU Memory…' : '⚡ Run Memory Benchmark'}
            </button>

            {benchmarkResult && (
              <button
                className="btn-secondary"
                onClick={handleExportCsv}
                disabled={isBenchmarking}
              >
                📥 Export CSV
              </button>
            )}
          </div>
        </div>

        {/* Sub-tab navigation */}
        <div style={{
          display: 'flex',
          gap: '0.5rem',
          borderBottom: '1px solid var(--border-color)',
          paddingBottom: '0.75rem',
          marginBottom: '1.25rem',
          flexWrap: 'wrap',
        }}>
          <button
            className={activeTab === 'bandwidth' ? 'btn-primary' : 'btn-secondary'}
            onClick={() => setActiveTab('bandwidth')}
          >
            📊 Memory Bandwidth (GB/s)
          </button>
          <button
            className={activeTab === 'latency' ? 'btn-primary' : 'btn-secondary'}
            onClick={() => setActiveTab('latency')}
          >
            ⏱ Access Latency (ns/read)
          </button>
          <button
            className={activeTab === 'table' ? 'btn-primary' : 'btn-secondary'}
            onClick={() => setActiveTab('table')}
          >
            📋 Statistical Metrics Table
          </button>
        </div>

        {/* Loading state indicator */}
        {isBenchmarking && (
          <div style={{ padding: '2rem', textAlign: 'center', color: 'var(--color-primary)', fontWeight: 600, fontSize: '0.9rem' }}>
            Running CPU memory stride benchmarks with steady_clock timers…
          </div>
        )}

        {/* ── TAB 1: Bandwidth Chart (SVG) ────────────────────────── */}
        {!isBenchmarking && activeTab === 'bandwidth' && stridesData.length > 0 && (
          <div>
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.5rem' }}>
              <h5 style={{ fontSize: '0.85rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
                Effective Memory Read Bandwidth (GB/s) by Stride
              </h5>
              <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
                Higher is better ↑ (Drop indicates cache miss penalty)
              </span>
            </div>

            <div style={{ width: '100%', overflowX: 'auto' }}>
              <svg viewBox="0 0 700 280" style={{ width: '100%', maxHeight: '300px', background: '#F8FAFC', borderRadius: '6px' }}>
                {/* Horizontal Grid */}
                {[0, 0.5, 1.0, 1.5, 2.0, 2.5].map(val => {
                  const y = 230 - (val / maxBandwidth) * 190;
                  return (
                    <g key={val}>
                      <line x1="60" y1={y} x2="660" y2={y} stroke="#E2E8F0" strokeDasharray="3 3" />
                      <text x="50" y={y + 4} textAnchor="end" fontSize="10" fill="#64748B">
                        {val.toFixed(1)} GB/s
                      </text>
                    </g>
                  );
                })}

                {/* Bars for each stride */}
                {stridesData.map((s, idx) => {
                  const barWidth = 60;
                  const spacing = (600 - stridesData.length * barWidth) / (stridesData.length + 1);
                  const x = 60 + spacing + idx * (barWidth + spacing);
                  const barHeight = (s.bandwidth_gb_per_sec / maxBandwidth) * 190;
                  const y = 230 - barHeight;
                  const isCrossedLine = s.bytes_per_step > 64;

                  return (
                    <g key={s.stride}>
                      <rect
                        x={x}
                        y={y}
                        width={barWidth}
                        height={barHeight}
                        rx="4"
                        fill={isCrossedLine ? '#94A3B8' : 'var(--color-primary)'}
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
                        {s.bandwidth_gb_per_sec.toFixed(2)}
                      </text>
                      <text
                        x={x + barWidth / 2}
                        y="248"
                        textAnchor="middle"
                        fontSize="10"
                        fontWeight="600"
                        fill="var(--text-heading)"
                      >
                        Stride {s.stride}
                      </text>
                      <text
                        x={x + barWidth / 2}
                        y="262"
                        textAnchor="middle"
                        fontSize="9"
                        fill="var(--text-secondary)"
                      >
                        {s.bytes_per_step}B
                      </text>
                    </g>
                  );
                })}

                {/* Axis line */}
                <line x1="60" y1="230" x2="660" y2="230" stroke="#CBD5E1" strokeWidth="1.5" />
              </svg>
            </div>
          </div>
        )}

        {/* ── TAB 2: Latency Chart (SVG) ──────────────────────────── */}
        {!isBenchmarking && activeTab === 'latency' && stridesData.length > 0 && (
          <div>
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.5rem' }}>
              <h5 style={{ fontSize: '0.85rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
                Average Access Latency (Nanoseconds per Read)
              </h5>
              <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
                Lower is better ↓ (Lower latency = faster memory access)
              </span>
            </div>

            <div style={{ width: '100%', overflowX: 'auto' }}>
              <svg viewBox="0 0 700 280" style={{ width: '100%', maxHeight: '300px', background: '#F8FAFC', borderRadius: '6px' }}>
                {/* Horizontal Grid */}
                {[0, 2, 4, 6, 8].map(val => {
                  const y = 230 - (val / maxLatency) * 190;
                  return (
                    <g key={val}>
                      <line x1="60" y1={y} x2="660" y2={y} stroke="#E2E8F0" strokeDasharray="3 3" />
                      <text x="50" y={y + 4} textAnchor="end" fontSize="10" fill="#64748B">
                        {val.toFixed(1)} ns
                      </text>
                    </g>
                  );
                })}

                {/* Line Path */}
                {(() => {
                  const points = stridesData.map((s, idx) => {
                    const cx = 80 + idx * (560 / (stridesData.length - 1));
                    const cy = 230 - (s.ns_per_access / maxLatency) * 190;
                    return { cx, cy, ...s };
                  });

                  const polylineStr = points.map(p => `${p.cx},${p.cy}`).join(' ');

                  return (
                    <g>
                      <polyline
                        points={polylineStr}
                        fill="none"
                        stroke="#DC5050"
                        strokeWidth="3"
                        strokeLinecap="round"
                        strokeLinejoin="round"
                      />
                      {points.map((p, i) => (
                        <g key={i}>
                          <circle cx={p.cx} cy={p.cy} r="6" fill="#FFFFFF" stroke="#DC5050" strokeWidth="3" />
                          <text x={p.cx} y={p.cy - 12} textAnchor="middle" fontSize="11" fontWeight="700" fill="var(--text-heading)">
                            {p.ns_per_access.toFixed(2)} ns
                          </text>
                          <text x={p.cx} y="250" textAnchor="middle" fontSize="10" fontWeight="600" fill="var(--text-heading)">
                            Stride {p.stride}
                          </text>
                          <text x={p.cx} y="264" textAnchor="middle" fontSize="9" fill="var(--text-secondary)">
                            ({p.bytes_per_step}B)
                          </text>
                        </g>
                      ))}
                    </g>
                  );
                })()}

                <line x1="60" y1="230" x2="660" y2="230" stroke="#CBD5E1" strokeWidth="1.5" />
              </svg>
            </div>
          </div>
        )}

        {/* ── TAB 3: Metrics Table ────────────────────────────────── */}
        {!isBenchmarking && activeTab === 'table' && stridesData.length > 0 && (
          <div style={{ overflowX: 'auto' }}>
            <table style={{ width: '100%', borderCollapse: 'collapse', fontSize: '0.85rem' }}>
              <thead>
                <tr style={{ background: 'var(--bg-light-blue)', borderBottom: '2px solid var(--border-color)', textAlign: 'left' }}>
                  <th style={{ padding: '0.6rem 0.75rem' }}>Stride Pattern</th>
                  <th style={{ padding: '0.6rem 0.75rem' }}>Jump in Memory</th>
                  <th style={{ padding: '0.6rem 0.75rem' }}>Median Time (ms)</th>
                  <th style={{ padding: '0.6rem 0.75rem' }}>Read Bandwidth (GB/s)</th>
                  <th style={{ padding: '0.6rem 0.75rem' }}>Latency (ns / read)</th>
                  <th style={{ padding: '0.6rem 0.75rem' }}>Relative Slowdown</th>
                </tr>
              </thead>
              <tbody>
                {stridesData.map((s, idx) => (
                  <tr key={s.stride} style={{ borderBottom: '1px solid var(--border-color)', background: idx % 2 === 0 ? '#FAFAFD' : '#FFFFFF' }}>
                    <td style={{ padding: '0.6rem 0.75rem', fontWeight: 600 }}>Stride {s.stride}</td>
                    <td style={{ padding: '0.6rem 0.75rem' }}>{s.bytes_per_step} Bytes {s.bytes_per_step === 64 ? '(1 Cache Line)' : ''}</td>
                    <td style={{ padding: '0.6rem 0.75rem', fontWeight: 700 }}>{s.median_time_ms.toFixed(2)} ms</td>
                    <td style={{ padding: '0.6rem 0.75rem', fontWeight: 700, color: 'var(--color-primary)' }}>{s.bandwidth_gb_per_sec.toFixed(2)} GB/s</td>
                    <td style={{ padding: '0.6rem 0.75rem' }}>{s.ns_per_access.toFixed(2)} ns</td>
                    <td style={{ padding: '0.6rem 0.75rem', fontWeight: 700, color: s.relative_slowdown > 1.2 ? 'var(--color-error)' : 'var(--color-success)' }}>
                      {s.relative_slowdown.toFixed(2)}x
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}

        {!isBenchmarking && stridesData.length === 0 && !benchmarkError && (
          <div style={{ padding: '2rem', textAlign: 'center', color: 'var(--text-secondary)', fontSize: '0.85rem' }}>
            Click <strong>"Run Memory Benchmark"</strong> to measure live cache performance on your CPU.
          </div>
        )}
      </div>

      {/* ── Educational Guide Card ────────────────────────────────── */}
      <div style={{
        background: 'linear-gradient(135deg, #EAF2FF, #EEE9FF)',
        border: '1px solid #D2E3FC',
        borderRadius: '8px',
        padding: '1.25rem',
      }}>
        <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.5rem' }}>
          💡 Understanding Cache Lines & Memory Optimization
        </h4>
        <div style={{ fontSize: '0.85rem', color: 'var(--text-body)', lineHeight: 1.6 }}>
          <p style={{ margin: '0 0 0.5rem' }}>
            In modern computer systems, the CPU calculates numbers thousands of times faster than main RAM can deliver them. To prevent the processor from idling, the hardware uses a hierarchical memory system:
          </p>
          <ul style={{ paddingLeft: '1.25rem', margin: '0 0 0.5rem' }}>
            <li><strong>Cache Line ({hardwareInfo?.cache?.line_size_bytes ?? 64} Bytes):</strong> The CPU never reads a single 8-byte number by itself; it always fetches a contiguous {hardwareInfo?.cache?.line_size_bytes ?? 64}-byte block (8 double-precision numbers at once).</li>
            <li><strong>Spatial Locality:</strong> When an algorithm reads sequentially (Stride 1), all 8 numbers in the cache line are used immediately, giving peak bandwidth.</li>
            <li><strong>Cache Miss Penalty:</strong> When an algorithm skips with large strides (&gt; 64 bytes), 7 out of 8 numbers in each cache line are discarded unused, cutting throughput significantly.</li>
          </ul>
        </div>
      </div>
    </div>
  );
}
