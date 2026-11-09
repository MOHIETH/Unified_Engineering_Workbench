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

/**
 * Uploads an ASCII STL file to the C++ backend for parsing and validation.
 * @param {string} stlContent - The raw text content of the ASCII STL file.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function uploadStlGeometry(stlContent) {
  try {
    let response;
    try {
      response = await fetch(`${API_BASE}/geometry/stl`, {
        method: 'POST',
        headers: {
          'Content-Type': 'text/plain',
          'Accept': 'application/json',
        },
        body: stlContent,
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/geometry/stl`, {
        method: 'POST',
        headers: {
          'Content-Type': 'text/plain',
          'Accept': 'application/json',
        },
        body: stlContent,
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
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
    let response;
    try {
      response = await fetch(`${API_BASE}/geometry/temperature-csv`, {
        method: 'POST',
        headers: {
          'Content-Type': 'text/plain',
          'Accept': 'application/json',
        },
        body: csvContent,
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/geometry/temperature-csv`, {
        method: 'POST',
        headers: {
          'Content-Type': 'text/plain',
          'Accept': 'application/json',
        },
        body: csvContent,
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}

/**
 * Executes the 1D steady-state thermal FEM solver on the C++ backend.
 * @param {object} [params] - Optional physical parameters (length, area, conductivity, heat_generation, t_left, t_right, elements).
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function solveThermalFem(params = {}) {
  try {
    let response;
    const bodyStr = JSON.stringify(params);

    try {
      response = await fetch(`${API_BASE}/thermal/solve`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/thermal/solve`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}

/**
 * Runs the multicore CPU parallel benchmark on the C++ backend.
 * @param {object} [config] - Benchmark parameters (cases, elements, repetitions, warmup_runs, seed, worker_counts).
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function runParallelBenchmark(config = {}) {
  try {
    let response;
    const bodyStr = JSON.stringify(config);

    try {
      response = await fetch(`${API_BASE}/performance/benchmark`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/performance/benchmark`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}

/**
 * Retrieves CPU specs, logical/physical core counts, cache hierarchy, and SIMD features.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function getHardwareInfo() {
  try {
    let response;
    try {
      response = await fetch(`${API_BASE}/hardware/info`, {
        method: 'GET',
        headers: { 'Accept': 'application/json' },
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/hardware/info`, {
        method: 'GET',
        headers: { 'Accept': 'application/json' },
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}

/**
 * Runs the memory access stride benchmark on the C++ backend.
 * @param {object} [config] - Benchmark options (buffer_size_mb, repetitions, warmup_passes, strides).
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function runCacheBenchmark(config = {}) {
  try {
    let response;
    const bodyStr = JSON.stringify(config);

    try {
      response = await fetch(`${API_BASE}/hardware/benchmark`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/hardware/benchmark`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}

/**
 * Retrieves the operational status, readiness, and metrics of the Neural Surrogate.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function getNeuralStatus() {
  try {
    let response;
    try {
      response = await fetch(`${API_BASE}/neural/status`, {
        method: 'GET',
        headers: { 'Accept': 'application/json' },
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/neural/status`, {
        method: 'GET',
        headers: { 'Accept': 'application/json' },
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}

/**
 * Trains the neural network surrogate using on-the-fly generated 1D Thermal FEM solutions.
 * @param {object} [config] - Hyperparameters (epochs, batch_size, learning_rate, train_count, val_count, seed).
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function trainNeuralModel(config = {}) {
  try {
    let response;
    const bodyStr = JSON.stringify(config);

    try {
      response = await fetch(`${API_BASE}/neural/train`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/neural/train`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}

/**
 * Predicts rod temperatures using the trained neural surrogate and compares against FEM solver.
 * @param {object} params - Physical inputs {conductivity, heat_generation, t_left, t_right}.
 * @returns {Promise<{ok: boolean, data?: object, error?: string}>}
 */
export async function predictNeuralModel(params = {}) {
  try {
    let response;
    const bodyStr = JSON.stringify(params);

    try {
      response = await fetch(`${API_BASE}/neural/predict`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}/neural/predict`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Accept': 'application/json',
        },
        body: bodyStr,
      });
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `Server returned HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}


// ---------------------------------------------------------------------------
// Task E: Embedded System Integration Mock Adapter API Service
// ---------------------------------------------------------------------------

/**
 * Generic fetch wrapper with proxy fallback for embedded endpoints.
 */
async function fetchEmbeddedWithFallback(endpoint, options = {}) {
  try {
    let response;
    try {
      response = await fetch(`${API_BASE}${endpoint}`, options);
    } catch {
      response = await fetch(`${DIRECT_BACKEND_URL}${endpoint}`, options);
    }

    const json = await response.json().catch(() => null);

    if (!response.ok) {
      return {
        ok: false,
        status: response.status,
        error: json?.error || `HTTP ${response.status}: ${response.statusText}`,
      };
    }

    return {
      ok: true,
      data: json,
    };
  } catch (err) {
    return {
      ok: false,
      error: `Network error communicating with C++ backend: ${err.message}. Ensure backend is running.`,
    };
  }
}

/**
 * Lists all registered simulated embedded hardware devices (MCU, FPGA, JTAG).
 */
export async function getEmbeddedDevices() {
  return fetchEmbeddedWithFallback('/embedded/devices', {
    method: 'GET',
    headers: { 'Accept': 'application/json' },
  });
}

/**
 * Retrieves details and capabilities of a specific embedded device.
 */
export async function getEmbeddedDevice(id) {
  return fetchEmbeddedWithFallback(`/embedded/devices/${encodeURIComponent(id)}`, {
    method: 'GET',
    headers: { 'Accept': 'application/json' },
  });
}

/**
 * Initiates simulated connection to a target embedded device.
 */
export async function connectEmbeddedDevice(id, options = {}) {
  return fetchEmbeddedWithFallback(`/embedded/devices/${encodeURIComponent(id)}/connect`, {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json',
      'Accept': 'application/json',
    },
    body: JSON.stringify(options),
  });
}

/**
 * Disconnects from a target embedded device.
 */
export async function disconnectEmbeddedDevice(id) {
  return fetchEmbeddedWithFallback(`/embedded/devices/${encodeURIComponent(id)}/disconnect`, {
    method: 'POST',
    headers: { 'Accept': 'application/json' },
  });
}

/**
 * Queries real-time simulated telemetry for a device (voltage, current, temp, packets).
 */
export async function getEmbeddedTelemetry(id) {
  return fetchEmbeddedWithFallback(`/embedded/devices/${encodeURIComponent(id)}/telemetry`, {
    method: 'GET',
    headers: { 'Accept': 'application/json' },
  });
}

/**
 * Injects a controlled hardware fault (CRC error, SWD timeout, undervoltage rail trip).
 */
export async function injectEmbeddedFault(id, faultType, message = '') {
  return fetchEmbeddedWithFallback(`/embedded/devices/${encodeURIComponent(id)}/fault`, {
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
}

/**
 * Recovers an embedded device from fault state back to nominal operation.
 */
export async function recoverEmbeddedFault(id) {
  return fetchEmbeddedWithFallback(`/embedded/devices/${encodeURIComponent(id)}/recover`, {
    method: 'POST',
    headers: { 'Accept': 'application/json' },
  });
}

/**
 * Retrieves full electrical, protocol, and JTAG chain specification for the workbench.
 */
export async function getEmbeddedSpecification() {
  return fetchEmbeddedWithFallback('/embedded/specification', {
    method: 'GET',
    headers: { 'Accept': 'application/json' },
  });
}
