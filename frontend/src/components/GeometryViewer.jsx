import React, { useState, useEffect, useRef } from 'react';
import * as THREE from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';
import { uploadStlGeometry } from '../services/api';

export default function GeometryViewer() {
  const mountRef = useRef(null);
  const sceneRef = useRef(null);
  const rendererRef = useRef(null);
  const cameraRef = useRef(null);
  const controlsRef = useRef(null);
  const meshRef = useRef(null);
  const edgeRef = useRef(null);
  const animFrameIdRef = useRef(null);
  const initialCameraStateRef = useRef(null);

  const [modelMeta, setModelMeta] = useState(null);
  const [fileName, setFileName] = useState('');
  const [isLoading, setIsLoading] = useState(false);
  const [errorMessage, setErrorMessage] = useState('');
  const [successMessage, setSuccessMessage] = useState('');
  const [wireframeMode, setWireframeMode] = useState(false);

  // Initialize Three.js Viewport
  useEffect(() => {
    const container = mountRef.current;
    if (!container) return;

    const width = container.clientWidth || 600;
    const height = container.clientHeight || 420;

    // 1. Scene
    const scene = new THREE.Scene();
    scene.background = new THREE.Color(0x0f172a); // Dark engineering slate
    sceneRef.current = scene;

    // 2. Camera
    const camera = new THREE.PerspectiveCamera(45, width / height, 0.1, 2000);
    camera.position.set(25, 25, 35);
    cameraRef.current = camera;

    // 3. Renderer
    const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: false });
    renderer.setSize(width, height);
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    renderer.toneMapping = THREE.ACESFilmicToneMapping;
    renderer.toneMappingExposure = 1.0;
    container.appendChild(renderer.domElement);
    rendererRef.current = renderer;

    // 4. Orbit Controls (Rotate, Pan, Zoom)
    const controls = new OrbitControls(camera, renderer.domElement);
    controls.enableDamping = true;
    controls.dampingFactor = 0.08;
    controls.screenSpacePanning = true;
    controlsRef.current = controls;

    // 5. Lighting
    const ambientLight = new THREE.AmbientLight(0xffffff, 0.65);
    scene.add(ambientLight);

    const dirLight1 = new THREE.DirectionalLight(0xffffff, 0.85);
    dirLight1.position.set(50, 80, 50);
    scene.add(dirLight1);

    const dirLight2 = new THREE.DirectionalLight(0x38bdf8, 0.45);
    dirLight2.position.set(-50, -30, -50);
    scene.add(dirLight2);

    // 6. Helpers: Ground Grid & Orientation Axes
    const gridHelper = new THREE.GridHelper(50, 20, 0x38bdf8, 0x334155);
    gridHelper.position.y = -0.01;
    scene.add(gridHelper);

    const axesHelper = new THREE.AxesHelper(10);
    scene.add(axesHelper);

    // Animation Loop
    const animate = () => {
      animFrameIdRef.current = requestAnimationFrame(animate);
      controls.update();
      renderer.render(scene, camera);
    };
    animate();

    // 7. Responsive Resizing via ResizeObserver
    const resizeObserver = new ResizeObserver(() => {
      if (!container || !renderer || !camera) return;
      const newWidth = container.clientWidth;
      const newHeight = container.clientHeight;
      if (newWidth > 0 && newHeight > 0) {
        camera.aspect = newWidth / newHeight;
        camera.updateProjectionMatrix();
        renderer.setSize(newWidth, newHeight);
      }
    });
    resizeObserver.observe(container);

    // Cleanup resources on unmount
    return () => {
      resizeObserver.disconnect();
      if (animFrameIdRef.current) {
        cancelAnimationFrame(animFrameIdRef.current);
      }
      if (controls) controls.dispose();

      // Dispose existing mesh and edges
      if (meshRef.current) {
        scene.remove(meshRef.current);
        if (meshRef.current.geometry) meshRef.current.geometry.dispose();
        if (meshRef.current.material) meshRef.current.material.dispose();
      }
      if (edgeRef.current) {
        scene.remove(edgeRef.current);
        if (edgeRef.current.geometry) edgeRef.current.geometry.dispose();
        if (edgeRef.current.material) edgeRef.current.material.dispose();
      }

      if (renderer) {
        renderer.dispose();
        if (container.contains(renderer.domElement)) {
          container.removeChild(renderer.domElement);
        }
      }
    };
  }, []);

  // Update wireframe mode
  useEffect(() => {
    if (meshRef.current && meshRef.current.material) {
      meshRef.current.material.wireframe = wireframeMode;
      meshRef.current.material.needsUpdate = true;
    }
    if (edgeRef.current) {
      edgeRef.current.visible = !wireframeMode;
    }
  }, [wireframeMode]);

  // Fit camera to model bounding sphere
  const fitCameraToModel = (geometry) => {
    if (!geometry || !cameraRef.current || !controlsRef.current) return;

    geometry.computeBoundingSphere();
    const sphere = geometry.boundingSphere;
    if (!sphere) return;

    const radius = sphere.radius || 10;
    const center = sphere.center || new THREE.Vector3(0, 0, 0);

    const fov = cameraRef.current.fov * (Math.PI / 180);
    const distance = (radius / Math.sin(fov / 2)) * 1.35;

    const offset = new THREE.Vector3(distance * 0.7, distance * 0.7, distance * 0.9);
    const targetCameraPos = center.clone().add(offset);

    cameraRef.current.position.copy(targetCameraPos);
    cameraRef.current.near = Math.max(0.1, distance / 100);
    cameraRef.current.far = distance * 20;
    cameraRef.current.updateProjectionMatrix();

    controlsRef.current.target.copy(center);
    controlsRef.current.update();

    // Store state for reset-view button
    initialCameraStateRef.current = {
      position: targetCameraPos.clone(),
      target: center.clone(),
    };
  };

  // Reset view to initial model fit
  const handleResetView = () => {
    if (!initialCameraStateRef.current || !cameraRef.current || !controlsRef.current) return;
    cameraRef.current.position.copy(initialCameraStateRef.current.position);
    controlsRef.current.target.copy(initialCameraStateRef.current.target);
    controlsRef.current.update();
  };

  // Apply parsed geometry from C++ backend into Three.js
  const applyGeometry = (data, name) => {
    const scene = sceneRef.current;
    if (!scene) return;

    // Remove existing mesh and edges
    if (meshRef.current) {
      scene.remove(meshRef.current);
      if (meshRef.current.geometry) meshRef.current.geometry.dispose();
      if (meshRef.current.material) meshRef.current.material.dispose();
      meshRef.current = null;
    }
    if (edgeRef.current) {
      scene.remove(edgeRef.current);
      if (edgeRef.current.geometry) edgeRef.current.geometry.dispose();
      if (edgeRef.current.material) edgeRef.current.material.dispose();
      edgeRef.current = null;
    }

    // Create BufferGeometry from C++ flat arrays
    const geometry = new THREE.BufferGeometry();
    geometry.setAttribute('position', new THREE.Float32BufferAttribute(data.vertices, 3));
    geometry.setAttribute('normal', new THREE.Float32BufferAttribute(data.normals, 3));

    // CAD Shading Material
    const material = new THREE.MeshStandardMaterial({
      color: 0x38bdf8,
      metalness: 0.15,
      roughness: 0.4,
      wireframe: wireframeMode,
      side: THREE.DoubleSide,
    });

    const mesh = new THREE.Mesh(geometry, material);
    scene.add(mesh);
    meshRef.current = mesh;

    // Feature Edges Overlay
    try {
      const edges = new THREE.EdgesGeometry(geometry, 28); // 28 deg threshold
      const lineMaterial = new THREE.LineBasicMaterial({ color: 0x0284c7, linewidth: 1 });
      const edgeLines = new THREE.LineSegments(edges, lineMaterial);
      edgeLines.visible = !wireframeMode;
      scene.add(edgeLines);
      edgeRef.current = edgeLines;
    } catch {
      // Ignore if edges cannot be generated
    }

    // Auto-fit camera
    fitCameraToModel(geometry);

    setModelMeta({
      name: data.name || name || 'STL Model',
      triangleCount: data.triangle_count,
      bbox: data.bounding_box,
    });
  };

  // Handle file input selection
  const handleFileChange = async (e) => {
    const file = e.target.files?.[0];
    if (!file) return;

    setFileName(file.name);
    setErrorMessage('');
    setSuccessMessage('');

    // Pre-check file size (< 20MB)
    const MAX_SIZE_BYTES = 20 * 1024 * 1024;
    if (file.size > MAX_SIZE_BYTES) {
      setErrorMessage(`Selected file (${(file.size / (1024 * 1024)).toFixed(2)} MB) exceeds the 20 MB limit.`);
      return;
    }

    setIsLoading(true);

    try {
      const text = await file.text();
      const result = await uploadStlGeometry(text);

      if (result.ok && result.data) {
        applyGeometry(result.data, file.name);
        setSuccessMessage(`Successfully loaded and validated '${file.name}' (${result.data.triangle_count} triangles).`);
      } else {
        setErrorMessage(result.error || 'Failed to parse STL file.');
      }
    } catch (err) {
      setErrorMessage(`Error reading file: ${err.message}`);
    } finally {
      setIsLoading(false);
      // Reset input value to allow reloading same file
      e.target.value = '';
    }
  };

  // Load sample cube directly
  const handleLoadSampleCube = async () => {
    setIsLoading(true);
    setErrorMessage('');
    setSuccessMessage('');
    setFileName('sample_cube_ascii.stl');

    try {
      // Fetch sample file from data/input/
      const response = await fetch('/data/sample_cube_ascii.stl');
      let stlText = '';
      if (response.ok) {
        stlText = await response.text();
      } else {
        // Fallback synthetic cube matching sample_cube_ascii.stl
        stlText = 
`solid sample_cube
  facet normal 0.0 0.0 1.0
    outer loop
      vertex -5.0 -5.0 5.0
      vertex 5.0 -5.0 5.0
      vertex 5.0 5.0 5.0
    endloop
  endfacet
  facet normal 0.0 0.0 1.0
    outer loop
      vertex -5.0 -5.0 5.0
      vertex 5.0 5.0 5.0
      vertex -5.0 5.0 5.0
    endloop
  endfacet
  facet normal 0.0 0.0 -1.0
    outer loop
      vertex -5.0 -5.0 -5.0
      vertex 5.0 5.0 -5.0
      vertex 5.0 -5.0 -5.0
    endloop
  endfacet
  facet normal 0.0 0.0 -1.0
    outer loop
      vertex -5.0 -5.0 -5.0
      vertex -5.0 5.0 -5.0
      vertex 5.0 5.0 -5.0
    endloop
  endfacet
  facet normal 1.0 0.0 0.0
    outer loop
      vertex 5.0 -5.0 -5.0
      vertex 5.0 5.0 5.0
      vertex 5.0 -5.0 5.0
    endloop
  endfacet
  facet normal 1.0 0.0 0.0
    outer loop
      vertex 5.0 -5.0 -5.0
      vertex 5.0 5.0 -5.0
      vertex 5.0 5.0 5.0
    endloop
  endfacet
  facet normal -1.0 0.0 0.0
    outer loop
      vertex -5.0 -5.0 -5.0
      vertex -5.0 -5.0 5.0
      vertex -5.0 5.0 5.0
    endloop
  endfacet
  facet normal -1.0 0.0 0.0
    outer loop
      vertex -5.0 -5.0 -5.0
      vertex -5.0 5.0 5.0
      vertex -5.0 5.0 -5.0
    endloop
  endfacet
  facet normal 0.0 1.0 0.0
    outer loop
      vertex -5.0 5.0 -5.0
      vertex 5.0 5.0 5.0
      vertex 5.0 5.0 -5.0
    endloop
  endfacet
  facet normal 0.0 1.0 0.0
    outer loop
      vertex -5.0 5.0 -5.0
      vertex -5.0 5.0 5.0
      vertex 5.0 5.0 5.0
    endloop
  endfacet
  facet normal 0.0 -1.0 0.0
    outer loop
      vertex -5.0 -5.0 -5.0
      vertex 5.0 -5.0 -5.0
      vertex 5.0 -5.0 5.0
    endloop
  endfacet
  facet normal 0.0 -1.0 0.0
    outer loop
      vertex -5.0 -5.0 -5.0
      vertex 5.0 -5.0 5.0
      vertex -5.0 -5.0 5.0
    endloop
  endfacet
endsolid sample_cube`;
      }

      // Send to C++ backend
      const result = await uploadStlGeometry(stlText);
      if (result.ok && result.data) {
        applyGeometry(result.data, 'sample_cube_ascii.stl');
        setSuccessMessage(`Loaded sample cube (12 triangles) parsed and validated by C++ backend.`);
      } else {
        setErrorMessage(result.error || 'Failed to parse sample cube.');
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
        backgroundColor: 'var(--bg-primary)',
        padding: '0.85rem 1rem',
        borderRadius: '6px',
        border: '1px solid var(--border-color)',
      }}>
        <div style={{ display: 'flex', alignItems: 'center', gap: '0.75rem', flexWrap: 'wrap' }}>
          <label className="btn-primary" style={{ display: 'inline-flex', alignItems: 'center', cursor: 'pointer' }}>
            <span>📁 Select ASCII STL File</span>
            <input
              type="file"
              accept=".stl"
              onChange={handleFileChange}
              style={{ display: 'none' }}
              disabled={isLoading}
            />
          </label>

          <button
            className="btn-primary"
            style={{ backgroundColor: 'var(--bg-tertiary)', color: 'var(--text-main)' }}
            onClick={handleLoadSampleCube}
            disabled={isLoading}
          >
            Load Sample Cube
          </button>

          {modelMeta && (
            <button
              className="btn-primary"
              style={{ backgroundColor: 'var(--bg-tertiary)', color: 'var(--text-main)' }}
              onClick={handleResetView}
            >
              Reset View
            </button>
          )}

          {modelMeta && (
            <label style={{ display: 'flex', alignItems: 'center', gap: '0.4rem', fontSize: '0.85rem', color: 'var(--text-muted)', cursor: 'pointer' }}>
              <input
                type="checkbox"
                checked={wireframeMode}
                onChange={(e) => setWireframeMode(e.target.checked)}
              />
              Wireframe
            </label>
          )}
        </div>

        {fileName && (
          <div style={{ fontSize: '0.85rem', color: 'var(--text-muted)' }}>
            Selected: <strong style={{ color: 'var(--text-main)' }}>{fileName}</strong>
          </div>
        )}
      </div>

      {/* Notifications */}
      {isLoading && (
        <div className="alert alert-info">
          Uploading STL to C++ backend and parsing geometry...
        </div>
      )}

      {errorMessage && (
        <div className="alert alert-error">
          <strong>Validation Error:</strong> {errorMessage}
        </div>
      )}

      {successMessage && (
        <div className="alert alert-info" style={{ borderColor: 'rgba(34, 197, 94, 0.4)', backgroundColor: 'rgba(34, 197, 94, 0.1)', color: '#86efac' }}>
          <strong>Success:</strong> {successMessage}
        </div>
      )}

      {/* 3D Viewport Canvas Container */}
      <div style={{
        position: 'relative',
        width: '100%',
        height: '480px',
        borderRadius: '8px',
        overflow: 'hidden',
        border: '1px solid var(--border-color)',
        backgroundColor: '#0f172a',
      }}>
        <div ref={mountRef} style={{ width: '100%', height: '100%' }} />

        {/* Viewport Overlay Controls Guide */}
        <div style={{
          position: 'absolute',
          bottom: '10px',
          left: '10px',
          backgroundColor: 'rgba(15, 23, 42, 0.85)',
          padding: '0.4rem 0.75rem',
          borderRadius: '4px',
          fontSize: '0.75rem',
          color: 'var(--text-muted)',
          pointerEvents: 'none',
          border: '1px solid var(--border-color)',
        }}>
          Left Click: Rotate | Right Click / Shift+Click: Pan | Wheel: Zoom
        </div>

        {!modelMeta && !isLoading && (
          <div style={{
            position: 'absolute',
            top: '50%',
            left: '50%',
            transform: 'translate(-50%, -50%)',
            textAlign: 'center',
            color: 'var(--text-muted)',
            pointerEvents: 'none',
          }}>
            <div style={{ fontSize: '1.75rem', marginBottom: '0.5rem' }}>📐</div>
            <div style={{ fontSize: '0.95rem', fontWeight: 600 }}>No 3D Geometry Loaded</div>
            <div style={{ fontSize: '0.8rem', marginTop: '0.25rem' }}>Select an ASCII STL file or click "Load Sample Cube"</div>
          </div>
        )}
      </div>

      {/* Metadata & Geometry Diagnostics */}
      {modelMeta && modelMeta.bbox && (
        <div style={{
          display: 'grid',
          gridTemplateColumns: 'repeat(auto-fit, minmax(200px, 1fr))',
          gap: '1rem',
        }}>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Model Solid Name</div>
            <div className="diagnostic-value">{modelMeta.name}</div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Triangle Count</div>
            <div className="diagnostic-value">{modelMeta.triangleCount.toLocaleString()}</div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Bounding Box Dimensions (Lx, Ly, Lz)</div>
            <div className="diagnostic-value">
              {modelMeta.bbox.size[0].toFixed(2)} &times; {modelMeta.bbox.size[1].toFixed(2)} &times; {modelMeta.bbox.size[2].toFixed(2)}
            </div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Bounding Box Min</div>
            <div className="diagnostic-value">
              [{modelMeta.bbox.min.map(v => v.toFixed(2)).join(', ')}]
            </div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Bounding Box Max</div>
            <div className="diagnostic-value">
              [{modelMeta.bbox.max.map(v => v.toFixed(2)).join(', ')}]
            </div>
          </div>
          <div className="diagnostic-item">
            <div className="diagnostic-label">Geometric Center</div>
            <div className="diagnostic-value">
              [{modelMeta.bbox.center.map(v => v.toFixed(2)).join(', ')}]
            </div>
          </div>
        </div>
      )}

      {modelMeta && (
        <div style={{ fontSize: '0.78rem', color: 'var(--text-muted)', marginTop: '0.25rem', fontStyle: 'italic' }}>
          Note: Dimensions and bounding box coordinates are unitless scalars per the ASCII STL specification until a specific unit convention (e.g. mm or m) is configured.
        </div>
      )}
    </div>
  );
}
