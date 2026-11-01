import React, { useState, useEffect } from 'react';
import { checkBackendHealth } from './services/api';
import GeometryViewer from './components/GeometryViewer';
import TemperatureViewer from './components/TemperatureViewer';
import './styles/App.css';

// Nav icons using plain Unicode characters — no extra library needed
const SECTIONS = [
  { id: 'geometry',    label: 'Geometry',        icon: '⬡', desc: 'CAD & 3D ASCII STL geometry visualization, inspection, and validation.' },
  { id: 'thermal',     label: 'Thermal Analysis', icon: '🌡', desc: 'Temperature point-cloud inspection and C++ thermal analysis.' },
  { id: 'performance', label: 'Performance',      icon: '⚡', desc: 'Multi-threaded solver profiling, concurrency metrics, and speedup analysis.' },
  { id: 'hardware',    label: 'Hardware',         icon: '🖥', desc: 'Hardware capability detection, CPU thread pools, and cache optimization.' },
  { id: 'neural_net',  label: 'Neural Network',   icon: '◎', desc: 'Surrogate physics models and AI-assisted thermal prediction.' },
];

export default function App() {
  const [activeSection, setActiveSection] = useState('geometry');
  const [geometrySubTab, setGeometrySubTab] = useState('stl'); // 'stl' | 'temperature'
  const [connectionStatus, setConnectionStatus] = useState('loading'); // 'loading' | 'online' | 'offline'
  const [healthData, setHealthData] = useState(null);
  const [errorMessage, setErrorMessage] = useState('');
  const [isChecking, setIsChecking] = useState(false);
  const [showDiagnostics, setShowDiagnostics] = useState(false);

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
    <div className="workbench-app">

      {/* ── Top Header ─────────────────────────────────────────── */}
      <header className="app-header">
        <div className="header-module-info">
          <h2 className="header-module-name">{activeMeta.label}</h2>
          <p className="header-module-desc">{activeMeta.desc}</p>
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
          <div className="sidebar-brand">
            <span className="sidebar-brand-line1">Unified Engineering</span>
            <span className="sidebar-brand-line2">Workbench</span>
          </div>

          <div className="nav-section-label">Modules</div>

          {SECTIONS.map((section) => (
            <button
              key={section.id}
              className={`nav-item ${activeSection === section.id ? 'active' : ''}`}
              onClick={() => setActiveSection(section.id)}
              title={section.desc}
            >
              <span className="nav-item-icon">{section.icon}</span>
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
              <div style={{ marginBottom: '1.25rem' }}>
                <h3 className="card-title">Temperature Field & Point Cloud Inspection</h3>
                <p className="card-description" style={{ marginBottom: 0 }}>
                  Inspect spatial temperature distributions parsed and validated in real time by the C++17 backend.
                </p>
              </div>
              <TemperatureViewer />
            </section>
          )}

          {activeSection !== 'geometry' && activeSection !== 'thermal' && (
            <section className="card">
              <h3 className="card-title">{activeMeta.label} Simulation</h3>
              <div className="alert alert-info">
                <strong>Status:</strong> Numerical computation and physics solvers for{' '}
                {activeMeta.label} will be implemented in subsequent project phases as
                planned in the assignment roadmap.
              </div>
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
