import React, { useState, useEffect } from 'react';
import { checkBackendHealth } from './services/api';
import GeometryViewer from './components/GeometryViewer';
import TemperatureViewer from './components/TemperatureViewer';
import ThermalAnalysis from './components/ThermalAnalysis';
import MeshConvergence from './components/MeshConvergence';
import EmbeddedHardwareViewer from './components/EmbeddedHardwareViewer';
import PerformanceBenchmark from './components/PerformanceBenchmark';
import HardwareViewer from './components/HardwareViewer';
import NeuralSurrogateViewer from './components/NeuralSurrogateViewer';
import './styles/App.css';

// Nav icons using plain Unicode characters — no extra library needed
const SECTIONS = [
  { id: 'geometry',    label: 'Geometry',                 icon: '⬡', desc: 'CAD & 3D ASCII STL geometry visualization, inspection, and CSV temperature mapping.' },
  { id: 'thermal',     label: 'Thermal FEA Solver',       icon: '🌡', desc: '1D steady-state thermal finite element analysis, boundary conditions, and solution.' },
  { id: 'convergence', label: 'Mesh Convergence',         icon: '📈', desc: 'ASME V&V 20 grid refinement study (10, 20, 40, 80 elements), error convergence, and order p.' },
  { id: 'embedded',    label: 'Embedded Hardware',        icon: '⚡', desc: 'Simulated STM32H7 MCU, Artix-7 FPGA, FTDI JTAG TAP controller telemetry and fault injection.' },
  { id: 'performance', label: 'Parallel Benchmark',       icon: '⏱', desc: 'Multi-threaded solver profiling, concurrency metrics, Amdahl\'s law, and speedup analysis.' },
  { id: 'hardware',    label: 'Hardware & Cache',         icon: '🖥', desc: 'Host CPU architecture detection, thread topology, and L1/L2/L3 memory stride benchmarks.' },
  { id: 'neural_net',  label: 'Neural Network Surrogate', icon: '◎', desc: 'Physics surrogate MLP models and analytical backpropagation benchmark verification.' },
];

export default function App() {
  const [activeSection, setActiveSection] = useState('geometry');
  const [geometrySubTab, setGeometrySubTab] = useState('stl'); // 'stl' | 'temperature'
  const [connectionStatus, setConnectionStatus] = useState('loading'); // 'loading' | 'online' | 'offline'
  const [healthData, setHealthData] = useState(null);
  const [errorMessage, setErrorMessage] = useState('');
  const [isChecking, setIsChecking] = useState(false);
  const [showDiagnostics, setShowDiagnostics] = useState(false);

  // Sidebar state with localStorage persistence (expanded by default on desktop)
  const [isSidebarExpanded, setIsSidebarExpanded] = useState(() => {
    try {
      const saved = localStorage.getItem('sidebar_expanded');
      return saved !== null ? JSON.parse(saved) : true;
    } catch {
      return true;
    }
  });

  // Persist sidebar state
  useEffect(() => {
    try {
      localStorage.setItem('sidebar_expanded', JSON.stringify(isSidebarExpanded));
    } catch {
      // Ignore storage errors in private browsing
    }
  }, [isSidebarExpanded]);

  // Handle Escape key to close expanded sidebar drawer on small screens
  useEffect(() => {
    const handleKeyDown = (e) => {
      if (e.key === 'Escape' && isSidebarExpanded && window.innerWidth <= 720) {
        setIsSidebarExpanded(false);
      }
    };
    window.addEventListener('keydown', handleKeyDown);
    return () => window.removeEventListener('keydown', handleKeyDown);
  }, [isSidebarExpanded]);

  // Health check function
  const handleCheckConnection = async () => {
    setIsChecking(true);
    setConnectionStatus('loading');
    setErrorMessage('');

    const result = await checkBackendHealth();

    if (result.ok) {
      setConnectionStatus('online');
      setHealthData(result);
      setErrorMessage('');
    } else {
      setConnectionStatus('offline');
      setHealthData(result);
      setErrorMessage(result.error);
    }
    setIsChecking(false);
  };

  // Initial health check on mount
  useEffect(() => {
    handleCheckConnection();
  }, []);

  const activeMeta = SECTIONS.find(s => s.id === activeSection) || SECTIONS[0];

  const statusLabel =
    connectionStatus === 'online'  ? 'C++ Backend Online' :
    connectionStatus === 'offline' ? 'Backend Offline'    :
                                     'Checking…';

  return (
    <div className={`workbench-app ${isSidebarExpanded ? 'sidebar-expanded' : 'sidebar-collapsed'}`}>

      {/* Invisible hover/click trigger area along the far-left edge */}
      <div
        className="sidebar-edge-trigger"
        onClick={() => setIsSidebarExpanded((prev) => !prev)}
        aria-label={isSidebarExpanded ? 'Close navigation sidebar' : 'Open navigation sidebar'}
        role="button"
        tabIndex={0}
        onKeyDown={(e) => {
          if (e.key === 'Enter' || e.key === ' ') {
            e.preventDefault();
            setIsSidebarExpanded((prev) => !prev);
          }
        }}
      />

      {/* Mobile backdrop for drawer mode */}
      <div
        className={`sidebar-backdrop ${isSidebarExpanded ? 'active' : ''}`}
        onClick={() => setIsSidebarExpanded(false)}
        aria-hidden="true"
      />

      {/* ── Top Header ─────────────────────────────────────────── */}
      <header className="app-header">
        <div className="header-module-info" style={{ display: 'flex', alignItems: 'center', gap: '0.75rem' }}>
          {!isSidebarExpanded && (
            <button
              onClick={() => setIsSidebarExpanded(true)}
              title="Expand Sidebar"
              style={{
                background: 'var(--bg-light-blue)',
                border: '1px solid #D0E1FD',
                borderRadius: '6px',
                padding: '0.35rem 0.65rem',
                cursor: 'pointer',
                fontSize: '0.8rem',
                color: 'var(--color-primary)',
                fontWeight: 600,
              }}
            >
              ▶ Modules
            </button>
          )}
          <div>
            <h2 className="header-module-name">{activeMeta.label}</h2>
            <p className="header-module-desc">{activeMeta.desc}</p>
          </div>
        </div>

        <div className="header-meta">
          <span className="app-version">v0.1.0</span>

          {/* Backend status indicator */}
          <div className={`status-pill ${connectionStatus}`}>
            <span className="status-dot" />
            <span>{statusLabel}</span>
          </div>

          {/* Manual re-check button */}
          <button
            className="btn-primary"
            onClick={handleCheckConnection}
            disabled={isChecking}
          >
            {isChecking ? 'Connecting…' : 'Check Connection'}
          </button>
        </div>
      </header>

      {/* ── Main Body ──────────────────────────────────────────── */}
      <div className="workbench-body">

        {/* Sidebar Navigation */}
        <aside className="nav-sidebar">
          {/* Brand block */}
          <div className="sidebar-brand" style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'flex-start' }}>
            <div>
              <span className="sidebar-brand-line1">Unified Engineering</span>
              <span className="sidebar-brand-line2">Workbench</span>
            </div>
            <button
              onClick={() => setIsSidebarExpanded(!isSidebarExpanded)}
              title={isSidebarExpanded ? 'Collapse Sidebar' : 'Expand Sidebar'}
              style={{
                background: 'transparent',
                border: 'none',
                cursor: 'pointer',
                fontSize: '0.85rem',
                color: 'var(--text-secondary)',
                padding: '0.2rem 0.4rem',
                borderRadius: '4px',
              }}
            >
              ◀
            </button>
          </div>

          <div className="nav-section-label">Modules</div>

          {SECTIONS.map((section) => (
            <button
              key={section.id}
              className={`nav-item ${activeSection === section.id ? 'active' : ''}`}
              onClick={() => {
                setActiveSection(section.id);
                if (window.innerWidth <= 720) {
                  setIsSidebarExpanded(false);
                }
              }}
              title={section.desc}
            >
              <span className="nav-item-icon" aria-hidden="true">{section.icon}</span>
              <span className="nav-item-label">{section.label}</span>
            </button>
          ))}
        </aside>

        {/* Content Area */}
        <main className="workbench-content">

          {/* Engine Diagnostics card (collapsible) */}
          <section className="card">
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', flexWrap: 'wrap', gap: '0.5rem' }}>
              <div>
                <h3 className="card-title" style={{ marginBottom: '0.15rem' }}>
                  {activeMeta.label} Module
                </h3>
                <p className="card-description" style={{ marginBottom: 0 }}>
                  {activeMeta.desc}
                </p>
              </div>

              <button
                className="btn-diag-toggle"
                onClick={() => setShowDiagnostics(!showDiagnostics)}
              >
                {showDiagnostics ? '▲ Hide Diagnostics' : '▼ Engine Diagnostics'}
              </button>
            </div>

            {/* Collapsible Backend Diagnostics */}
            {showDiagnostics && (
              <div style={{ marginTop: '1rem', borderTop: '1px solid var(--border-color)', paddingTop: '1rem' }}>
                <h4 style={{ fontSize: '0.85rem', fontWeight: 700, marginBottom: '0.5rem', color: 'var(--color-primary)' }}>
                  Backend REST Engine Status
                </h4>

                {connectionStatus === 'online' && healthData?.data && (
                  <div className="diagnostic-grid">
                    <div className="diagnostic-item">
                      <div className="diagnostic-label">Service</div>
                      <div className="diagnostic-value">{healthData.data.service}</div>
                    </div>
                    <div className="diagnostic-item">
                      <div className="diagnostic-label">Engine Version</div>
                      <div className="diagnostic-value">v{healthData.data.version}</div>
                    </div>
                    <div className="diagnostic-item">
                      <div className="diagnostic-label">C++ Standard</div>
                      <div className="diagnostic-value">C++{healthData.data.cpp_standard}</div>
                    </div>
                    <div className="diagnostic-item">
                      <div className="diagnostic-label">Compiler</div>
                      <div className="diagnostic-value">{healthData.data.compiler}</div>
                    </div>
                    <div className="diagnostic-item">
                      <div className="diagnostic-label">Latency</div>
                      <div className="diagnostic-value">{healthData.latencyMs} ms</div>
                    </div>
                    <div className="diagnostic-item">
                      <div className="diagnostic-label">Last Checked</div>
                      <div className="diagnostic-value">{healthData.checkedAt}</div>
                    </div>
                  </div>
                )}

                {connectionStatus === 'offline' && (
                  <div className="alert alert-error">
                    <strong>Backend Offline:</strong>{' '}
                    {errorMessage || 'Could not connect to http://127.0.0.1:8080/api/health'}
                  </div>
                )}

                {connectionStatus === 'loading' && (
                  <div className="alert alert-info">Checking C++ backend…</div>
                )}
              </div>
            )}
          </section>

          {/* Module-Specific Content */}
          {activeSection === 'geometry' && (
            <section className="card">
              {/* Task B Part 1 vs Part 2 Sub-Tab Toggle */}
              <div style={{
                display: 'flex',
                gap: '0.6rem',
                marginBottom: '1.25rem',
                paddingBottom: '0.85rem',
                borderBottom: '1px solid var(--border-color)',
                flexWrap: 'wrap',
              }}>
                <button
                  className={geometrySubTab === 'stl' ? 'btn-primary' : 'btn-secondary'}
                  onClick={() => setGeometrySubTab('stl')}
                >
                  ⬡ 3D ASCII STL Surface Mesh
                </button>
                <button
                  className={geometrySubTab === 'temperature' ? 'btn-primary' : 'btn-secondary'}
                  onClick={() => setGeometrySubTab('temperature')}
                >
                  🌡 3D Temperature Point Cloud (CSV)
                </button>
              </div>

              {geometrySubTab === 'stl' ? <GeometryViewer /> : <TemperatureViewer />}
            </section>
          )}

          {activeSection === 'thermal' && (
            <section className="card">
              <ThermalAnalysis />
            </section>
          )}

          {activeSection === 'convergence' && (
            <section className="card">
              <MeshConvergence />
            </section>
          )}

          {activeSection === 'embedded' && (
            <section className="card">
              <EmbeddedHardwareViewer />
            </section>
          )}

          {activeSection === 'performance' && (
            <section className="card">
              <PerformanceBenchmark />
            </section>
          )}

          {activeSection === 'hardware' && (
            <section className="card">
              <HardwareViewer />
            </section>
          )}

          {activeSection === 'neural_net' && (
            <section className="card">
              <NeuralSurrogateViewer />
            </section>
          )}
        </main>
      </div>

      {/* ── Footer ─────────────────────────────────────────────── */}
      <footer className="app-footer">
        <span>Unified Engineering Workbench &copy; 2026</span>
        <span>Windows x64 · GCC 16.2.0 · C++17 · React 18</span>
      </footer>
    </div>
  );
}
