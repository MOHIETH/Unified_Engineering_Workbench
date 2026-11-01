/**
 * Frontend API Service Layer
 * 
 * Purpose: Handles HTTP communication between the React frontend
 *          and the local C++ backend engine.
 */

const API_BASE = '/api';
const DIRECT_BACKEND_URL = 'http://127.0.0.1:8080/api';

/**
 * Checks the connection status and health of the C++ backend server.
 * Returns structured status with data or human-readable error.
 */
export async function checkBackendHealth() {
  const startTime = performance.now();

  try {
    // Attempt standard endpoint (works through Vite proxy or relative routing)
    let response;
    try {
      response = await fetch(`${API_BASE}/health`, {
        method: 'GET',
        headers: { 'Accept': 'application/json' },
      });
    } catch {
      // Fallback: direct localhost call if proxy is inactive
      response = await fetch(`${DIRECT_BACKEND_URL}/health`, {
        method: 'GET',
        headers: { 'Accept': 'application/json' },
      });
    }

    const latencyMs = Math.round(performance.now() - startTime);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: `Backend returned HTTP ${response.status}: ${response.statusText}`,
        latencyMs,
      };
    }

    const data = await response.json();
    return {
      ok: true,
      status: response.status,
      data,
      latencyMs,
      checkedAt: new Date().toLocaleTimeString(),
    };
  } catch (err) {
    const latencyMs = Math.round(performance.now() - startTime);
    return {
      ok: false,
      error: 'Cannot connect to C++ backend. Please verify that the backend executable is running on port 8080.',
      details: err.message,
      latencyMs,
      checkedAt: new Date().toLocaleTimeString(),
    };
  }
}
