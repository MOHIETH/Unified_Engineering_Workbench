import React, { useState, useEffect } from 'react';
import { getNeuralStatus, trainNeuralModel, predictNeuralModel } from '../services/api';
import ScalarBackpropagationViewer from './ScalarBackpropagationViewer';

// Default thermal parameters matching PASS Science Works Task C
const DEFAULT_INPUTS = {
  conductivity: 10.0,      // W/(m K) [5.0 - 50.0]
  heat_generation: 10000.0, // W/m^3    [0.0 - 25000.0]
  t_left: 100.0,           // °C       [20.0 - 150.0]
  t_right: 20.0,           // °C       [10.0 - 80.0]
};

// Default training configuration
const DEFAULT_TRAIN_CONFIG = {
  epochs: 250,
  batch_size: 16,
  learning_rate: 0.005,
  train_count: 160,
  val_count: 40,
  seed: 42,
};

export default function NeuralSurrogateViewer() {
  const [neuralSubTab, setNeuralSubTab] = useState('surrogate'); // 'surrogate' | 'scalar_backprop'

  // Model state
  const [statusData, setStatusData] = useState(null);
  const [isLoadingStatus, setIsLoadingStatus] = useState(true);
  const [statusError, setStatusError] = useState('');

  // Training state
  const [trainConfig, setTrainConfig] = useState(DEFAULT_TRAIN_CONFIG);
  const [showAdvancedTrain, setShowAdvancedTrain] = useState(false);
  const [isTraining, setIsTraining] = useState(false);
  const [trainingSuccess, setTrainingSuccess] = useState('');
  const [trainingError, setTrainingError] = useState('');

  // Physical input controls state
  const [inputs, setInputs] = useState(DEFAULT_INPUTS);

  // Prediction and comparison state
  const [predictionData, setPredictionData] = useState(null);
  const [isPredicting, setIsPredicting] = useState(false);
  const [predictError, setPredictError] = useState('');
  const [hoveredNode, setHoveredNode] = useState(null);
  const [chartView, setChartView] = useState('comparison'); // 'comparison' | 'error'

  // Fetch status on mount
  useEffect(() => {
    fetchStatus();
  }, []);

  const fetchStatus = async () => {
    setIsLoadingStatus(true);
    setStatusError('');
    const res = await getNeuralStatus();
    if (res.ok && res.data && res.data.status === 'ok') {
      setStatusData(res.data);
    } else {
      setStatusError(res.error || 'Failed to retrieve neural surrogate status from C++ backend.');
    }
    setIsLoadingStatus(false);
  };

  const handleInputChange = (field, val) => {
    const num = parseFloat(val);
    setInputs(prev => ({
      ...prev,
      [field]: isNaN(num) ? val : num,
    }));
  };

  const handleTrainConfigChange = (field, val) => {
    const num = parseFloat(val);
    setTrainConfig(prev => ({
      ...prev,
      [field]: isNaN(num) ? val : num,
    }));
  };

  // Trigger training pipeline on backend
  const handleTrain = async () => {
    setIsTraining(true);
    setTrainingError('');
    setTrainingSuccess('');

    const res = await trainNeuralModel(trainConfig);

    if (res.ok && res.data && res.data.status === 'ok') {
      const trainInfo = res.data.training;
      const valInfo = res.data.validation_metrics;
      setTrainingSuccess(
        `Training complete! (${trainInfo.epochs} epochs in ${(trainInfo.training_time_ms / 1000).toFixed(2)}s). ` +
        `Validation Accuracy: MAE = ${valInfo.mae_c.toFixed(2)} °C, R² = ${valInfo.r_squared.toFixed(4)}, ` +
        `Inference Latency = ${valInfo.avg_latency_us.toFixed(1)} μs.`
      );
      // Refresh status to update UI
      await fetchStatus();

      // Automatically run a fresh prediction with current inputs
      await handlePredict();
    } else {
      setTrainingError(res.error || 'Training failed on C++ backend.');
    }

    setIsTraining(false);
  };

  // Run prediction with side-by-side FEM benchmark
  const handlePredict = async () => {
    setIsPredicting(true);
    setPredictError('');

    // Pre-validate inputs
    const k = parseFloat(inputs.conductivity);
    const q = parseFloat(inputs.heat_generation);
    const tl = parseFloat(inputs.t_left);
    const tr = parseFloat(inputs.t_right);

    if (isNaN(k) || k <= 0) {
      setPredictError('Thermal conductivity k must be a positive number.');
      setIsPredicting(false);
      return;
    }
    if (isNaN(q) || q < 0) {
      setPredictError('Heat generation q must be non-negative.');
      setIsPredicting(false);
      return;
    }
    if (isNaN(tl) || isNaN(tr)) {
      setPredictError('Boundary temperatures must be finite numbers.');
      setIsPredicting(false);
      return;
    }

    const res = await predictNeuralModel({
      conductivity: k,
      heat_generation: q,
      t_left: tl,
      t_right: tr,
    });

    if (res.ok && res.data && res.data.status === 'ok') {
      setPredictionData(res.data);
    } else {
      setPredictError(res.error || 'Prediction failed on backend.');
    }

    setIsPredicting(false);
  };

  const handleResetDefaults = () => {
    setInputs(DEFAULT_INPUTS);
    if (statusData?.is_trained) {
      handlePredict();
    }
  };

  // Export comparison table as CSV
  const handleExportCsv = () => {
    if (!predictionData || !predictionData.prediction) return;
    const pred = predictionData.prediction;
    const lines = [
      '# Unified Engineering Workbench - Neural Surrogate vs FEM Comparison Export',
      `# Conductivity: ${predictionData.parameters?.conductivity} W/(m K)`,
      `# Heat Generation: ${predictionData.parameters?.heat_generation} W/m^3`,
      `# T_left: ${predictionData.parameters?.t_left} °C | T_right: ${predictionData.parameters?.t_right} °C`,
      `# Measured At: ${new Date().toISOString()}`,
      `# Neural Latency: ${pred.neural_latency_us} us | FEM Latency: ${pred.fem_latency_us} us | Speedup: ${pred.speedup_ratio}x`,
      'node_index,x_m,t_fem_C,t_neural_C,absolute_error_C',
    ];

    for (let i = 0; i < pred.node_count; ++i) {
      lines.push(
        `${i},${pred.x_coordinates_m[i].toFixed(4)},` +
        `${pred.fem_temperatures[i].toFixed(4)},` +
        `${pred.neural_temperatures[i].toFixed(4)},` +
        `${pred.absolute_errors_c[i].toFixed(4)}`
      );
    }

    const blob = new Blob([lines.join('\n')], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `neural_surrogate_comparison_${Date.now()}.csv`;
    a.click();
    URL.revokeObjectURL(url);
  };

  const isModelTrained = Boolean(statusData?.is_trained);
  const metrics = statusData?.last_metrics;
  const pred = predictionData?.prediction;

  // SVG Chart Dimensions
  const svgWidth = 860;
  const svgHeight = 320;
  const padLeft = 65;
  const padRight = 35;
  const padTop = 30;
  const padBottom = 50;
  const plotWidth = svgWidth - padLeft - padRight;
  const plotHeight = svgHeight - padTop - padBottom;

  // Chart data calculations
  let allTemps = [];
  let allErrors = [];
  if (pred) {
    allTemps = [...pred.fem_temperatures, ...pred.neural_temperatures];
    allErrors = pred.absolute_errors_c;
  }

  const minTemp = allTemps.length > 0 ? Math.floor(Math.min(...allTemps) - 5) : 0;
  const maxTemp = allTemps.length > 0 ? Math.ceil(Math.max(...allTemps) + 10) : 120;
  const tempRange = Math.max(maxTemp - minTemp, 1);

  const maxErrVal = allErrors.length > 0 ? Math.max(...allErrors, 1.0) * 1.15 : 10;

  // Map coordinate to SVG points
  const getX = (x_m) => padLeft + (x_m / 1.0) * plotWidth;
  const getYTemp = (temp) => padTop + plotHeight - ((temp - minTemp) / tempRange) * plotHeight;
  const getYErr = (err) => padTop + plotHeight - (err / maxErrVal) * plotHeight;

  return (
    <div style={{ display: 'flex', flexDirection: 'column', gap: '1.25rem' }}>

      {/* ── Sub-Tab Selector ────────────────────────────────────── */}
      <div style={{
        display: 'flex',
        gap: '0.6rem',
        paddingBottom: '0.75rem',
        borderBottom: '1px solid var(--border-color)',
        flexWrap: 'wrap',
      }}>
        <button
          className={neuralSubTab === 'surrogate' ? 'btn-primary' : 'btn-secondary'}
          onClick={() => setNeuralSubTab('surrogate')}
          style={{ fontSize: '0.85rem', padding: '0.45rem 1rem' }}
        >
          ⚡ Physics Surrogate Model (FEM Calibrated MLP)
        </button>
        <button
          className={neuralSubTab === 'scalar_backprop' ? 'btn-primary' : 'btn-secondary'}
          onClick={() => setNeuralSubTab('scalar_backprop')}
          style={{ fontSize: '0.85rem', padding: '0.45rem 1rem' }}
        >
          📐 Task F Scalar Backpropagation Benchmark
        </button>
      </div>

      {neuralSubTab === 'scalar_backprop' ? (
        <ScalarBackpropagationViewer />
      ) : (
        <>
          {/* ── Top Status & Overview Banner ──────────────────────────── */}
          <div style={{
            display: 'flex',
            justifyContent: 'space-between',
            alignItems: 'center',
            flexWrap: 'wrap',
            gap: '1rem',
            padding: '1.25rem 1.5rem',
            backgroundColor: 'var(--bg-app)',
        border: '1px solid var(--border-color)',
        borderRadius: '10px',
      }}>
        <div style={{ display: 'flex', flexDirection: 'column', gap: '0.35rem' }}>
          <div style={{ display: 'flex', alignItems: 'center', gap: '0.75rem', flexWrap: 'wrap' }}>
            <h3 style={{ fontSize: '1.2rem', fontWeight: 700, color: 'var(--text-heading)' }}>
              Neural Network Physics Surrogate
            </h3>
            {isLoadingStatus ? (
              <span className="status-pill loading">Checking Model…</span>
            ) : isModelTrained ? (
              <span className="status-pill online" style={{ backgroundColor: '#EAF7EE', color: '#16A36A', borderColor: '#BDE5C8' }}>
                <span className="status-dot" style={{ backgroundColor: '#16A36A' }} />
                Model Trained & Calibrated
              </span>
            ) : (
              <span className="status-pill loading" style={{ backgroundColor: '#FFF7E6', color: '#D97706', borderColor: '#FDE68A' }}>
                <span className="status-dot" style={{ backgroundColor: '#D97706' }} />
                Untrained Demonstration State
              </span>
            )}
          </div>
          <p style={{ fontSize: '0.85rem', color: 'var(--text-secondary)', maxWidth: '720px' }}>
            Multilayer Perceptron (4 → 32 → 32 → 41) calibrated on 1D Thermal FEM simulation data.
            Provides instant (~22 μs) temperature field inference for interactive digital twins and engineering optimization.
          </p>
        </div>

        <button
          className="btn-secondary"
          onClick={fetchStatus}
          disabled={isLoadingStatus}
          style={{ padding: '0.45rem 0.9rem', fontSize: '0.8rem' }}
        >
          {isLoadingStatus ? 'Refreshing…' : '↻ Refresh Status'}
        </button>
      </div>

      {/* ── Training & Model Readiness Card ────────────────────────── */}
      <div style={{
        backgroundColor: 'var(--bg-surface)',
        border: '1px solid var(--border-color)',
        borderRadius: '10px',
        padding: '1.5rem',
        boxShadow: 'var(--shadow-sm)',
      }}>
        <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'flex-start', flexWrap: 'wrap', gap: '1rem', marginBottom: '1.25rem' }}>
          <div>
            <h4 style={{ fontSize: '1.05rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.25rem' }}>
              Model Lifecycle & Training Pipeline
            </h4>
            <p style={{ fontSize: '0.85rem', color: 'var(--text-secondary)' }}>
              {isModelTrained
                ? 'Model is trained and resident in backend memory. You can run predictions below or retrain with new parameters.'
                : 'The model has not been trained yet. Click "Train Neural Model" to generate synthetic FEM samples and fit weights using Backpropagation & Adam optimization.'}
            </p>
          </div>

          <button
            className="btn-primary"
            onClick={handleTrain}
            disabled={isTraining}
            style={{
              padding: '0.6rem 1.4rem',
              fontSize: '0.9rem',
              display: 'flex',
              alignItems: 'center',
              gap: '0.5rem',
              backgroundColor: isTraining ? '#93C5FD' : 'var(--color-primary)',
            }}
          >
            {isTraining ? '⟳ Training on C++ Engine…' : isModelTrained ? '↻ Retrain Neural Model' : '⚡ Train Neural Model Now'}
          </button>
        </div>

        {/* Training Alerts */}
        {trainingError && (
          <div className="alert alert-error" style={{ marginBottom: '1rem' }}>
            <strong>Training Error:</strong> {trainingError}
          </div>
        )}
        {trainingSuccess && (
          <div className="alert alert-success" style={{ marginBottom: '1rem', backgroundColor: '#EAF7EE', borderColor: '#BDE5C8', color: '#16A36A' }}>
            <strong>Success:</strong> {trainingSuccess}
          </div>
        )}
        {statusError && (
          <div className="alert alert-error" style={{ marginBottom: '1rem' }}>
            {statusError}
          </div>
        )}

        {/* Unseen Validation Accuracy Metrics (When Trained) */}
        {metrics && isModelTrained && (
          <div style={{
            display: 'grid',
            gridTemplateColumns: 'repeat(auto-fit, minmax(140px, 1fr))',
            gap: '0.75rem',
            padding: '1rem',
            backgroundColor: 'var(--bg-app)',
            borderRadius: '8px',
            border: '1px solid var(--border-color)',
            marginBottom: '1rem',
          }}>
            <div style={{ textAlign: 'center' }}>
              <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>VALIDATION MAE</div>
              <div style={{ fontSize: '1.3rem', fontWeight: 700, color: '#2563EB', marginTop: '0.2rem' }}>
                {metrics.mae_c.toFixed(2)} °C
              </div>
              <div style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>Mean Abs Error</div>
            </div>

            <div style={{ textAlign: 'center' }}>
              <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>VALIDATION RMSE</div>
              <div style={{ fontSize: '1.3rem', fontWeight: 700, color: '#2563EB', marginTop: '0.2rem' }}>
                {metrics.rmse_c.toFixed(2)} °C
              </div>
              <div style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>Root Mean Sq Error</div>
            </div>

            <div style={{ textAlign: 'center' }}>
              <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>RELATIVE ERROR</div>
              <div style={{ fontSize: '1.3rem', fontWeight: 700, color: '#16A36A', marginTop: '0.2rem' }}>
                {metrics.mean_relative_error_pct.toFixed(2)}%
              </div>
              <div style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>Avg % Deviation</div>
            </div>

            <div style={{ textAlign: 'center' }}>
              <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>R² ACCURACY SCORE</div>
              <div style={{ fontSize: '1.3rem', fontWeight: 700, color: '#16A36A', marginTop: '0.2rem' }}>
                {metrics.r_squared.toFixed(4)}
              </div>
              <div style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>Variance Captured</div>
            </div>

            <div style={{ textAlign: 'center' }}>
              <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>MAX DISCREPANCY</div>
              <div style={{ fontSize: '1.3rem', fontWeight: 700, color: '#D97706', marginTop: '0.2rem' }}>
                {metrics.max_error_c.toFixed(2)} °C
              </div>
              <div style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>Peak Local Error</div>
            </div>

            <div style={{ textAlign: 'center' }}>
              <div style={{ fontSize: '0.75rem', color: 'var(--text-secondary)', fontWeight: 600 }}>SURROGATE LATENCY</div>
              <div style={{ fontSize: '1.3rem', fontWeight: 700, color: '#9333EA', marginTop: '0.2rem' }}>
                {metrics.avg_latency_us.toFixed(1)} μs
              </div>
              <div style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>Avg Per-Prediction</div>
            </div>
          </div>
        )}

        {/* Collapsible Hyperparameter Settings */}
        <div style={{ marginTop: '0.75rem' }}>
          <button
            onClick={() => setShowAdvancedTrain(prev => !prev)}
            style={{
              background: 'none',
              border: 'none',
              color: 'var(--color-primary)',
              cursor: 'pointer',
              fontSize: '0.85rem',
              fontWeight: 600,
              padding: 0,
              display: 'flex',
              alignItems: 'center',
              gap: '0.35rem',
            }}
          >
            {showAdvancedTrain ? '▼ Hide Training Hyperparameters' : '▶ Customize Training Hyperparameters (Epochs, Samples, Rate)'}
          </button>

          {showAdvancedTrain && (
            <div style={{
              marginTop: '1rem',
              padding: '1rem',
              border: '1px solid var(--border-color)',
              borderRadius: '8px',
              backgroundColor: 'var(--bg-app)',
              display: 'grid',
              gridTemplateColumns: 'repeat(auto-fit, minmax(180px, 1fr))',
              gap: '1rem',
            }}>
              <div>
                <label style={{ fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-heading)', display: 'block', marginBottom: '0.25rem' }}>
                  Training Epochs
                </label>
                <input
                  type="number"
                  min="20"
                  max="1000"
                  step="10"
                  value={trainConfig.epochs}
                  onChange={(e) => handleTrainConfigChange('epochs', e.target.value)}
                  style={{ width: '100%', padding: '0.4rem 0.6rem', border: '1px solid var(--border-color)', borderRadius: '4px' }}
                />
              </div>

              <div>
                <label style={{ fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-heading)', display: 'block', marginBottom: '0.25rem' }}>
                  Batch Size
                </label>
                <input
                  type="number"
                  min="4"
                  max="64"
                  step="4"
                  value={trainConfig.batch_size}
                  onChange={(e) => handleTrainConfigChange('batch_size', e.target.value)}
                  style={{ width: '100%', padding: '0.4rem 0.6rem', border: '1px solid var(--border-color)', borderRadius: '4px' }}
                />
              </div>

              <div>
                <label style={{ fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-heading)', display: 'block', marginBottom: '0.25rem' }}>
                  Learning Rate (Adam)
                </label>
                <input
                  type="number"
                  min="0.0001"
                  max="0.05"
                  step="0.001"
                  value={trainConfig.learning_rate}
                  onChange={(e) => handleTrainConfigChange('learning_rate', e.target.value)}
                  style={{ width: '100%', padding: '0.4rem 0.6rem', border: '1px solid var(--border-color)', borderRadius: '4px' }}
                />
              </div>

              <div>
                <label style={{ fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-heading)', display: 'block', marginBottom: '0.25rem' }}>
                  Training Samples
                </label>
                <input
                  type="number"
                  min="20"
                  max="500"
                  step="20"
                  value={trainConfig.train_count}
                  onChange={(e) => handleTrainConfigChange('train_count', e.target.value)}
                  style={{ width: '100%', padding: '0.4rem 0.6rem', border: '1px solid var(--border-color)', borderRadius: '4px' }}
                />
              </div>

              <div>
                <label style={{ fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-heading)', display: 'block', marginBottom: '0.25rem' }}>
                  Validation Samples
                </label>
                <input
                  type="number"
                  min="10"
                  max="100"
                  step="10"
                  value={trainConfig.val_count}
                  onChange={(e) => handleTrainConfigChange('val_count', e.target.value)}
                  style={{ width: '100%', padding: '0.4rem 0.6rem', border: '1px solid var(--border-color)', borderRadius: '4px' }}
                />
              </div>

              <div>
                <label style={{ fontSize: '0.8rem', fontWeight: 600, color: 'var(--text-heading)', display: 'block', marginBottom: '0.25rem' }}>
                  Random Seed
                </label>
                <input
                  type="number"
                  min="1"
                  max="99999"
                  step="1"
                  value={trainConfig.seed}
                  onChange={(e) => handleTrainConfigChange('seed', e.target.value)}
                  style={{ width: '100%', padding: '0.4rem 0.6rem', border: '1px solid var(--border-color)', borderRadius: '4px' }}
                />
              </div>
            </div>
          )}
        </div>
      </div>

      {/* ── Interactive Physical Controls Card ────────────────────── */}
      <div style={{
        backgroundColor: 'var(--bg-surface)',
        border: '1px solid var(--border-color)',
        borderRadius: '10px',
        padding: '1.5rem',
        boxShadow: 'var(--shadow-sm)',
      }}>
        <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '1.25rem', flexWrap: 'wrap', gap: '0.75rem' }}>
          <div>
            <h4 style={{ fontSize: '1.05rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.25rem' }}>
              Physical Problem Parameters
            </h4>
            <p style={{ fontSize: '0.85rem', color: 'var(--text-secondary)' }}>
              Adjust boundary temperatures and material parameters to observe real-time surrogate inference against the FEM solver.
            </p>
          </div>

          <div style={{ display: 'flex', gap: '0.6rem' }}>
            <button
              className="btn-secondary"
              onClick={handleResetDefaults}
              style={{ fontSize: '0.85rem', padding: '0.45rem 0.9rem' }}
            >
              Reset Defaults
            </button>
            <button
              className="btn-primary"
              onClick={handlePredict}
              disabled={isPredicting || !isModelTrained}
              style={{
                fontSize: '0.85rem',
                padding: '0.45rem 1.1rem',
                backgroundColor: !isModelTrained ? '#9CA3AF' : isPredicting ? '#93C5FD' : 'var(--color-primary)',
                cursor: !isModelTrained ? 'not-allowed' : 'pointer',
              }}
            >
              {isPredicting ? 'Computing…' : '▶ Run Prediction & Compare'}
            </button>
          </div>
        </div>

        {predictError && (
          <div className="alert alert-error" style={{ marginBottom: '1rem' }}>
            {predictError}
          </div>
        )}

        {!isModelTrained && (
          <div className="alert alert-info" style={{ marginBottom: '1rem' }}>
            <strong>Note:</strong> The neural network model is currently in an untrained state. Click <strong>"Train Neural Model Now"</strong> above to calibrate the network before running predictions.
          </div>
        )}

        {/* Sliders Grid */}
        <div style={{
          display: 'grid',
          gridTemplateColumns: 'repeat(auto-fit, minmax(280px, 1fr))',
          gap: '1.25rem',
        }}>
          {/* Conductivity k */}
          <div style={{ padding: '0.75rem', backgroundColor: 'var(--bg-app)', borderRadius: '8px', border: '1px solid var(--border-color)' }}>
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.35rem' }}>
              <span style={{ fontSize: '0.85rem', fontWeight: 600, color: 'var(--text-heading)' }}>
                Conductivity (k)
              </span>
              <span style={{ fontSize: '0.85rem', fontWeight: 700, color: '#2563EB' }}>
                {inputs.conductivity} W/(m K)
              </span>
            </div>
            <input
              type="range"
              min="5.0"
              max="50.0"
              step="0.5"
              value={inputs.conductivity}
              onChange={(e) => handleInputChange('conductivity', e.target.value)}
              style={{ width: '100%', accentColor: 'var(--color-primary)' }}
            />
            <div style={{ display: 'flex', justifyContent: 'space-between', fontSize: '0.7rem', color: 'var(--text-secondary)' }}>
              <span>5.0 (Low)</span>
              <span>10.0 (Steel)</span>
              <span>50.0 (High)</span>
            </div>
          </div>

          {/* Heat Generation q */}
          <div style={{ padding: '0.75rem', backgroundColor: 'var(--bg-app)', borderRadius: '8px', border: '1px solid var(--border-color)' }}>
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.35rem' }}>
              <span style={{ fontSize: '0.85rem', fontWeight: 600, color: 'var(--text-heading)' }}>
                Heat Generation (q)
              </span>
              <span style={{ fontSize: '0.85rem', fontWeight: 700, color: '#2563EB' }}>
                {inputs.heat_generation.toLocaleString()} W/m³
              </span>
            </div>
            <input
              type="range"
              min="0"
              max="25000"
              step="500"
              value={inputs.heat_generation}
              onChange={(e) => handleInputChange('heat_generation', e.target.value)}
              style={{ width: '100%', accentColor: 'var(--color-primary)' }}
            />
            <div style={{ display: 'flex', justifyContent: 'space-between', fontSize: '0.7rem', color: 'var(--text-secondary)' }}>
              <span>0 (Passive)</span>
              <span>10,000 (Standard)</span>
              <span>25,000 (Intense)</span>
            </div>
          </div>

          {/* Left Boundary T_left */}
          <div style={{ padding: '0.75rem', backgroundColor: 'var(--bg-app)', borderRadius: '8px', border: '1px solid var(--border-color)' }}>
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.35rem' }}>
              <span style={{ fontSize: '0.85rem', fontWeight: 600, color: 'var(--text-heading)' }}>
                Left Boundary (T₀)
              </span>
              <span style={{ fontSize: '0.85rem', fontWeight: 700, color: '#DC5050' }}>
                {inputs.t_left} °C
              </span>
            </div>
            <input
              type="range"
              min="20.0"
              max="150.0"
              step="1.0"
              value={inputs.t_left}
              onChange={(e) => handleInputChange('t_left', e.target.value)}
              style={{ width: '100%', accentColor: '#DC5050' }}
            />
            <div style={{ display: 'flex', justifyContent: 'space-between', fontSize: '0.7rem', color: 'var(--text-secondary)' }}>
              <span>20 °C</span>
              <span>100 °C (Standard)</span>
              <span>150 °C</span>
            </div>
          </div>

          {/* Right Boundary T_right */}
          <div style={{ padding: '0.75rem', backgroundColor: 'var(--bg-app)', borderRadius: '8px', border: '1px solid var(--border-color)' }}>
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '0.35rem' }}>
              <span style={{ fontSize: '0.85rem', fontWeight: 600, color: 'var(--text-heading)' }}>
                Right Boundary (T_L)
              </span>
              <span style={{ fontSize: '0.85rem', fontWeight: 700, color: '#2563EB' }}>
                {inputs.t_right} °C
              </span>
            </div>
            <input
              type="range"
              min="10.0"
              max="80.0"
              step="1.0"
              value={inputs.t_right}
              onChange={(e) => handleInputChange('t_right', e.target.value)}
              style={{ width: '100%', accentColor: 'var(--color-primary)' }}
            />
            <div style={{ display: 'flex', justifyContent: 'space-between', fontSize: '0.7rem', color: 'var(--text-secondary)' }}>
              <span>10 °C</span>
              <span>20 °C (Ambient)</span>
              <span>80 °C</span>
            </div>
          </div>
        </div>
      </div>

      {/* ── Side-by-Side Comparison Chart Card ────────────────────── */}
      {pred && (
        <div style={{
          backgroundColor: 'var(--bg-surface)',
          border: '1px solid var(--border-color)',
          borderRadius: '10px',
          padding: '1.5rem',
          boxShadow: 'var(--shadow-sm)',
        }}>
          {/* Header & Controls */}
          <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '1rem', flexWrap: 'wrap', gap: '0.75rem' }}>
            <div>
              <h4 style={{ fontSize: '1.05rem', fontWeight: 700, color: 'var(--text-heading)' }}>
                Temperature Field Distribution Across Rod (41 Nodes)
              </h4>
              <p style={{ fontSize: '0.8rem', color: 'var(--text-secondary)' }}>
                Comparing C++ Thermal FEM Reference Solver against Neural Surrogate Model predictions.
              </p>
            </div>

            <div style={{ display: 'flex', gap: '0.5rem', alignItems: 'center' }}>
              <button
                className={chartView === 'comparison' ? 'btn-primary' : 'btn-secondary'}
                onClick={() => setChartView('comparison')}
                style={{ fontSize: '0.8rem', padding: '0.35rem 0.75rem' }}
              >
                Temperature Curves
              </button>
              <button
                className={chartView === 'error' ? 'btn-primary' : 'btn-secondary'}
                onClick={() => setChartView('error')}
                style={{ fontSize: '0.8rem', padding: '0.35rem 0.75rem' }}
              >
                Point Error (|T_nn - T_fem|)
              </button>
              <button
                className="btn-secondary"
                onClick={handleExportCsv}
                style={{ fontSize: '0.8rem', padding: '0.35rem 0.75rem' }}
              >
                📥 Export CSV
              </button>
            </div>
          </div>

          {/* Interactive Chart Area */}
          <div style={{ overflowX: 'auto', backgroundColor: '#FBFCFE', borderRadius: '8px', border: '1px solid var(--border-color)', padding: '0.5rem' }}>
            <svg
              viewBox={`0 0 ${svgWidth} ${svgHeight}`}
              style={{ width: '100%', height: 'auto', minWidth: '600px', display: 'block' }}
            >
              {/* Grid Lines */}
              {[0, 0.25, 0.5, 0.75, 1.0].map((frac, idx) => {
                const xPos = padLeft + frac * plotWidth;
                return (
                  <g key={`x-grid-${idx}`}>
                    <line x1={xPos} y1={padTop} x2={xPos} y2={padTop + plotHeight} stroke="#E5EAF2" strokeDasharray="3 3" />
                    <text x={xPos} y={padTop + plotHeight + 20} textAnchor="middle" fontSize="11" fill="var(--text-secondary)">
                      {frac.toFixed(2)} m
                    </text>
                  </g>
                );
              })}

              {chartView === 'comparison' ? (
                // Temperature Y Ticks
                [0, 0.25, 0.5, 0.75, 1.0].map((frac, idx) => {
                  const tempVal = minTemp + frac * tempRange;
                  const yPos = padTop + plotHeight - frac * plotHeight;
                  return (
                    <g key={`y-grid-${idx}`}>
                      <line x1={padLeft} y1={yPos} x2={padLeft + plotWidth} y2={yPos} stroke="#E5EAF2" strokeDasharray="3 3" />
                      <text x={padLeft - 10} y={yPos + 4} textAnchor="end" fontSize="11" fill="var(--text-secondary)">
                        {tempVal.toFixed(0)} °C
                      </text>
                    </g>
                  );
                })
              ) : (
                // Error Y Ticks
                [0, 0.25, 0.5, 0.75, 1.0].map((frac, idx) => {
                  const errVal = frac * maxErrVal;
                  const yPos = padTop + plotHeight - frac * plotHeight;
                  return (
                    <g key={`y-grid-err-${idx}`}>
                      <line x1={padLeft} y1={yPos} x2={padLeft + plotWidth} y2={yPos} stroke="#E5EAF2" strokeDasharray="3 3" />
                      <text x={padLeft - 10} y={yPos + 4} textAnchor="end" fontSize="11" fill="var(--text-secondary)">
                        {errVal.toFixed(1)} °C
                      </text>
                    </g>
                  );
                })
              )}

              {/* Axis Labels */}
              <text x={padLeft + plotWidth / 2} y={padTop + plotHeight + 40} textAnchor="middle" fontSize="12" fontWeight="600" fill="var(--text-heading)">
                Position along rod x [m] (0 = Left Boundary, 1.0 = Right Boundary)
              </text>
              <text
                x={-(padTop + plotHeight / 2)}
                y={18}
                transform="rotate(-90)"
                textAnchor="middle"
                fontSize="12"
                fontWeight="600"
                fill="var(--text-heading)"
              >
                {chartView === 'comparison' ? 'Temperature [°C]' : 'Absolute Discrepancy |T_nn - T_fem| [°C]'}
              </text>

              {/* Curves */}
              {chartView === 'comparison' ? (
                <>
                  {/* FEM Curve (Solid Blue) */}
                  <polyline
                    fill="none"
                    stroke="#2563EB"
                    strokeWidth="2.5"
                    points={pred.fem_temperatures.map((t, i) => `${getX(pred.x_coordinates_m[i])},${getYTemp(t)}`).join(' ')}
                  />

                  {/* Neural Surrogate Curve (Dashed Orange) */}
                  <polyline
                    fill="none"
                    stroke="#EA580C"
                    strokeWidth="2.5"
                    strokeDasharray="5 4"
                    points={pred.neural_temperatures.map((t, i) => `${getX(pred.x_coordinates_m[i])},${getYTemp(t)}`).join(' ')}
                  />

                  {/* Node Data Points & Hover Targets */}
                  {pred.fem_temperatures.map((t_fem, i) => {
                    const x_m = pred.x_coordinates_m[i];
                    const t_nn = pred.neural_temperatures[i];
                    const cx = getX(x_m);
                    const cyFem = getYTemp(t_fem);
                    const cyNn = getYTemp(t_nn);
                    const isHovered = hoveredNode === i;

                    return (
                      <g
                        key={`node-${i}`}
                        onMouseEnter={() => setHoveredNode(i)}
                        onMouseLeave={() => setHoveredNode(null)}
                        style={{ cursor: 'pointer' }}
                      >
                        {/* Interactive invisible hit box */}
                        <rect x={cx - 8} y={padTop} width={16} height={plotHeight} fill="transparent" />

                        {/* FEM Node (Blue Circle) */}
                        <circle
                          cx={cx}
                          cy={cyFem}
                          r={isHovered ? 5 : 2.5}
                          fill="#2563EB"
                          stroke="#FFFFFF"
                          strokeWidth="1.5"
                        />

                        {/* Neural Node (Orange Diamond) */}
                        <rect
                          x={cx - (isHovered ? 4 : 2.5)}
                          y={cyNn - (isHovered ? 4 : 2.5)}
                          width={isHovered ? 8 : 5}
                          height={isHovered ? 8 : 5}
                          transform={`rotate(45 ${cx} ${cyNn})`}
                          fill="#EA580C"
                          stroke="#FFFFFF"
                          strokeWidth="1.5"
                        />
                      </g>
                    );
                  })}
                </>
              ) : (
                /* Point Error Line & Bars */
                <>
                  <polyline
                    fill="none"
                    stroke="#DC2626"
                    strokeWidth="2.5"
                    points={pred.absolute_errors_c.map((err, i) => `${getX(pred.x_coordinates_m[i])},${getYErr(err)}`).join(' ')}
                  />
                  {pred.absolute_errors_c.map((err, i) => {
                    const x_m = pred.x_coordinates_m[i];
                    const cx = getX(x_m);
                    const cy = getYErr(err);
                    const isHovered = hoveredNode === i;

                    return (
                      <g
                        key={`err-node-${i}`}
                        onMouseEnter={() => setHoveredNode(i)}
                        onMouseLeave={() => setHoveredNode(null)}
                        style={{ cursor: 'pointer' }}
                      >
                        <rect x={cx - 8} y={padTop} width={16} height={plotHeight} fill="transparent" />
                        <line x1={cx} y1={padTop + plotHeight} x2={cx} y2={cy} stroke="#FCA5A5" strokeWidth="2" />
                        <circle
                          cx={cx}
                          cy={cy}
                          r={isHovered ? 5 : 3}
                          fill="#DC2626"
                          stroke="#FFFFFF"
                          strokeWidth="1.5"
                        />
                      </g>
                    );
                  })}
                </>
              )}
            </svg>
          </div>

          {/* Chart Legend & Hover Tooltip Details */}
          <div style={{
            display: 'flex',
            justifyContent: 'space-between',
            alignItems: 'center',
            marginTop: '0.75rem',
            paddingTop: '0.75rem',
            borderTop: '1px solid var(--border-color)',
            flexWrap: 'wrap',
            gap: '1rem',
          }}>
            <div style={{ display: 'flex', gap: '1.25rem', alignItems: 'center', fontSize: '0.85rem' }}>
              <div style={{ display: 'flex', alignItems: 'center', gap: '0.4rem' }}>
                <span style={{ width: '16px', height: '3px', backgroundColor: '#2563EB', display: 'inline-block' }} />
                <span style={{ fontWeight: 600, color: 'var(--text-heading)' }}>Thermal FEM Solver</span>
                <span style={{ color: 'var(--text-secondary)' }}>(Reference)</span>
              </div>
              <div style={{ display: 'flex', alignItems: 'center', gap: '0.4rem' }}>
                <span style={{ width: '16px', height: '3px', backgroundColor: '#EA580C', borderTop: '2px dashed #EA580C', display: 'inline-block' }} />
                <span style={{ fontWeight: 600, color: 'var(--text-heading)' }}>Neural Surrogate</span>
                <span style={{ color: 'var(--text-secondary)' }}>(MLP Model)</span>
              </div>
            </div>

            {hoveredNode !== null ? (
              <div style={{ fontSize: '0.85rem', color: 'var(--text-heading)', fontWeight: 600 }}>
                Node #{hoveredNode} (x = {pred.x_coordinates_m[hoveredNode].toFixed(3)} m):{' '}
                <span style={{ color: '#2563EB' }}>FEM = {pred.fem_temperatures[hoveredNode].toFixed(2)} °C</span> |{' '}
                <span style={{ color: '#EA580C' }}>Neural = {pred.neural_temperatures[hoveredNode].toFixed(2)} °C</span> |{' '}
                <span style={{ color: '#DC2626' }}>Error = {pred.absolute_errors_c[hoveredNode].toFixed(2)} °C</span>
              </div>
            ) : (
              <div style={{ fontSize: '0.8rem', color: 'var(--text-secondary)' }}>
                Hover over any of the 41 nodes to view exact local values and discrepancies.
              </div>
            )}
          </div>

          {/* ── Performance & Accuracy Speedup Cards ──────────────── */}
          <div style={{
            display: 'grid',
            gridTemplateColumns: 'repeat(auto-fit, minmax(180px, 1fr))',
            gap: '1rem',
            marginTop: '1.5rem',
          }}>
            <div style={{
              padding: '1rem',
              backgroundColor: '#EFF6FF',
              borderRadius: '8px',
              border: '1px solid #BFDBFE',
              textAlign: 'center',
            }}>
              <div style={{ fontSize: '0.75rem', fontWeight: 600, color: '#1E40AF' }}>SURROGATE LATENCY</div>
              <div style={{ fontSize: '1.4rem', fontWeight: 700, color: '#1E3A8A', marginTop: '0.2rem' }}>
                {pred.neural_latency_us.toFixed(1)} μs
              </div>
              <div style={{ fontSize: '0.7rem', color: '#3B82F6' }}>Instant Matrix Mult</div>
            </div>

            <div style={{
              padding: '1rem',
              backgroundColor: '#F8FAFC',
              borderRadius: '8px',
              border: '1px solid var(--border-color)',
              textAlign: 'center',
            }}>
              <div style={{ fontSize: '0.75rem', fontWeight: 600, color: 'var(--text-secondary)' }}>FEM SOLVER LATENCY</div>
              <div style={{ fontSize: '1.4rem', fontWeight: 700, color: 'var(--text-heading)', marginTop: '0.2rem' }}>
                {pred.fem_latency_us.toFixed(1)} μs
              </div>
              <div style={{ fontSize: '0.7rem', color: 'var(--text-secondary)' }}>Gaussian Elimination</div>
            </div>

            <div style={{
              padding: '1rem',
              backgroundColor: '#ECFDF5',
              borderRadius: '8px',
              border: '1px solid #A7F3D0',
              textAlign: 'center',
            }}>
              <div style={{ fontSize: '0.75rem', fontWeight: 600, color: '#065F46' }}>INFERENCE SPEEDUP</div>
              <div style={{ fontSize: '1.4rem', fontWeight: 700, color: '#047857', marginTop: '0.2rem' }}>
                {pred.speedup_ratio.toFixed(1)}x
              </div>
              <div style={{ fontSize: '0.7rem', color: '#10B981' }}>Faster Than FEM</div>
            </div>

            <div style={{
              padding: '1rem',
              backgroundColor: '#FEF3C7',
              borderRadius: '8px',
              border: '1px solid #FDE68A',
              textAlign: 'center',
            }}>
              <div style={{ fontSize: '0.75rem', fontWeight: 600, color: '#92400E' }}>MAX DISCREPANCY</div>
              <div style={{ fontSize: '1.4rem', fontWeight: 700, color: '#B45309', marginTop: '0.2rem' }}>
                {pred.max_error_c.toFixed(2)} °C
              </div>
              <div style={{ fontSize: '0.7rem', color: '#D97706' }}>Peak Local Difference</div>
            </div>
          </div>
        </div>
      )}

      {/* ── Technical Physics & Engineering Reference Card ─────────── */}
      <div style={{
        backgroundColor: 'var(--bg-app)',
        border: '1px solid var(--border-color)',
        borderRadius: '10px',
        padding: '1.25rem 1.5rem',
      }}>
        <h4 style={{ fontSize: '0.95rem', fontWeight: 700, color: 'var(--text-heading)', marginBottom: '0.5rem' }}>
          Understanding Surrogate Physics Models
        </h4>
        <ul style={{ fontSize: '0.85rem', color: 'var(--text-secondary)', lineHeight: '1.6', paddingLeft: '1.25rem' }}>
          <li>
            <strong>Surrogate vs. Numerical:</strong> While the Thermal FEM solver computes the rigorous physical solution by discretizing differential equations (-k · A · d²T/dx² = q · A), the Neural Network learns the input-to-output mapping statistical manifold.
          </li>
          <li>
            <strong>Speed Advantage:</strong> Once trained, inference consists of simple forward matrix multiplications (W · a + b), executing in tens of microseconds. This makes surrogates ideal for real-time visualization, digital twin monitoring, and multi-variable parameter optimization sweeps.
          </li>
          <li>
            <strong>Accuracy Envelope:</strong> The surrogate is calibrated for the specified parameter ranges (k in [5, 50], q in [0, 25000], T in [10, 150] °C). The FEM solver remains the physical gold standard for regulatory verification.
          </li>
        </ul>
      </div>
      </>
      )}

    </div>
  );
}
