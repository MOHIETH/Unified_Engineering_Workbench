import React, { useState, useEffect } from 'react';
import { checkBackendHealth } from './services/api';
import './styles/App.css';

const SECTIONS = [
  { id: 'geometry', label: 'Geometry', desc: 'CAD & 2D/3D Domain discretization and mesh setup.' },
  { id: 'thermal', label: 'Thermal Analysis', desc: 'C++ steady-state and transient finite-difference thermal solvers.' },
  { id: 'performance', label: 'Performance', desc: 'Multi-threaded solver profiling, concurrency metrics, and speedup analysis.' },
  { id: 'hardware', label: 'Hardware', desc: 'Hardware capability detection, CPU thread pools, and cache optimization.' },
  { id: 'neural_net', label: 'Neural Network', desc: 'Surrogate physics models and AI-assisted thermal prediction.' },
];

export default function App() {
  const [activeSection, setActiveSection] = useState('thermal');
  const [connectionStatus, setConnectionStatus] = useState('loading'); // 'loading' | 'online' | 'offline'
  const [healthData, setHealthData] = useState(null);
  const [errorMessage, setErrorMessage] = useState('');
  const [isChecking, setIsChecking] = useState(false);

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
          {/* Backend Health Diagnostics Card */}
          <section className="card">
            <h2 className="card-title">Backend Connection Status</h2>
            <p className="card-description">
              The React frontend communicates with the native C++17 core engine via a local REST API endpoint (<code>GET /api/health</code>).
            </p>

            {connectionStatus === 'online' && healthData?.data && (
              <div>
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
                    <div className="diagnostic-label">Last Synchronized</div>
                    <div className="diagnostic-value">{healthData.checkedAt}</div>
                  </div>
                </div>

                <div className="alert alert-info">
                  <strong>Status OK:</strong> C++17 computational core is reachable and ready to receive engineering simulation workloads.
                </div>
              </div>
            )}

            {connectionStatus === 'offline' && (
              <div className="alert alert-error">
                <strong>Connection Error:</strong> {errorMessage}
                <div className="instructions-list">
                  <p>To start the C++ backend manually:</p>
                  <ol style={{ marginTop: '0.25rem', paddingLeft: '1.2rem' }}>
                    <li>Open a terminal in the project directory.</li>
                    <li>Compile: <code>g++ -std=c++17 backend/src/main.cpp -Ibackend/include -lws2_32 -o backend/workbench_backend.exe</code></li>
                    <li>Run: <code>.\backend\workbench_backend.exe</code></li>
                    <li>Click <strong>Check Connection</strong> above to retry.</li>
                  </ol>
                </div>
              </div>
            )}

            {connectionStatus === 'loading' && (
              <div className="alert alert-info">
                Probing C++ backend at <code>http://127.0.0.1:8080/api/health</code>...
              </div>
            )}
          </section>

          {/* Active Module Placeholder */}
          <section className="card">
            <h2 className="card-title">{activeMeta.label} Module</h2>
            <p className="card-description">{activeMeta.desc}</p>
            <div className="alert alert-info">
              <strong>Module Status:</strong> Architectural foundation initialized. Numerical computation, domain discretization, and solver algorithms will be implemented in subsequent phases as specified by assignment milestones.
            </div>
          </section>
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
