import { useEffect, useRef, useState } from 'react';
import * as THREE from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';
import type { Product } from '../services/api';

interface ProductViewer3DProps {
  product: Pick<Product, 'name' | 'brand' | 'category' | 'dosageForm' | 'prescriptionRequired'>;
}

function buildProductMesh(product: ProductViewer3DProps['product']): THREE.Group {
  const group = new THREE.Group();
  const form = (product.dosageForm || '').toLowerCase();
  const name = product.name.toLowerCase();

  if (form.includes('device')) {
    // Clinical digital monitor / thermometer body
    const bodyMat = new THREE.MeshStandardMaterial({ color: 0xf8fafc, roughness: 0.35, metalness: 0.1 });
    const trimMat = new THREE.MeshStandardMaterial({ color: 0x0f2438, roughness: 0.4, metalness: 0.25 });
    const screenMat = new THREE.MeshStandardMaterial({
      color: 0x0d9488,
      emissive: 0x0f766e,
      emissiveIntensity: 0.35,
      roughness: 0.2,
    });

    const chassis = new THREE.Mesh(new THREE.BoxGeometry(1.7, 2.2, 0.48), bodyMat);
    group.add(chassis);

    const bezel = new THREE.Mesh(new THREE.BoxGeometry(1.36, 1.05, 0.08), trimMat);
    bezel.position.set(0, 0.38, 0.24);
    group.add(bezel);

    const screen = new THREE.Mesh(new THREE.PlaneGeometry(1.22, 0.88), screenMat);
    screen.position.set(0, 0.38, 0.285);
    group.add(screen);

    const btn = new THREE.Mesh(new THREE.CylinderGeometry(0.19, 0.19, 0.08, 32), trimMat);
    btn.rotation.x = Math.PI / 2;
    btn.position.set(0, -0.58, 0.26);
    group.add(btn);
  } else if (name.includes('first aid')) {
    // Medical first-aid case
    const caseMat = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: 0.35 });
    const crossMat = new THREE.MeshStandardMaterial({ color: 0x0d9488, roughness: 0.3 });
    const latchMat = new THREE.MeshStandardMaterial({ color: 0x0f2438, roughness: 0.4, metalness: 0.3 });

    const box = new THREE.Mesh(new THREE.BoxGeometry(2.1, 1.55, 0.72), caseMat);
    group.add(box);

    const handle = new THREE.Mesh(new THREE.TorusGeometry(0.28, 0.055, 16, 32, Math.PI), latchMat);
    handle.position.set(0, 0.78, 0);
    group.add(handle);

    const crossV = new THREE.Mesh(new THREE.BoxGeometry(0.22, 0.75, 0.06), crossMat);
    crossV.position.set(0, 0, 0.37);
    const crossH = new THREE.Mesh(new THREE.BoxGeometry(0.75, 0.22, 0.06), crossMat);
    crossH.position.set(0, 0, 0.37);
    group.add(crossV, crossH);
  } else if (form.includes('capsule') || product.prescriptionRequired) {
    // Amber Rx pharmacy bottle with safety cap & wrap-around label
    const amberMat = new THREE.MeshPhysicalMaterial({
      color: 0xb45309,
      roughness: 0.22,
      metalness: 0.05,
      clearcoat: 0.7,
    });
    const capMat = new THREE.MeshStandardMaterial({ color: 0xf8fafc, roughness: 0.4 });
    const labelMat = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: 0.55 });
    const bandMat = new THREE.MeshStandardMaterial({
      color: product.prescriptionRequired ? 0x0f2438 : 0x0d9488,
      roughness: 0.4,
    });

    const bottle = new THREE.Mesh(new THREE.CylinderGeometry(0.72, 0.72, 1.85, 40), amberMat);
    bottle.position.y = -0.1;
    group.add(bottle);

    const neck = new THREE.Mesh(new THREE.CylinderGeometry(0.54, 0.68, 0.28, 36), amberMat);
    neck.position.y = 0.92;
    group.add(neck);

    const cap = new THREE.Mesh(new THREE.CylinderGeometry(0.62, 0.62, 0.38, 36), capMat);
    cap.position.y = 1.22;
    group.add(cap);

    const label = new THREE.Mesh(new THREE.CylinderGeometry(0.735, 0.735, 1.05, 40, 1, true, -1.2, 2.4), labelMat);
    label.position.y = -0.1;
    group.add(label);

    const band = new THREE.Mesh(new THREE.CylinderGeometry(0.74, 0.74, 0.18, 40, 1, true, -1.2, 2.4), bandMat);
    band.position.y = 0.33;
    group.add(band);
  } else {
    // Blister pack with metallic backing and 6 tablets
    const foilMat = new THREE.MeshStandardMaterial({ color: 0xe2e8f0, roughness: 0.3, metalness: 0.65 });
    const pillMat = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: 0.25 });
    const accentMat = new THREE.MeshStandardMaterial({ color: 0x0d9488, roughness: 0.35 });

    const card = new THREE.Mesh(new THREE.BoxGeometry(1.7, 2.25, 0.12), foilMat);
    group.add(card);

    const strip = new THREE.Mesh(new THREE.BoxGeometry(1.71, 0.28, 0.13), accentMat);
    strip.position.y = 0.85;
    group.add(strip);

    for (let row = 0; row < 3; row++) {
      for (let col = 0; col < 2; col++) {
        const pill = new THREE.Mesh(new THREE.CylinderGeometry(0.24, 0.24, 0.16, 24), pillMat);
        pill.rotation.x = Math.PI / 2;
        pill.position.set(col === 0 ? -0.4 : 0.4, 0.32 - row * 0.56, 0.11);
        group.add(pill);
      }
    }
  }

  return group;
}

export default function ProductViewer3D({ product }: ProductViewer3DProps) {
  const containerRef = useRef<HTMLDivElement | null>(null);
  const [autoRotate, setAutoRotate] = useState(true);
  const autoRotateRef = useRef(true);

  useEffect(() => {
    autoRotateRef.current = autoRotate;
  }, [autoRotate]);

  useEffect(() => {
    const container = containerRef.current;
    if (!container) return;

    const width = container.clientWidth || 360;
    const height = container.clientHeight || 288;

    const scene = new THREE.Scene();
    scene.background = new THREE.Color(0xf7f9fb);

    const camera = new THREE.PerspectiveCamera(40, width / height, 0.1, 100);
    camera.position.set(2.4, 1.5, 3.6);

    const renderer = new THREE.WebGLRenderer({ antialias: true });
    renderer.setSize(width, height);
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    container.innerHTML = '';
    container.appendChild(renderer.domElement);

    const controls = new OrbitControls(camera, renderer.domElement);
    controls.enableDamping = true;
    controls.dampingFactor = 0.08;
    controls.minDistance = 2.2;
    controls.maxDistance = 6.5;

    const ambient = new THREE.AmbientLight(0xffffff, 0.85);
    const keyLight = new THREE.DirectionalLight(0xffffff, 1.2);
    keyLight.position.set(4, 6, 5);
    const rimLight = new THREE.DirectionalLight(0x99f6e4, 0.55);
    rimLight.position.set(-4, -2, -3);
    scene.add(ambient, keyLight, rimLight);

    const meshGroup = buildProductMesh(product);
    scene.add(meshGroup);

    const grid = new THREE.GridHelper(4.5, 10, 0xcbd5e1, 0xe2e8f0);
    grid.position.y = -1.35;
    scene.add(grid);

    let frameId = 0;
    const animate = () => {
      frameId = requestAnimationFrame(animate);
      if (autoRotateRef.current) {
        meshGroup.rotation.y += 0.008;
      }
      controls.update();
      renderer.render(scene, camera);
    };
    animate();

    const handleResize = () => {
      if (!container) return;
      const w = container.clientWidth || 360;
      const h = container.clientHeight || 288;
      camera.aspect = w / h;
      camera.updateProjectionMatrix();
      renderer.setSize(w, h);
    };
    window.addEventListener('resize', handleResize);

    return () => {
      window.removeEventListener('resize', handleResize);
      cancelAnimationFrame(frameId);
      controls.dispose();
      renderer.dispose();
    };
  }, [product]);

  return (
    <div className="relative">
      <div
        ref={containerRef}
        className="h-72 w-full rounded-lg border border-navy-200 overflow-hidden cursor-grab active:cursor-grabbing"
      />
      <div className="mt-2.5 flex items-center justify-between text-[11px] text-navy-500">
        <span>Drag to rotate • Scroll to zoom</span>
        <button
          type="button"
          onClick={() => setAutoRotate((r) => !r)}
          className="px-2.5 py-1 rounded border border-navy-200 bg-soft-grey text-navy-700 font-medium hover:border-teal cursor-pointer"
        >
          {autoRotate ? 'Pause Spin' : 'Auto Spin'}
        </button>
      </div>
    </div>
  );
}
