/**
 * Frontend API Service Layer
 * 
 * Purpose: Handles HTTP communication between the React frontend
 *          and the local C++ backend engine.
 */

const BACKEND_PORT = 8080;

// Resolve API base URL:
// - In Vite development mode ('import.meta.env.DEV'), uses '/api' to leverage Vite's dev proxy.
// - In production/standalone builds (served via static server on port 5173), direct requests to the C++ backend on port 8080.
// - If the app is served directly from port 8080, '/api' is used.
export const API_BASE = (typeof window !== 'undefined' && window.location.port === String(BACKEND_PORT))
  ? '/api'
  : (typeof import.meta !== 'undefined' && import.meta.env && import.meta.env.DEV)
    ? '/api'
    : `http://${(typeof window !== 'undefined' && window.location.hostname) || '127.0.0.1'}:${BACKEND_PORT}/api`;

/**
 * Core API request helper.
 * Validates HTTP status and JSON content-type to prevent HTML/proxy errors.
 *
 * @param {string} endpoint - API path relative to API_BASE (e.g. '/health')
 * @param {RequestInit} [options] - Fetch options (method, headers, body)
 * @returns {Promise<{ok: boolean, status: number, data?: any, error?: string}>}
 */
async function requestApi(endpoint, options = {}) {
  const url = `${API_BASE}${endpoint}`;
  let response;

  try {
    response = await fetch(url, options);
  } catch (err) {
    throw new Error(
      `Cannot connect to C++ backend at ${url}. Please ensure the backend executable is running on port ${BACKEND_PORT}. (${err.message})`
    );
  }

  const contentType = response.headers.get('content-type') || '';
  const isJson = contentType.includes('application/json');

  if (!isJson) {
    throw new Error(
      `Backend at ${url} returned unexpected Content-Type '${contentType}' (HTTP ${response.status}). Expected 'application/json'.`
    );
  }

  const json = await response.json();

  if (!response.ok) {
    return {
      ok: false,
      status: response.status,
      error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      data: json,
    };
  }

  return {
    ok: true,
    status: response.status,
    data: json,
  };
}

/**
 * Checks the connection status and health of the C++ backend server.
 * Returns structured status with data or human-readable error.
 */
export async function checkBackendHealth() {
  const startTime = performance.now();

  try {
    const res = await requestApi('/health', {
      method: 'GET',
      headers: { 'Accept': 'application/json' },
    });

    const latencyMs = Math.round(performance.now() - startTime);

    return {
      ok: res.ok,
      status: res.status,
      data: res.data,
      error: res.error,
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

/**
 * Uploads an ASCII STL file to the C++ backend for parsing and validation.
 * @param {string} stlContent - The raw text content of the ASCII STL file.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function uploadStlGeometry(stlContent) {
  try {
    return await requestApi('/geometry/stl', {
      method: 'POST',
      headers: {
        'Content-Type': 'text/plain',
        'Accept': 'application/json',
      },
      body: stlContent,
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Uploads a temperature point-cloud CSV file to the C++ backend for parsing and validation.
 * @param {string} csvContent - The raw text content of the CSV file.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function uploadTemperatureCsv(csvContent) {
  try {
    return await requestApi('/geometry/temperature-csv', {
      method: 'POST',
      headers: {
        'Content-Type': 'text/plain',
        'Accept': 'application/json',
      },
      body: csvContent,
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Executes the 1D steady-state thermal FEM solver on the C++ backend.
 * @param {object} [params] - Optional physical parameters.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function solveThermalFem(params = {}) {
  try {
    return await requestApi('/thermal/solve', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
      },
      body: JSON.stringify(params),
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Runs the multicore CPU parallel benchmark on the C++ backend.
 * @param {object} [config] - Benchmark parameters.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function runParallelBenchmark(config = {}) {
  try {
    return await requestApi('/performance/benchmark', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
      },
      body: JSON.stringify(config),
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Retrieves CPU specs, logical/physical core counts, cache hierarchy, and SIMD features.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function getHardwareInfo() {
  try {
    return await requestApi('/hardware/info', {
      method: 'GET',
      headers: { 'Accept': 'application/json' },
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Runs the memory access stride benchmark on the C++ backend.
 * @param {object} [config] - Benchmark options.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function runCacheBenchmark(config = {}) {
  try {
    return await requestApi('/hardware/benchmark', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
      },
      body: JSON.stringify(config),
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Retrieves the operational status, readiness, and metrics of the Neural Surrogate.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function getNeuralStatus() {
  try {
    return await requestApi('/neural/status', {
      method: 'GET',
      headers: { 'Accept': 'application/json' },
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Trains the neural network surrogate using on-the-fly generated 1D Thermal FEM solutions.
 * @param {object} [config] - Hyperparameters.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function trainNeuralModel(config = {}) {
  try {
    return await requestApi('/neural/train', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
      },
      body: JSON.stringify(config),
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Predicts rod temperatures using the trained neural surrogate and compares against FEM solver.
 * @param {object} params - Physical inputs.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function predictNeuralModel(params = {}) {
  try {
    return await requestApi('/neural/predict', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
      },
      body: JSON.stringify(params),
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

// ---------------------------------------------------------------------------
// Task E: Embedded System Integration Mock Adapter API Service
// ---------------------------------------------------------------------------

/**
 * Lists all registered simulated embedded hardware devices (MCU, FPGA, JTAG).
 */
export async function getEmbeddedDevices() {
  try {
    return await requestApi('/embedded/devices', {
      method: 'GET',
      headers: { 'Accept': 'application/json' },
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Retrieves details and capabilities of a specific embedded device.
 */
export async function getEmbeddedDevice(id) {
  try {
    return await requestApi(`/embedded/devices/${encodeURIComponent(id)}`, {
      method: 'GET',
      headers: { 'Accept': 'application/json' },
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Initiates simulated connection to a target embedded device.
 */
export async function connectEmbeddedDevice(id, options = {}) {
  try {
    return await requestApi(`/embedded/devices/${encodeURIComponent(id)}/connect`, {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
      },
      body: JSON.stringify(options),
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Disconnects from a target embedded device.
 */
export async function disconnectEmbeddedDevice(id) {
  try {
    return await requestApi(`/embedded/devices/${encodeURIComponent(id)}/disconnect`, {
      method: 'POST',
      headers: { 'Accept': 'application/json' },
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Queries real-time simulated telemetry for a device (voltage, current, temp, packets).
 */
export async function getEmbeddedTelemetry(id) {
  try {
    return await requestApi(`/embedded/devices/${encodeURIComponent(id)}/telemetry`, {
      method: 'GET',
      headers: { 'Accept': 'application/json' },
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Injects a controlled hardware fault (CRC error, SWD timeout, undervoltage rail trip).
 */
export async function injectEmbeddedFault(id, faultType, message = '') {
  try {
    return await requestApi(`/embedded/devices/${encodeURIComponent(id)}/fault`, {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
      },
      body: JSON.stringify({
        fault_type: faultType,
        message: message,
      }),
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Recovers an embedded device from fault state back to nominal operation.
 */
export async function recoverEmbeddedFault(id) {
  try {
    return await requestApi(`/embedded/devices/${encodeURIComponent(id)}/recover`, {
      method: 'POST',
      headers: { 'Accept': 'application/json' },
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Retrieves full electrical, protocol, and JTAG chain specification for the workbench.
 */
export async function getEmbeddedSpecification() {
  try {
    return await requestApi('/embedded/specification', {
      method: 'GET',
      headers: { 'Accept': 'application/json' },
    });
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}`,
    };
  }
}

/**
 * Executes the native C++ one-sample scalar backpropagation benchmark (Task F).
 * Endpoint: POST /api/neural/scalar-backprop
 *
 * @param {object} [config] - Parameters {x, y, initial_w, initial_b, initial_v, initial_c, learning_rate, epsilon, tolerance, total_updates}
 * @returns {Promise<{ok: boolean, data?: object, error?: string, source?: string}>}
 */
export async function runScalarBackpropagation(config = {}) {
  try {
    const res = await requestApi('/neural/scalar-backprop', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
      },
      body: JSON.stringify(config),
    });

    if (res.ok) {
      return {
        ...res,
        source: 'cpp_backend',
      };
    }
    return res;
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running on port 8080.`,
    };
  }
}
