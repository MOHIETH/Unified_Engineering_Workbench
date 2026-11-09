import React, { useState, useEffect, useRef } from 'react';
import {
  getEmbeddedDevices,
  getEmbeddedDevice,
  connectEmbeddedDevice,
  disconnectEmbeddedDevice,
  getEmbeddedTelemetry,
  injectEmbeddedFault,
  recoverEmbeddedFault,
  getEmbeddedSpecification,
} from '../services/api';

export default function EmbeddedHardwareViewer() {
  const [devices, setDevices] = useState([]);
  const [selectedDeviceId, setSelectedDeviceId] = useState('mcu-stm32h7');
  const [deviceDetail, setDeviceDetail] = useState(null);
  const [telemetry, setTelemetry] = useState(null);
  const [specification, setSpecification] = useState(null);

  const [isLoading, setIsLoading] = useState(false);
  const [actionLoading, setActionLoading] = useState(false);
  const [statusMessage, setStatusMessage] = useState('');
  const [errorMessage, setErrorMessage] = useState('');

  // Auto-polling state
  const [autoPoll, setAutoPoll] = useState(true);
  const pollTimerRef = useRef(null);

  // Fault injection state
  const [faultType, setFaultType] = useState('crc');
  const [faultMsg, setFaultMsg] = useState('Checksum mismatch on SWD packet frame 0x4B2');

  // Active view tab
  const [activeTab, setActiveTab] = useState('telemetry'); // 'telemetry' | 'capabilities' | 'faults' | 'spec'

  // Fetch initial device list and workbench spec
  useEffect(() => {
    fetchInitialData();
    return () => {
      if (pollTimerRef.current) clearInterval(pollTimerRef.current);
    };
  }, []);

  // When selected device changes, load its details and telemetry
  useEffect(() => {
    if (selectedDeviceId) {
      loadDeviceDetail(selectedDeviceId);
      loadTelemetry(selectedDeviceId);
    }
  }, [selectedDeviceId]);

  // Handle telemetry auto-polling
  useEffect(() => {
    if (pollTimerRef.current) clearInterval(pollTimerRef.current);

    if (autoPoll && selectedDeviceId) {
      pollTimerRef.current = setInterval(() => {
        loadTelemetry(selectedDeviceId, false);
      }, 1500);
    }

    return () => {
      if (pollTimerRef.current) clearInterval(pollTimerRef.current);
    };
  }, [autoPoll, selectedDeviceId]);

  const fetchInitialData = async () => {
    setIsLoading(true);
    setErrorMessage('');

    try {
      const [devRes, specRes] = await Promise.all([
        getEmbeddedDevices(),
        getEmbeddedSpecification(),
      ]);

      if (devRes.ok && devRes.data && devRes.data.devices) {
        setDevices(devRes.data.devices);
        if (devRes.data.devices.length > 0 && !selectedDeviceId) {
          setSelectedDeviceId(devRes.data.devices[0].id);
        }
      } else {
        setErrorMessage(devRes.error || 'Failed to list embedded devices from backend.');
      }

      if (specRes.ok && specRes.data) {
        setSpecification(specRes.data);
      }
    } catch (err) {
      setErrorMessage(`Network error fetching embedded data: ${err.message}`);
    } finally {
      setIsLoading(false);
    }
  };

  const loadDeviceDetail = async (id) => {
    const res = await getEmbeddedDevice(id);
    if (res.ok && res.data) {
      setDeviceDetail(res.data);
    }
  };

  const loadTelemetry = async (id, showSpinner = false) => {
    if (showSpinner) setActionLoading(true);
    const res = await getEmbeddedTelemetry(id);
    if (res.ok && res.data) {
      setTelemetry(res.data);
    }
    if (showSpinner) setActionLoading(false);
  };

  const handleConnect = async () => {
    if (!selectedDeviceId) return;
    setActionLoading(true);
    setStatusMessage('');
    setErrorMessage('');

    const res = await connectEmbeddedDevice(selectedDeviceId, {
      baud_rate: 115200,
      jtag_clock_khz: 10000,
    });

    if (res.ok && res.data) {
      setStatusMessage(`Device ${selectedDeviceId} connected successfully [SIMULATED].`);
      await loadDeviceDetail(selectedDeviceId);
      await loadTelemetry(selectedDeviceId);
    } else {
      setErrorMessage(res.error || 'Failed to connect to device.');
    }
    setActionLoading(false);
  };

  const handleDisconnect = async () => {
    if (!selectedDeviceId) return;
    setActionLoading(true);
    setStatusMessage('');
    setErrorMessage('');

    const res = await disconnectEmbeddedDevice(selectedDeviceId);
    if (res.ok && res.data) {
      setStatusMessage(`Device ${selectedDeviceId} disconnected [SIMULATED].`);
      await loadDeviceDetail(selectedDeviceId);
      await loadTelemetry(selectedDeviceId);
    } else {
      setErrorMessage(res.error || 'Failed to disconnect device.');
    }
    setActionLoading(false);
  };

  const handleInjectFault = async () => {
    if (!selectedDeviceId) return;
    setActionLoading(true);
    setStatusMessage('');
    setErrorMessage('');

    const res = await injectEmbeddedFault(selectedDeviceId, faultType, faultMsg);
    if (res.ok && res.data) {
      setStatusMessage(`Fault [${faultType.toUpperCase()}] injected successfully into ${selectedDeviceId} [SIMULATED].`);
      await loadDeviceDetail(selectedDeviceId);
      await loadTelemetry(selectedDeviceId);
    } else {
      setErrorMessage(res.error || 'Failed to inject fault.');
    }
    setActionLoading(false);
  };

  const handleRecover = async () => {
    if (!selectedDeviceId) return;
    setActionLoading(true);
    setStatusMessage('');
    setErrorMessage('');

    const res = await recoverEmbeddedFault(selectedDeviceId);
    if (res.ok && res.data) {
      setStatusMessage(`Device ${selectedDeviceId} fault cleared and link recovered [SIMULATED].`);
      await loadDeviceDetail(selectedDeviceId);
      await loadTelemetry(selectedDeviceId);
    } else {
      setErrorMessage(res.error || 'Failed to recover device.');
    }
    setActionLoading(false);
  };

  const handleExportCsv = () => {
    if (!telemetry) return;
    const headers = ['Device_ID', 'Timestamp', 'Voltage_V', 'Current_mA', 'Temp_C', 'TX_Packets', 'RX_Packets', 'Errors', 'Link_Status', 'Simulation_Mode'];
    const row = [
      selectedDeviceId,
      new Date().toISOString(),
      telemetry.voltage_v?.toFixed(3),
      telemetry.current_ma?.toFixed(2),
      telemetry.temperature_c?.toFixed(1),
      telemetry.tx_packets,
      telemetry.rx_packets,
      telemetry.error_count,
      telemetry.link_status,
      'SIMULATED_MOCK_ADAPTER',
    ];
    const csv = [headers.join(','), row.join(',')].join('\n');
    const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = `embedded_telemetry_${selectedDeviceId}_${Date.now()}.csv`;
    link.click();
    URL.revokeObjectURL(url);
  };

  const currentDevState = deviceDetail?.device?.state || 'DISCONNECTED';
  const isConnected = currentDevState === 'CONNECTED';
  const isFault = currentDevState === 'FAULT' || telemetry?.link_status === 'FAULT' || telemetry?.link_status === 'TIMEOUT';

  return (
    <div>
      {/* Simulation Compliance Banner */}
      <div style={{
        background: '#FFF8E6',
        border: '1px solid #FFE082',
        borderRadius: '8px',
        padding: '0.85rem 1.15rem',
        marginBottom: '1.25rem',
        display: 'flex',
        alignItems: 'center',
        justifyContent: 'space-between',
        gap: '1rem',
        flexWrap: 'wrap',
      }}>
        <div style={{ display: 'flex', alignItems: 'center', gap: '0.6rem' }}>
          <span style={{
            background: '#F0A500',
            color: '#FFFFFF',
            fontWeight: 800,
            fontSize: '0.7rem',
            padding: '0.2rem 0.5rem',
            borderRadius: '4px',
            letterSpacing: '0.04em',
          }}>
            SIMULATED HARDWARE
          </span>
          <span style={{ fontSize: '0.85rem', color: '#7D5A00', fontWeight: 600 }}>
            Mock Target Adapter Layer (PASS Science Works Task E)
          </span>
        </div>
        <span style={{ fontSize: '0.775rem', color: '#997300' }}>
          No physical target board or debugger attached · Safe sandboxed C++ simulation
        </span>
      </div>

      {/* Module Title and Actions */}
      <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '1.25rem', flexWrap: 'wrap', gap: '0.75rem' }}>
        <div>
          <h2 style={{ fontSize: '1.25rem', fontWeight: 700, color: 'var(--text-heading)', margin: 0 }}>
            Embedded Hardware &amp; JTAG Instrumentation
          </h2>
          <p style={{ fontSize: '0.825rem', color: 'var(--text-secondary)', marginTop: '0.25rem', marginBottom: 0 }}>
            Simulates MCU, FPGA, and FTDI JTAG TAP controller interfaces, electrical rails, and fault injection.
          </p>
        </div>

        <div style={{ display: 'flex', gap: '0.5rem', alignItems: 'center', flexWrap: 'wrap' }}>
          <label style={{ display: 'flex', alignItems: 'center', gap: '0.4rem', fontSize: '0.8rem', color: 'var(--text-heading)', cursor: 'pointer', marginRight: '0.5rem' }}>
            <input
              type="checkbox"
              checked={autoPoll}
              onChange={(e) => setAutoPoll(e.target.checked)}
            />
            Live Polling (1.5s)
          </label>
          <button
            className="btn-secondary"
            onClick={handleExportCsv}
            disabled={!telemetry}
            style={{ fontSize: '0.8rem', padding: '0.4rem 0.75rem' }}
          >
            📥 Export Telemetry CSV
          </button>
          <button
            className="btn-secondary"
            onClick={() => loadTelemetry(selectedDeviceId, true)}
            disabled={actionLoading}
            style={{ fontSize: '0.8rem', padding: '0.4rem 0.75rem' }}
          >
            🔄 Refresh
          </button>
        </div>
      </div>

      {/* Status Notifications */}
      {errorMessage && (
        <div className="alert alert-error" style={{ marginBottom: '1rem' }}>
          <strong>Error:</strong> {errorMessage}
        </div>
      )}
      {statusMessage && (
        <div className="alert alert-success" style={{ marginBottom: '1rem' }}>
          <strong>Notice:</strong> {statusMessage}
        </div>
      )}

      {/* Target Device Selector Cards */}
      <div style={{ display: 'grid', gridTemplateColumns: 'repeat(auto-fit, minmax(240px, 1fr))', gap: '1rem', marginBottom: '1.25rem' }}>
        {devices.map((dev) => {
          const isSel = dev.id === selectedDeviceId;
          const isDevConnected = dev.state === 'CONNECTED';
          const isDevFault = dev.state === 'FAULT';

          let stateColor = '#718096';
          if (isDevConnected) stateColor = '#16A36A';
          if (isDevFault) stateColor = '#DC5050';

          return (
            <div
              key={dev.id}
              onClick={() => setSelectedDeviceId(dev.id)}
              style={{
                background: isSel ? 'var(--bg-light-blue)' : '#FFFFFF',
                border: isSel ? '2px solid var(--color-primary)' : '1px solid var(--border-color)',
                borderRadius: '8px',
                padding: '1rem',
                cursor: 'pointer',
                transition: 'all 0.15s ease',
              }}
            >
              <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.5rem' }}>
                <span style={{ fontSize: '0.75rem', fontWeight: 700, color: 'var(--text-secondary)', textTransform: 'uppercase' }}>
                  {dev.type}
                </span>
                <span style={{
                  fontSize: '0.7rem',
                  fontWeight: 700,
                  color: stateColor,
                  background: isDevConnected ? '#E6F4EA' : isDevFault ? '#FCE8E6' : '#F1F3F4',
                  padding: '0.15rem 0.5rem',
                  borderRadius: '12px',
                }}>
                  {dev.state}
                </span>
              </div>
              <h4 style={{ margin: 0, fontSize: '0.95rem', fontWeight: 600, color: 'var(--text-heading)' }}>
                {dev.name}
              </h4>
              <p style={{ margin: '0.25rem 0 0.5rem 0', fontSize: '0.775rem', color: 'var(--text-secondary)' }}>
                Target IC: <strong>{dev.target_ic}</strong>
              </p>
              <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', display: 'flex', justifyContent: 'space-between' }}>
                <span>ID: {dev.id}</span>
                <span style={{ color: 'var(--color-primary)', fontWeight: 600 }}>{isSel ? '● Active' : 'Select →'}</span>
              </div>
            </div>
          );
        })}
      </div>

      {/* Device Command Strip */}
      <div style={{
        background: 'var(--bg-surface)',
        border: '1px solid var(--border-color)',
        borderRadius: '8px',
        padding: '0.85rem 1.15rem',
        marginBottom: '1.25rem',
        display: 'flex',
        justifyContent: 'space-between',
        alignItems: 'center',
        flexWrap: 'wrap',
        gap: '0.75rem',
      }}>
        <div style={{ display: 'flex', alignItems: 'center', gap: '0.75rem' }}>
          <span style={{ fontSize: '0.85rem', fontWeight: 600, color: 'var(--text-heading)' }}>
            Target State:
          </span>
          <span style={{
            fontSize: '0.8rem',
            fontWeight: 700,
            padding: '0.25rem 0.75rem',
            borderRadius: '9999px',
            background: isConnected ? '#E6F4EA' : isFault ? '#FCE8E6' : '#F1F3F4',
            color: isConnected ? '#16A36A' : isFault ? '#DC5050' : '#718096',
          }}>
            ● {currentDevState}
          </span>
          {deviceDetail?.device?.last_error && (
            <span style={{ fontSize: '0.775rem', color: '#DC5050', fontStyle: 'italic' }}>
              ({deviceDetail.device.last_error})
            </span>
          )}
        </div>

        <div style={{ display: 'flex', gap: '0.5rem' }}>
          {!isConnected ? (
            <button
              className="btn-primary"
              onClick={handleConnect}
              disabled={actionLoading}
              style={{ fontSize: '0.8rem', padding: '0.4rem 0.9rem' }}
            >
              {actionLoading ? 'Connecting…' : '⚡ Connect Target [SIMULATED]'}
            </button>
          ) : (
            <button
              className="btn-secondary"
              onClick={handleDisconnect}
              disabled={actionLoading}
              style={{ fontSize: '0.8rem', padding: '0.4rem 0.9rem', color: '#DC5050' }}
            >
              {actionLoading ? 'Disconnecting…' : '🔌 Disconnect Target'}
            </button>
          )}

          {isFault && (
            <button
              className="btn-primary"
              onClick={handleRecover}
              disabled={actionLoading}
              style={{ fontSize: '0.8rem', padding: '0.4rem 0.9rem', background: '#16A36A' }}
            >
              🛠 Recover Target Link
            </button>
          )}
        </div>
      </div>

      {/* Tabs */}
      <div style={{ display: 'flex', gap: '0.5rem', marginBottom: '1rem', borderBottom: '1px solid var(--border-color)', paddingBottom: '0.5rem' }}>
        <button
          className={activeTab === 'telemetry' ? 'btn-primary' : 'btn-secondary'}
          onClick={() => setActiveTab('telemetry')}
          style={{ fontSize: '0.8rem', padding: '0.35rem 0.75rem' }}
        >
          📊 Live Telemetry
        </button>
        <button
          className={activeTab === 'faults' ? 'btn-primary' : 'btn-secondary'}
          onClick={() => setActiveTab('faults')}
          style={{ fontSize: '0.8rem', padding: '0.35rem 0.75rem' }}
        >
          ⚠️ Fault Injection
        </button>
        <button
          className={activeTab === 'capabilities' ? 'btn-primary' : 'btn-secondary'}
          onClick={() => setActiveTab('capabilities')}
          style={{ fontSize: '0.8rem', padding: '0.35rem 0.75rem' }}
        >
          ⚙️ Target Capabilities
        </button>
        <button
          className={activeTab === 'spec' ? 'btn-primary' : 'btn-secondary'}
          onClick={() => setActiveTab('spec')}
          style={{ fontSize: '0.8rem', padding: '0.35rem 0.75rem' }}
        >
          📐 Workbench Electrical Specs
        </button>
      </div>

      {/* Tab 1: Live Telemetry */}
      {activeTab === 'telemetry' && (
        <div>
          {/* Telemetry Metric Cards */}
          <div style={{ display: 'grid', gridTemplateColumns: 'repeat(auto-fit, minmax(170px, 1fr))', gap: '0.85rem', marginBottom: '1.25rem' }}>
            <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '0.85rem' }}>
              <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>Target Voltage</span>
              <div style={{ fontSize: '1.35rem', fontWeight: 700, color: 'var(--text-heading)', marginTop: '0.2rem' }}>
                {telemetry ? `${telemetry.voltage_v.toFixed(3)} V` : '—'}
              </div>
              <span style={{ fontSize: '0.7rem', color: '#16A36A' }}>Sense Rail (VTREF)</span>
            </div>

            <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '0.85rem' }}>
              <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>Current Draw</span>
              <div style={{ fontSize: '1.35rem', fontWeight: 700, color: 'var(--text-heading)', marginTop: '0.2rem' }}>
                {telemetry ? `${telemetry.current_ma.toFixed(1)} mA` : '—'}
              </div>
              <span style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>Dynamic Load</span>
            </div>

            <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '0.85rem' }}>
              <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>Die Temperature</span>
              <div style={{ fontSize: '1.35rem', fontWeight: 700, color: 'var(--text-heading)', marginTop: '0.2rem' }}>
                {telemetry ? `${telemetry.temperature_c.toFixed(1)} °C` : '—'}
              </div>
              <span style={{ fontSize: '0.7rem', color: '#528BFF' }}>On-chip Sensor</span>
            </div>

            <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '0.85rem' }}>
              <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>Packets (TX / RX)</span>
              <div style={{ fontSize: '1.15rem', fontWeight: 700, color: 'var(--text-heading)', marginTop: '0.2rem' }}>
                {telemetry ? `${telemetry.tx_packets} / ${telemetry.rx_packets}` : '—'}
              </div>
              <span style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>SWD/JTAG Transactions</span>
            </div>

            <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '0.85rem' }}>
              <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>Errors / Faults</span>
              <div style={{ fontSize: '1.35rem', fontWeight: 700, color: telemetry?.error_count > 0 ? '#DC5050' : '#16A36A', marginTop: '0.2rem' }}>
                {telemetry ? telemetry.error_count : '0'}
              </div>
              <span style={{ fontSize: '0.7rem', color: telemetry?.error_count > 0 ? '#DC5050' : 'var(--text-secondary)' }}>
                Status: {telemetry?.link_status || 'NOMINAL'}
              </span>
            </div>
          </div>

          {/* Telemetry Detail Table */}
          <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '1rem' }}>
            <h4 style={{ margin: '0 0 0.75rem 0', fontSize: '0.9rem', fontWeight: 600, color: 'var(--text-heading)' }}>
              Live Telemetry Stream Details (Device: {selectedDeviceId})
            </h4>
            <div style={{ display: 'grid', gridTemplateColumns: 'repeat(auto-fit, minmax(200px, 1fr))', gap: '0.5rem', fontSize: '0.8rem' }}>
              <div><strong>Link Status:</strong> {telemetry?.link_status || 'UNKNOWN'}</div>
              <div><strong>Simulated Uptime:</strong> {telemetry?.uptime_seconds || 0} seconds</div>
              <div><strong>Simulation Label:</strong> {telemetry?.simulation_label || '[SIMULATED HARDWARE]'}</div>
              <div><strong>Is Real Hardware:</strong> <span style={{ color: '#DC5050', fontWeight: 700 }}>FALSE (Simulated Mock Adapter)</span></div>
            </div>
          </div>
        </div>
      )}

      {/* Tab 2: Fault Injection */}
      {activeTab === 'faults' && (
        <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '1.25rem' }}>
          <h4 style={{ margin: '0 0 0.5rem 0', fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)' }}>
            Target Fault Injection Console
          </h4>
          <p style={{ fontSize: '0.8rem', color: 'var(--text-secondary)', marginBottom: '1rem' }}>
            Inject controlled hardware faults to verify error detection, recovery, and watchdog resilience.
          </p>

          <div style={{ display: 'grid', gridTemplateColumns: 'repeat(auto-fit, minmax(260px, 1fr))', gap: '1rem', marginBottom: '1.25rem' }}>
            <div>
              <label style={{ display: 'block', fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-heading)', marginBottom: '0.35rem' }}>
                Fault Type:
              </label>
              <select
                value={faultType}
                onChange={(e) => {
                  setFaultType(e.target.value);
                  if (e.target.value === 'crc') setFaultMsg('Checksum mismatch on SWD packet frame 0x4B2');
                  if (e.target.value === 'timeout') setFaultMsg('Target handshake timed out after 2500ms on SWD line');
                  if (e.target.value === 'undervoltage') setFaultMsg('Target rail dropped below brownout threshold (2.75V < 2.97V)');
                }}
                style={{ width: '100%', padding: '0.5rem', borderRadius: '6px', border: '1px solid var(--border-color)', fontSize: '0.85rem' }}
              >
                <option value="crc">CRC Error: Packet Data Checksum Mismatch</option>
                <option value="timeout">Timeout: SWD/JTAG TAP Handshake 2500ms Exceeded</option>
                <option value="undervoltage">Undervoltage: Power Rail Brownout (&lt; 2.97V)</option>
              </select>
            </div>

            <div>
              <label style={{ display: 'block', fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-heading)', marginBottom: '0.35rem' }}>
                Simulated Error Message:
              </label>
              <input
                type="text"
                value={faultMsg}
                onChange={(e) => setFaultMsg(e.target.value)}
                style={{ width: '100%', padding: '0.5rem', borderRadius: '6px', border: '1px solid var(--border-color)', fontSize: '0.85rem' }}
              />
            </div>
          </div>

          <div style={{ display: 'flex', gap: '0.75rem', flexWrap: 'wrap' }}>
            <button
              className="btn-primary"
              onClick={handleInjectFault}
              disabled={actionLoading}
              style={{ background: '#DC5050', fontSize: '0.825rem', padding: '0.45rem 1rem' }}
            >
              ⚡ Inject Controlled Fault
            </button>
            <button
              className="btn-secondary"
              onClick={handleRecover}
              disabled={actionLoading}
              style={{ fontSize: '0.825rem', padding: '0.45rem 1rem' }}
            >
              🔄 Clear Fault &amp; Recover Target
            </button>
          </div>
        </div>
      )}

      {/* Tab 3: Target Capabilities */}
      {activeTab === 'capabilities' && (
        <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '1.25rem' }}>
          <h4 style={{ margin: '0 0 0.75rem 0', fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)' }}>
            {deviceDetail?.device?.name || selectedDeviceId} Capabilities
          </h4>
          <p style={{ fontSize: '0.825rem', lineHeight: 1.5, color: 'var(--text-secondary)', marginBottom: '1rem' }}>
            {deviceDetail?.capabilities?.description || 'Simulated embedded adapter target specifications.'}
          </p>

          <div style={{ display: 'grid', gridTemplateColumns: 'repeat(auto-fit, minmax(220px, 1fr))', gap: '0.75rem', fontSize: '0.8rem' }}>
            <div style={{ background: 'var(--bg-app)', padding: '0.75rem', borderRadius: '6px' }}>
              <span style={{ color: 'var(--text-secondary)' }}>Target IC:</span>
              <strong style={{ display: 'block', color: 'var(--text-heading)' }}>{deviceDetail?.capabilities?.target_ic || 'N/A'}</strong>
            </div>
            <div style={{ background: 'var(--bg-app)', padding: '0.75rem', borderRadius: '6px' }}>
              <span style={{ color: 'var(--text-secondary)' }}>Max Clock Speed:</span>
              <strong style={{ display: 'block', color: 'var(--text-heading)' }}>{deviceDetail?.capabilities?.max_clock_mhz || 0} MHz</strong>
            </div>
            <div style={{ background: 'var(--bg-app)', padding: '0.75rem', borderRadius: '6px' }}>
              <span style={{ color: 'var(--text-secondary)' }}>Flash / ROM Size:</span>
              <strong style={{ display: 'block', color: 'var(--text-heading)' }}>{deviceDetail?.capabilities?.flash_size_kb || 0} KB</strong>
            </div>
            <div style={{ background: 'var(--bg-app)', padding: '0.75rem', borderRadius: '6px' }}>
              <span style={{ color: 'var(--text-secondary)' }}>RAM / Buffer Size:</span>
              <strong style={{ display: 'block', color: 'var(--text-heading)' }}>{deviceDetail?.capabilities?.ram_size_kb || 0} KB</strong>
            </div>
            <div style={{ background: 'var(--bg-app)', padding: '0.75rem', borderRadius: '6px' }}>
              <span style={{ color: 'var(--text-secondary)' }}>Voltage Domains:</span>
              <strong style={{ display: 'block', color: 'var(--text-heading)' }}>{deviceDetail?.capabilities?.voltage_domains || '3.3V'}</strong>
            </div>
          </div>

          <div style={{ marginTop: '1rem' }}>
            <strong style={{ fontSize: '0.8rem', color: 'var(--text-heading)', display: 'block', marginBottom: '0.4rem' }}>
              Supported Protocols:
            </strong>
            <div style={{ display: 'flex', gap: '0.4rem', flexWrap: 'wrap' }}>
              {deviceDetail?.capabilities?.supported_protocols?.map((proto, i) => (
                <span
                  key={`proto-${i}`}
                  style={{
                    background: 'var(--bg-lavender)',
                    color: 'var(--text-heading)',
                    fontSize: '0.75rem',
                    padding: '0.2rem 0.6rem',
                    borderRadius: '4px',
                  }}
                >
                  {proto}
                </span>
              ))}
            </div>
          </div>
        </div>
      )}

      {/* Tab 4: Workbench Electrical Specs */}
      {activeTab === 'spec' && (
        <div style={{ background: '#FFFFFF', border: '1px solid var(--border-color)', borderRadius: '8px', padding: '1.25rem' }}>
          <h4 style={{ margin: '0 0 0.5rem 0', fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)' }}>
            Workbench Electrical Distribution &amp; JTAG Scan Chain Architecture
          </h4>
          <p style={{ fontSize: '0.825rem', color: 'var(--text-secondary)', marginBottom: '1.25rem' }}>
            Reference hardware design for high-speed multi-voltage embedded debugging (PASS Science Works Task E).
          </p>

          <div style={{ display: 'grid', gridTemplateColumns: 'repeat(auto-fit, minmax(280px, 1fr))', gap: '1rem', marginBottom: '1.25rem' }}>
            <div style={{ border: '1px solid var(--border-color)', borderRadius: '6px', padding: '1rem', background: '#FAFBFC' }}>
              <h5 style={{ margin: '0 0 0.5rem 0', fontSize: '0.85rem', color: 'var(--text-heading)', fontWeight: 600 }}>
                ⚡ Power Rail Distribution
              </h5>
              <ul style={{ margin: 0, paddingLeft: '1.2rem', fontSize: '0.8rem', lineHeight: 1.6, color: 'var(--text-body)' }}>
                <li>Host VBUS: {specification?.power_distribution?.host_vbus || '5.0V USB'}</li>
                <li>MCU VDD: {specification?.power_distribution?.mcu_vdd || '3.30V'}</li>
                <li>FPGA VCCAUX/VCCO: {specification?.power_distribution?.fpga_vccaux_vcco || '1.80V'}</li>
                <li>FPGA VCCINT Core: {specification?.power_distribution?.fpga_vccint || '1.00V'}</li>
                <li>Grounding: {specification?.power_distribution?.grounding || 'Unified star ground'}</li>
              </ul>
            </div>

            <div style={{ border: '1px solid var(--border-color)', borderRadius: '6px', padding: '1rem', background: '#FAFBFC' }}>
              <h5 style={{ margin: '0 0 0.5rem 0', fontSize: '0.85rem', color: 'var(--text-heading)', fontWeight: 600 }}>
                🔀 Bidirectional Level Shifter
              </h5>
              <ul style={{ margin: 0, paddingLeft: '1.2rem', fontSize: '0.8rem', lineHeight: 1.6, color: 'var(--text-body)' }}>
                <li>Transceiver IC: {specification?.level_shifter?.ic || 'TI TXS0108E'}</li>
                <li>Topology: {specification?.level_shifter?.type || '8-bit auto-direction'}</li>
                <li>Domain A: {specification?.level_shifter?.domain_a || '3.3V (MCU & JTAG)'}</li>
                <li>Domain B: {specification?.level_shifter?.domain_b || '1.8V (FPGA Banks)'}</li>
                <li>Maximum Bandwidth: {specification?.level_shifter?.bandwidth_mbps || 110} Mbps</li>
              </ul>
            </div>
          </div>

          <div style={{ border: '1px solid #D0E1FD', borderRadius: '6px', padding: '1rem', background: 'var(--bg-light-blue)' }}>
            <h5 style={{ margin: '0 0 0.5rem 0', fontSize: '0.85rem', color: 'var(--text-heading)', fontWeight: 600 }}>
              🔗 JTAG Scan Chain Topology
            </h5>
            <p style={{ fontSize: '0.8rem', color: 'var(--text-body)', margin: '0 0 0.5rem 0' }}>
              Scan Order: <strong>{specification?.jtag_chain?.order?.join(' ➔ ') || 'FTDI JTAG Master ➔ Artix-7 FPGA ➔ STM32H7 MCU ➔ TDO'}</strong>
            </p>
            <p style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', margin: 0 }}>
              Resistors: {specification?.jtag_chain?.pullup_resistors || '10k Ohm pull-ups on TMS and TDI; 100k Ohm pull-down on TCK'}
            </p>
          </div>
        </div>
      )}
    </div>
  );
}

