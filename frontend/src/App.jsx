import React, { useState, useEffect } from 'react';
import { checkBackendHealth } from './services/api';
import GeometryViewer from './components/GeometryViewer';
import './styles/App.css';

const SECTIONS = [
  { id: 'geometry', label: 'Geometry', desc: 'CAD & 3D ASCII STL geometry visualization, inspection, and validation.' },
  { id: 'thermal', label: 'Thermal Analysis', desc: 'C++ steady-state and transient finite-difference thermal solvers.' },
  { id: 'performance', label: 'Performance', desc: 'Multi-threaded solver profiling, concurrency metrics, and speedup analysis.' },
  { id: 'hardware', label: 'Hardware', desc: 'Hardware capability detection, CPU thread pools, and cache optimization.' },
  { id: 'neural_net', label: 'Neural Network', desc: 'Surrogate physics models and AI-assisted thermal prediction.' },
];

export default function App() {
  const [activeSection, setActiveSection] = useState('geometry');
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

  // Initial check on mount
  useEffect(() => {
    handleCheckConnection();
  }, []);

  const activeMeta = SECTIONS.find(s => s.id === activeSection) || SECTIONS[0];

  return (
    <div className="workbench-app">
      {/* Top Header */}
      <header className="app-header">
        <div className="header-brand">
          <h1>Unified Engineering Workbench</h1>
          <div className="header-subtitle">PASS Science Works R&D Internship 2026–2027</div>
        </div>

        <div className="header-controls">
          {/* Connection Status Badge */}
          <div className={`status-pill ${connectionStatus}`}>
            <span className="status-dot"></span>
            <span>
              {connectionStatus === 'online' && 'C++ Backend Online'}
              {connectionStatus === 'offline' && 'Backend Offline'}
              {connectionStatus === 'loading' && 'Checking Connection...'}
            </span>
          </div>

          {/* Connection Test Button */}
          <button
            className="btn-primary"
            onClick={handleCheckConnection}
            disabled={isChecking}
          >
            {isChecking ? 'Connecting...' : 'Check Connection'}
          </button>
        </div>
      </header>

      {/* Main Workbench Body */}
      <div className="workbench-body">
        {/* Sidebar Navigation */}
        <aside className="nav-sidebar">
          <div className="nav-sidebar-title">Modules</div>
          {SECTIONS.map((section) => (
            <button
              key={section.id}
              className={`nav-item ${activeSection === section.id ? 'active' : ''}`}
              onClick={() => setActiveSection(section.id)}
            >
              {section.label}
            </button>
          ))}
        </aside>

        {/* Content View */}
        <main className="workbench-content">
          {/* Active Module View */}
          <section className="card">
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.5rem', flexWrap: 'wrap', gap: '0.5rem' }}>
              <div>
                <h2 className="card-title" style={{ marginBottom: '0.2rem' }}>{activeMeta.label} Module</h2>
                <p className="card-description" style={{ marginBottom: 0 }}>{activeMeta.desc}</p>
              </div>

              <button
                className="btn-primary"
                style={{ backgroundColor: 'var(--bg-tertiary)', color: 'var(--text-main)', fontSize: '0.78rem', padding: '0.35rem 0.75rem' }}
                onClick={() => setShowDiagnostics(!showDiagnostics)}
              >
                {showDiagnostics ? '▲ Hide Engine Diagnostics' : '▼ Show Engine Diagnostics'}
              </button>
            </div>

            {/* Collapsible Backend Diagnostics */}
            {showDiagnostics && (
              <div style={{ marginTop: '1rem', borderTop: '1px solid var(--border-color)', paddingTop: '1rem' }}>
                <h3 style={{ fontSize: '0.95rem', marginBottom: '0.5rem', color: 'var(--accent-blue)' }}>Backend REST Engine Status</h3>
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
                    <strong>Backend Offline:</strong> {errorMessage || 'Could not connect to http://127.0.0.1:8080/api/health'}
                  </div>
                )}
              </div>
            )}
          </section>

          {/* Module-Specific Content */}
          {activeSection === 'geometry' ? (
            <section className="card">
              <GeometryViewer />
            </section>
          ) : (
            <section className="card">
              <h2 className="card-title">{activeMeta.label} Simulation</h2>
              <div className="alert alert-info">
                <strong>Status:</strong> Numerical computation and physics solvers for {activeMeta.label} will be implemented in subsequent project phases as planned in the assignment roadmap.
              </div>
            </section>
          )}
        </main>
      </div>

      {/* Footer */}
      <footer className="app-footer">
        <span>Unified Engineering Workbench &copy; 2026</span>
        <span>Environment: Windows x64 | GCC 16.2.0 | C++17 | React 18</span>
      </footer>
    </div>
  );
}
