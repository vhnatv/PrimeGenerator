// PrimeService — camelCase JavaScript wrapper around the embind PrimeGenerator.
//
// The C++ worker thread does the actual computation; this class only adapts the
// PascalCase WASM exports to a friendly camelCase API and polls progress on the
// browser's animation frames (cheap, and keeps the main thread free).

import createPrimeModule from "./prime.js";

export class PrimeService {
  // Loads and instantiates the WASM module. Use: const svc = await PrimeService.create();
  static async create() {
    const module = await createPrimeModule();
    return new PrimeService(module);
  }

  constructor(module) {
    this._module = module;
    this._gen = new module.PrimeGenerator();
  }

  // Starts a run for primes below `limit`. Returns a Promise that resolves with
  // { count, status } when the computation finishes (or is cancelled). `onProgress`,
  // if given, is called with an integer 0..100 as the worker makes progress.
  start(limit, { onProgress } = {}) {
    const n = Number(limit);
    if (!Number.isInteger(n) || n < 0) {
      return Promise.reject(new RangeError("limit must be a non-negative integer"));
    }
    if (!this._gen.Start(n)) {
      return Promise.reject(new Error("a computation is already running"));
    }
    return new Promise((resolve) => {
      const tick = () => {
        onProgress?.(this._gen.GetProgress());
        if (this._gen.IsRunning()) {
          requestAnimationFrame(tick);
        } else {
          onProgress?.(this._gen.GetProgress());
          resolve({ count: this._gen.GetCount(), status: this.status() });
        }
      };
      requestAnimationFrame(tick);
    });
  }

  // Requests cancellation of the in-flight run.
  cancel() {
    this._gen.Cancel();
  }

  // Current progress, 0..100.
  progress() {
    return this._gen.GetProgress();
  }

  // Current status as a lowercase string: "idle" | "running" | "done" | "cancelled".
  status() {
    const s = this._gen.GetStatus();
    const E = this._module.PrimeStatus;
    if (s === E.Idle) return "idle";
    if (s === E.Running) return "running";
    if (s === E.Done) return "done";
    if (s === E.Cancelled) return "cancelled";
    return "unknown";
  }

  // Number of primes found in the last completed run.
  count() {
    return this._gen.GetCount();
  }

  // The primes found, as a plain JS Array. Copies out of the WASM vector and frees it.
  getPrimes() {
    const vec = this._gen.GetPrimes();
    const out = new Array(vec.size());
    for (let i = 0; i < out.length; i++) out[i] = vec.get(i);
    vec.delete(); // release the temporary embind vector
    return out;
  }

  // Frees the underlying C++ object. Call when done with the service.
  dispose() {
    this._gen.delete();
    this._gen = null;
  }
}
