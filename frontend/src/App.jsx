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
      if (e.key === 'Escape' && isSidebarExpanded && window.innerWidth <= 860) {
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

      {/* Mobile backdrop for drawer mode */}
      <div
        className={`sidebar-backdrop ${isSidebarExpanded ? 'active' : ''}`}
        onClick={() => setIsSidebarExpanded(false)}
        aria-hidden="true"
      />

      {/* ── Top Header Bar ─────────────────────────────────────────── */}
      <header className="app-header">
        <div className="header-left">
          {/* Navigation Drawer Toggle Button */}
          <button
            className="sidebar-toggle-btn"
            onClick={() => setIsSidebarExpanded(prev => !prev)}
            title={isSidebarExpanded ? 'Collapse Navigation Sidebar' : 'Open Navigation Sidebar'}
            aria-label={isSidebarExpanded ? 'Collapse Navigation Sidebar' : 'Open Navigation Sidebar'}
          >
            <span className="toggle-icon" aria-hidden="true">{isSidebarExpanded ? '◀' : '☰'}</span>
            <span className="toggle-label">{isSidebarExpanded ? 'Collapse' : 'Modules'}</span>
          </button>

          {/* Module Title & Breadcrumbs */}
          <div className="header-title-block">
            <div className="header-breadcrumbs">
              <span className="breadcrumb-root">Workbench</span>
              <span className="breadcrumb-separator">/</span>
              <h1 className="header-module-name">{activeMeta.label}</h1>
            </div>
            <p className="header-module-desc" title={activeMeta.desc}>{activeMeta.desc}</p>
          </div>
        </div>

        {/* Header Right Meta & System Status */}
        <div className="header-right">
          <span className="app-version-badge" title="Unified Engineering Workbench Release Version">v0.1.0</span>

          {/* C++ Backend Health Status Pill */}
          <div className={`status-pill ${connectionStatus}`} title={`Backend Status: ${connectionStatus}`}>
            <span className="status-dot" />
            <span className="status-label-text">{statusLabel}</span>
          </div>

          {/* Manual Connection Check Button */}
          <button
            className="btn-primary btn-check-conn"
            onClick={handleCheckConnection}
            disabled={isChecking}
            title="Ping C++ REST Backend at http://127.0.0.1:8080/api/health"
          >
            {isChecking ? 'Connecting…' : 'Check Connection'}
          </button>
        </div>
      </header>

      {/* ── Main Body ──────────────────────────────────────────── */}
      <div className="workbench-body">

        {/* Sidebar Navigation */}
        <aside className="nav-sidebar">
          {/* Brand header */}
          <div className="sidebar-brand">
            <div className="brand-badge">
              <span className="brand-logo-glyph">⬡</span>
              <div className="brand-title-wrap">
                <span className="brand-title">Unified Engineering</span>
                <span className="brand-subtitle">Workbench</span>
              </div>
            </div>
            <button
              className="sidebar-close-btn"
              onClick={() => setIsSidebarExpanded(false)}
              title="Collapse Sidebar"
              aria-label="Collapse Sidebar"
            >
              ✕
            </button>
          </div>

          <div className="nav-section-label">MODULES</div>

          <nav className="nav-items-list" aria-label="Workbench Modules">
            {SECTIONS.map((section) => (
              <button
                key={section.id}
                className={`nav-item ${activeSection === section.id ? 'active' : ''}`}
                onClick={() => {
                  setActiveSection(section.id);
                  if (window.innerWidth <= 860) {
                    setIsSidebarExpanded(false);
                  }
                }}
                title={section.desc}
              >
                <span className="nav-item-icon" aria-hidden="true">{section.icon}</span>
                <span className="nav-item-label">{section.label}</span>
              </button>
            ))}
          </nav>
        </aside>

        {/* Content Area */}
        <main className="workbench-content">

          {/* Compact Engine Status & Diagnostics Strip */}
          <section className="engine-status-strip">
            <div className="engine-status-left">
              <span className="engine-badge">
                <span
                  className="engine-status-dot"
                  style={{
                    backgroundColor:
                      connectionStatus === 'online'  ? 'var(--status-online)' :
                      connectionStatus === 'offline' ? 'var(--status-offline)' :
                                                       'var(--status-loading)',
                  }}
                />
                <span className="engine-status-text">
                  REST Engine: {connectionStatus === 'online' ? 'Active (127.0.0.1:8080)' : connectionStatus === 'offline' ? 'Offline' : 'Connecting...'}
                </span>
              </span>

              {connectionStatus === 'online' && healthData?.latencyMs !== undefined && (
                <span className="engine-latency-tag">
                  {healthData.latencyMs} ms
                </span>
              )}
            </div>

            <button
              className="btn-diag-toggle"
              onClick={() => setShowDiagnostics(!showDiagnostics)}
              aria-expanded={showDiagnostics}
              title="Toggle detailed C++ backend engine diagnostic telemetry"
            >
              <span>⚙️ Diagnostics</span>
              <span className="diag-chevron">{showDiagnostics ? '▲' : '▼'}</span>
            </button>
          </section>

          {/* Collapsible Backend Diagnostics Panel */}
          {showDiagnostics && (
            <section className="card diagnostics-panel">
              <h4 className="diagnostics-panel-title">
                Backend REST Engine Health &amp; Runtime Environment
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
            </section>
          )}

          {/* Module-Specific Content */}
          {activeSection === 'geometry' && (
            <section className="card workspace-card">
              {/* Task B Part 1 vs Part 2 Sub-Tab Toggle */}
              <div className="tab-segmented-control">
                <button
                  className={`tab-segment-btn ${geometrySubTab === 'stl' ? 'active' : ''}`}
                  onClick={() => setGeometrySubTab('stl')}
                >
                  <span className="tab-segment-icon">⬡</span>
                  <span>3D ASCII STL Surface Mesh</span>
                </button>
                <button
                  className={`tab-segment-btn ${geometrySubTab === 'temperature' ? 'active' : ''}`}
                  onClick={() => setGeometrySubTab('temperature')}
                >
                  <span className="tab-segment-icon">🌡</span>
                  <span>3D Temperature Point Cloud (CSV)</span>
                </button>
              </div>

              {geometrySubTab === 'stl' ? <GeometryViewer /> : <TemperatureViewer />}
            </section>
          )}

          {activeSection === 'thermal' && (
            <section className="card workspace-card">
              <ThermalAnalysis />
            </section>
          )}

          {activeSection === 'convergence' && (
            <section className="card workspace-card">
              <MeshConvergence />
            </section>
          )}

          {activeSection === 'embedded' && (
            <section className="card workspace-card">
              <EmbeddedHardwareViewer />
            </section>
          )}

          {activeSection === 'performance' && (
            <section className="card workspace-card">
              <PerformanceBenchmark />
            </section>
          )}

          {activeSection === 'hardware' && (
            <section className="card workspace-card">
              <HardwareViewer />
            </section>
          )}

          {activeSection === 'neural_net' && (
            <section className="card workspace-card">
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
