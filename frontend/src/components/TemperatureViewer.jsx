import React, { useState, useEffect, useRef } from 'react';
import * as THREE from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';
import { uploadTemperatureCsv } from '../services/api';

/**
 * 5-Stop Cool-to-Hot Engineering Colormap:
 * 0.00 -> Blue   (#2563EB)
 * 0.25 -> Cyan   (#06B6D4)
 * 0.50 -> Green  (#10B981)
 * 0.75 -> Orange (#F59E0B)
 * 1.00 -> Red    (#EF4444)
 */
const COLORMAP_STOPS = [
  { pos: 0.00, r: 0.145, g: 0.388, b: 0.922 }, // #2563EB
  { pos: 0.25, r: 0.024, g: 0.714, b: 0.831 }, // #06B6D4
  { pos: 0.50, r: 0.063, g: 0.725, b: 0.506 }, // #10B981
  { pos: 0.75, r: 0.961, g: 0.620, b: 0.043 }, // #F59E0B
  { pos: 1.00, r: 0.937, g: 0.267, b: 0.267 }, // #EF4444
];

function getCoolToHotRgb(t) {
  const ct = Math.max(0, Math.min(1, t));
  for (let i = 0; i < COLORMAP_STOPS.length - 1; i++) {
    const s1 = COLORMAP_STOPS[i];
    const s2 = COLORMAP_STOPS[i + 1];
    if (ct >= s1.pos && ct <= s2.pos) {
      const span = s2.pos - s1.pos;
      const f = span > 0 ? (ct - s1.pos) / span : 0;
      return {
        r: s1.r + f * (s2.r - s1.r),
        g: s1.g + f * (s2.g - s1.g),
        b: s1.b + f * (s2.b - s1.b),
      };
    }
  }
  return COLORMAP_STOPS[COLORMAP_STOPS.length - 1];
}

// Generate smooth circular point texture for crisp rendering
function createCircleTexture() {
  const canvas = document.createElement('canvas');
  canvas.width = 64;
  canvas.height = 64;
  const ctx = canvas.getContext('2d');
  ctx.beginPath();
  ctx.arc(32, 32, 28, 0, Math.PI * 2);
  ctx.fillStyle = '#ffffff';
  ctx.fill();
  const texture = new THREE.CanvasTexture(canvas);
  texture.needsUpdate = true;
  return texture;
}

export default function TemperatureViewer() {
  const mountRef = useRef(null);
  const sceneRef = useRef(null);
  const rendererRef = useRef(null);
  const cameraRef = useRef(null);
  const controlsRef = useRef(null);
  const pointsRef = useRef(null);
  const highlightMeshRef = useRef(null);
  const animFrameIdRef = useRef(null);
  const initialCameraStateRef = useRef(null);
  const datasetRef = useRef(null);

  const [datasetMeta, setDatasetMeta] = useState(null);
  const [selectedNode, setSelectedNode] = useState(null);
  const [fileName, setFileName] = useState('');
  const [isLoading, setIsLoading] = useState(false);
  const [errorMessage, setErrorMessage] = useState('');
  const [successMessage, setSuccessMessage] = useState('');
  const [pointScale, setPointScale] = useState(12);

  // Initialize Three.js scene
  useEffect(() => {
    const container = mountRef.current;
    if (!container) return;

    const width = container.clientWidth || 600;
    const height = container.clientHeight || 460;

    // 1. Scene
    const scene = new THREE.Scene();
    scene.background = new THREE.Color(0xF7F9FC);
    sceneRef.current = scene;

    // 2. Camera
    const camera = new THREE.PerspectiveCamera(45, width / height, 0.05, 1000);
    camera.position.set(2.2, 2.0, 2.8);
    cameraRef.current = camera;

    // 3. Renderer
    const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: false });
    renderer.setSize(width, height);
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    container.appendChild(renderer.domElement);
    rendererRef.current = renderer;

    // 4. OrbitControls
    const controls = new OrbitControls(camera, renderer.domElement);
    controls.enableDamping = true;
    controls.dampingFactor = 0.08;
    controls.screenSpacePanning = true;
    controlsRef.current = controls;

    // 5. Lighting
    const ambientLight = new THREE.AmbientLight(0xffffff, 0.9);
    scene.add(ambientLight);

    // 6. Helpers (Grid and Axes)
    const gridHelper = new THREE.GridHelper(5, 20, 0xC8D4E8, 0xE5EAF2);
    gridHelper.position.y = -0.005;
    scene.add(gridHelper);

    const axesHelper = new THREE.AxesHelper(1.2);
    scene.add(axesHelper);

    // 7. Click raycasting for interactive point inspection
    const raycaster = new THREE.Raycaster();
    const mouse = new THREE.Vector2();

    const handleCanvasClick = (event) => {
      if (!pointsRef.current || !datasetRef.current) return;
      const rect = renderer.domElement.getBoundingClientRect();
      mouse.x = ((event.clientX - rect.left) / rect.width) * 2 - 1;
      mouse.y = -((event.clientY - rect.top) / rect.height) * 2 + 1;

      // Adjust point raycast threshold based on camera distance
      const b = datasetRef.current.bounds;
      const maxDim = Math.max(b.max_x - b.min_x, b.max_y - b.min_y, b.max_z - b.min_z, 1.0);
      raycaster.params.Points.threshold = Math.max(0.04, maxDim * 0.035);
      raycaster.setFromCamera(mouse, camera);

      const intersects = raycaster.intersectObject(pointsRef.current);
      if (intersects.length > 0) {
        const hit = intersects[0];
        const idx = hit.index;
        const node = datasetRef.current.nodes[idx];
        if (node) {
          setSelectedNode(node);
          updateHighlight(node);
        }
      }
    };

    renderer.domElement.addEventListener('click', handleCanvasClick);

    // 8. Animation loop
    const animate = () => {
      animFrameIdRef.current = requestAnimationFrame(animate);
      controls.update();
      renderer.render(scene, camera);
    };
    animate();

    // 9. ResizeObserver for responsive canvas
    const resizeObserver = new ResizeObserver(() => {
      if (!container || !renderer || !camera) return;
      const nw = container.clientWidth;
      const nh = container.clientHeight;
      if (nw > 0 && nh > 0) {
        camera.aspect = nw / nh;
        camera.updateProjectionMatrix();
        renderer.setSize(nw, nh);
      }
    });
    resizeObserver.observe(container);

    // Cleanup resources
    return () => {
      resizeObserver.disconnect();
      renderer.domElement.removeEventListener('click', handleCanvasClick);
      if (animFrameIdRef.current) cancelAnimationFrame(animFrameIdRef.current);
      if (controls) controls.dispose();

      if (pointsRef.current) {
        scene.remove(pointsRef.current);
        if (pointsRef.current.geometry) pointsRef.current.geometry.dispose();
        if (pointsRef.current.material) pointsRef.current.material.dispose();
      }

      if (highlightMeshRef.current) {
        scene.remove(highlightMeshRef.current);
        if (highlightMeshRef.current.geometry) highlightMeshRef.current.geometry.dispose();
        if (highlightMeshRef.current.material) highlightMeshRef.current.material.dispose();
      }

      if (renderer) {
        renderer.dispose();
        if (container.contains(renderer.domElement)) {
          container.removeChild(renderer.domElement);
        }
      }
    };
  }, []);

  // Update point scale when slider changes
  useEffect(() => {
    if (pointsRef.current && pointsRef.current.material) {
      pointsRef.current.material.size = pointScale;
      pointsRef.current.material.needsUpdate = true;
    }
  }, [pointScale]);

  // Highlight marker at selected point
  const updateHighlight = (node) => {
    const scene = sceneRef.current;
    if (!scene) return;

    if (highlightMeshRef.current) {
      scene.remove(highlightMeshRef.current);
      if (highlightMeshRef.current.geometry) highlightMeshRef.current.geometry.dispose();
      if (highlightMeshRef.current.material) highlightMeshRef.current.material.dispose();
      highlightMeshRef.current = null;
    }

    if (!node) return;

    // Create a wireframe sphere marker around the selected node
    const b = datasetRef.current?.bounds;
    const maxDim = b ? Math.max(b.max_x - b.min_x, b.max_y - b.min_y, b.max_z - b.min_z, 1.0) : 1.0;
    const radius = Math.max(0.025, maxDim * 0.035);

    const geom = new THREE.SphereGeometry(radius, 16, 16);
    const mat = new THREE.MeshBasicMaterial({
      color: 0x202B45,
      wireframe: true,
    });
    const marker = new THREE.Mesh(geom, mat);
    marker.position.set(node.x, node.y, node.z);
    scene.add(marker);
    highlightMeshRef.current = marker;
  };

  // Fit camera to point cloud bounding box
  const fitCameraToDataset = (bounds) => {
    if (!bounds || !cameraRef.current || !controlsRef.current) return;

    const cx = (bounds.min_x + bounds.max_x) * 0.5;
    const cy = (bounds.min_y + bounds.max_y) * 0.5;
    const cz = (bounds.min_z + bounds.max_z) * 0.5;
    const center = new THREE.Vector3(cx, cy, cz);

    const dx = bounds.max_x - bounds.min_x;
    const dy = bounds.max_y - bounds.min_y;
    const dz = bounds.max_z - bounds.min_z;
    const span = Math.max(Math.sqrt(dx * dx + dy * dy + dz * dz), 0.5);

    const fov = cameraRef.current.fov * (Math.PI / 180);
    const distance = (span / Math.sin(fov / 2)) * 0.85;

    const offset = new THREE.Vector3(distance * 0.65, distance * 0.55, distance * 0.85);
    const targetCameraPos = center.clone().add(offset);

    cameraRef.current.position.copy(targetCameraPos);
    cameraRef.current.near = Math.max(0.01, distance / 100);
    cameraRef.current.far = distance * 25;
    cameraRef.current.updateProjectionMatrix();

    controlsRef.current.target.copy(center);
    controlsRef.current.update();

    initialCameraStateRef.current = {
      position: targetCameraPos.clone(),
      target: center.clone(),
    };
  };

  const handleResetView = () => {
    if (!initialCameraStateRef.current || !cameraRef.current || !controlsRef.current) return;
    cameraRef.current.position.copy(initialCameraStateRef.current.position);
    controlsRef.current.target.copy(initialCameraStateRef.current.target);
    controlsRef.current.update();
  };

  // Apply parsed dataset to Three.js scene
  const applyDataset = (data, name) => {
    const scene = sceneRef.current;
    if (!scene || !data || !data.nodes) return;

    datasetRef.current = data;
    setSelectedNode(null);
    updateHighlight(null);

    // Remove existing point cloud
    if (pointsRef.current) {
      scene.remove(pointsRef.current);
      if (pointsRef.current.geometry) pointsRef.current.geometry.dispose();
      if (pointsRef.current.material) pointsRef.current.material.dispose();
      pointsRef.current = null;
    }

    const nodeCount = data.nodes.length;
    const positions = new Float32Array(nodeCount * 3);
    const colors = new Float32Array(nodeCount * 3);

    const minTemp = data.bounds.min_temp;
    const maxTemp = data.bounds.max_temp;
    const tempRange = maxTemp - minTemp;

    for (let i = 0; i < nodeCount; i++) {
      const n = data.nodes[i];
      positions[i * 3 + 0] = n.x;
      positions[i * 3 + 1] = n.y;
      positions[i * 3 + 2] = n.z;

      // Handle constant-temperature datasets safely (avoid div by zero)
      const t = Math.abs(tempRange) > 1e-7 ? (n.temperature - minTemp) / tempRange : 0.5;
      const rgb = getCoolToHotRgb(t);

      colors[i * 3 + 0] = rgb.r;
      colors[i * 3 + 1] = rgb.g;
      colors[i * 3 + 2] = rgb.b;
    }

    const geometry = new THREE.BufferGeometry();
    geometry.setAttribute('position', new THREE.BufferAttribute(positions, 3));
    geometry.setAttribute('color', new THREE.BufferAttribute(colors, 3));

    const circleTex = createCircleTexture();
    const material = new THREE.PointsMaterial({
      size: pointScale,
      vertexColors: true,
      map: circleTex,
      alphaTest: 0.5,
      transparent: true,
      sizeAttenuation: false, // Keep points visible across zoom
    });

    const points = new THREE.Points(geometry, material);
    scene.add(points);
    pointsRef.current = points;

    fitCameraToDataset(data.bounds);
    setDatasetMeta({
      name: name || 'Temperature Point Cloud',
      nodeCount: data.node_count,
      bounds: data.bounds,
    });
  };

  // Upload user CSV file
  const handleFileChange = async (e) => {
    const file = e.target.files?.[0];
    if (!file) return;

    setFileName(file.name);
    setErrorMessage('');
    setSuccessMessage('');

    // Pre-check file size (< 10 MB)
    const MAX_SIZE = 10 * 1024 * 1024;
    if (file.size > MAX_SIZE) {
      setErrorMessage(`Selected file (${(file.size / (1024 * 1024)).toFixed(2)} MB) exceeds 10 MB limit.`);
      return;
    }

    setIsLoading(true);

    try {
      const text = await file.text();
      const result = await uploadTemperatureCsv(text);
      if (result.ok && result.data) {
        applyDataset(result.data, file.name);
        setSuccessMessage(`Successfully loaded '${file.name}' with ${result.data.node_count} validated nodes.`);
      } else {
        setErrorMessage(result.error || 'Failed to parse CSV file.');
      }
    } catch (err) {
      setErrorMessage(`Error reading CSV file: ${err.message}`);
    } finally {
      setIsLoading(false);
      e.target.value = '';
    }
  };

  // Load sample dataset
  const handleLoadSample = async () => {
    setIsLoading(true);
    setErrorMessage('');
    setSuccessMessage('');
    setFileName('sample_temperature.csv');

    try {
      const res = await fetch('/data/sample_temperature.csv');
      let csvText = '';
      if (res.ok) {
        csvText = await res.text();
      } else {
        throw new Error('Could not fetch /data/sample_temperature.csv');
      }

      const result = await uploadTemperatureCsv(csvText);
      if (result.ok && result.data) {
        applyDataset(result.data, 'sample_temperature.csv');
        setSuccessMessage(`Loaded sample thermal dataset (${result.data.node_count} nodes) parsed & validated by C++ backend.`);
      } else {
        setErrorMessage(result.error || 'Failed to parse sample temperature CSV.');
      }
    } catch (err) {
      setErrorMessage(`Error: ${err.message}`);
    } finally {
      setIsLoading(false);
    }
  };

  return (
    <div style={{ display: 'flex', flexDirection: 'column', gap: '1rem' }}>
      {/* Action Toolbar */}
      <div style={{
        display: 'flex',
        flexWrap: 'wrap',
        alignItems: 'center',
        justifyContent: 'space-between',
        gap: '0.75rem',
        backgroundColor: 'var(--bg-app)',
        padding: '0.85rem 1rem',
        borderRadius: '6px',
        border: '1px solid var(--border-color)',
      }}>
        <div style={{ display: 'flex', alignItems: 'center', gap: '0.75rem', flexWrap: 'wrap' }}>
          <label className="btn-primary" style={{ display: 'inline-flex', alignItems: 'center', cursor: 'pointer' }}>
            <span>📁 Upload Temperature CSV</span>
            <input
              type="file"
              accept=".csv"
              onChange={handleFileChange}
              style={{ display: 'none' }}
              disabled={isLoading}
            />
          </label>

          <button
            className="btn-secondary"
            onClick={handleLoadSample}
            disabled={isLoading}
          >
            Load Sample Dataset (125 Nodes)
          </button>

          {datasetMeta && (
            <button
              className="btn-secondary"
              onClick={handleResetView}
            >
              Reset View
            </button>
          )}

          {datasetMeta && (
            <div style={{ display: 'flex', alignItems: 'center', gap: '0.4rem', fontSize: '0.8rem', color: 'var(--text-secondary)' }}>
              <span>Point Size:</span>
              <input
                type="range"
                min="6"
                max="24"
                value={pointScale}
                onChange={(e) => setPointScale(Number(e.target.value))}
                style={{ cursor: 'pointer', width: '80px' }}
              />
              <span>{pointScale}px</span>
            </div>
          )}
        </div>

        {fileName && (
          <div style={{ fontSize: '0.85rem', color: 'var(--text-secondary)' }}>
            Selected: <strong style={{ color: 'var(--text-heading)' }}>{fileName}</strong>
          </div>
        )}
      </div>

      {/* Status Alerts */}
      {isLoading && (
        <div className="alert alert-info">
          Uploading CSV to C++ backend and parsing temperature point cloud...
        </div>
      )}

      {errorMessage && (
        <div className="alert alert-error">
          <strong>Validation Error:</strong> {errorMessage}
        </div>
      )}

      {successMessage && (
        <div className="alert alert-info" style={{ borderColor: 'rgba(22, 163, 106, 0.35)', backgroundColor: 'rgba(22, 163, 106, 0.08)', color: 'var(--color-success)' }}>
          <strong>Success:</strong> {successMessage}
        </div>
      )}

      {/* 3D Canvas Viewport */}
      <div style={{
        position: 'relative',
        width: '100%',
        height: '460px',
        borderRadius: '8px',
        overflow: 'hidden',
        border: '1px solid var(--border-color)',
        backgroundColor: '#F7F9FC',
      }}>
        <div ref={mountRef} style={{ width: '100%', height: '100%', background: '#F7F9FC' }} />

        {/* Viewport Overlay Controls Guide */}
        <div style={{
          position: 'absolute',
          bottom: '10px',
          left: '10px',
          backgroundColor: 'rgba(255, 255, 255, 0.90)',
          padding: '0.4rem 0.75rem',
          borderRadius: '4px',
          fontSize: '0.75rem',
          color: 'var(--text-secondary)',
          pointerEvents: 'none',
          border: '1px solid var(--border-color)',
        }}>
          Left Click: Rotate | Right Click / Shift+Click: Pan | Wheel: Zoom | Click Dot: Inspect Node
        </div>

        {!datasetMeta && !isLoading && (
          <div style={{
            position: 'absolute',
            top: '50%',
            left: '50%',
            transform: 'translate(-50%, -50%)',
            textAlign: 'center',
            color: 'var(--text-secondary)',
            pointerEvents: 'none',
          }}>
            <div style={{ fontSize: '1.75rem', marginBottom: '0.5rem' }}>🌡</div>
            <div style={{ fontSize: '0.95rem', fontWeight: 600, color: 'var(--text-heading)' }}>No Temperature Data Loaded</div>
            <div style={{ fontSize: '0.8rem', marginTop: '0.25rem' }}>Upload a temperature CSV file or click "Load Sample Dataset"</div>
          </div>
        )}
      </div>

      {/* Temperature Legend */}
      {datasetMeta && datasetMeta.bounds && (
        <div style={{
          backgroundColor: 'var(--bg-app)',
          border: '1px solid var(--border-color)',
          borderRadius: '6px',
          padding: '0.85rem 1.25rem',
          display: 'flex',
          flexDirection: 'column',
          gap: '0.5rem',
        }}>
          <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center' }}>
            <span style={{ fontSize: '0.8rem', fontWeight: 700, textTransform: 'uppercase', letterSpacing: '0.04em', color: 'var(--text-secondary)' }}>
              Temperature Colormap Scale (°C)
            </span>
            <span style={{ fontSize: '0.75rem', color: 'var(--text-secondary)' }}>
              Range: ΔT = {(datasetMeta.bounds.max_temp - datasetMeta.bounds.min_temp).toFixed(2)} °C
            </span>
          </div>

          {/* Colormap Bar */}
          <div style={{
            height: '14px',
            borderRadius: '4px',
            background: 'linear-gradient(to right, #2563EB, #06B6D4, #10B981, #F59E0B, #EF4444)',
            border: '1px solid var(--border-color)',
          }} />

          {/* Legend Ticks */}
          <div style={{ display: 'flex', justifyContent: 'space-between', fontSize: '0.78rem', fontWeight: 600, color: 'var(--text-heading)' }}>
            <span>{datasetMeta.bounds.min_temp.toFixed(1)} °C (Min)</span>
            <span>{((datasetMeta.bounds.min_temp + datasetMeta.bounds.max_temp) * 0.5).toFixed(1)} °C</span>
            <span>{datasetMeta.bounds.max_temp.toFixed(1)} °C (Max)</span>
          </div>
        </div>
      )}

      {/* Selected Node Inspection Card */}
      {selectedNode && (
        <div style={{
          backgroundColor: '#FFFFFF',
          border: '1px solid var(--color-primary)',
          borderRadius: '6px',
          padding: '0.85rem 1.25rem',
          boxShadow: 'var(--shadow-sm)',
          display: 'flex',
          flexDirection: 'column',
          gap: '0.5rem',
        }}>
          <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center' }}>
            <span style={{ fontSize: '0.9rem', fontWeight: 700, color: 'var(--color-primary)' }}>
              🎯 Selected Node #{selectedNode.node_id}
            </span>
            <button
              onClick={() => { setSelectedNode(null); updateHighlight(null); }}
              style={{
                background: 'none',
                border: 'none',
                cursor: 'pointer',
                fontSize: '0.8rem',
                color: 'var(--text-secondary)',
              }}
            >
              ✕ Clear Selection
            </button>
          </div>

          <div style={{
            display: 'grid',
            gridTemplateColumns: 'repeat(auto-fit, minmax(130px, 1fr))',
            gap: '0.5rem',
          }}>
            <div className="diagnostic-item">
              <div className="diagnostic-label">Temperature</div>
              <div className="diagnostic-value" style={{ color: 'var(--color-primary)' }}>
                {selectedNode.temperature.toFixed(2)} °C
              </div>
            </div>
            <div className="diagnostic-item">
              <div className="diagnostic-label">X Coordinate</div>
              <div className="diagnostic-value">{selectedNode.x.toFixed(4)} m</div>
            </div>
            <div className="diagnostic-item">
              <div className="diagnostic-label">Y Coordinate</div>
              <div className="diagnostic-value">{selectedNode.y.toFixed(4)} m</div>
            </div>
            <div className="diagnostic-item">
              <div className="diagnostic-label">Z Coordinate</div>
              <div className="diagnostic-value">{selectedNode.z.toFixed(4)} m</div>
            </div>
          </div>
        </div>
      )}

      {/* Dataset Statistics Grid */}
      {datasetMeta && datasetMeta.bounds && (
        <div style={{
          display: 'grid',
          gridTemplateColumns: 'repeat(auto-fit, minmax(170px, 1fr))',
          gap: '0.75rem',
        }}>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Total Nodes</div>
            <div className="diagnostic-value">{datasetMeta.nodeCount.toLocaleString()}</div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Min Temperature</div>
            <div className="diagnostic-value">{datasetMeta.bounds.min_temp.toFixed(2)} °C</div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Max Temperature</div>
            <div className="diagnostic-value">{datasetMeta.bounds.max_temp.toFixed(2)} °C</div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">X Bounds [Min, Max]</div>
            <div className="diagnostic-value">
              [{datasetMeta.bounds.min_x.toFixed(2)}, {datasetMeta.bounds.max_x.toFixed(2)}] m
            </div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Y Bounds [Min, Max]</div>
            <div className="diagnostic-value">
              [{datasetMeta.bounds.min_y.toFixed(2)}, {datasetMeta.bounds.max_y.toFixed(2)}] m
            </div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Z Bounds [Min, Max]</div>
            <div className="diagnostic-value">
              [{datasetMeta.bounds.min_z.toFixed(2)}, {datasetMeta.bounds.max_z.toFixed(2)}] m
            </div>
          </div>
        </div>
      )}
    </div>
  );
}
