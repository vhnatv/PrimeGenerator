// Minimal static file server that sets the cross-origin-isolation headers required
// for SharedArrayBuffer (and therefore Emscripten pthreads). A plain static server
// — e.g. `python -m http.server` — will NOT work: the WASM module needs these two
// headers to enable SharedArrayBuffer.
//
//   Usage:  node serve.js [port]   (default port 8080, serves ./web)

const http = require("http");
const fs = require("fs");
const path = require("path");

const ROOT = path.join(__dirname, "web");
const PORT = Number(process.argv[2]) || 8080;

const MIME = {
  ".html": "text/html; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
  ".mjs": "text/javascript; charset=utf-8",
  ".wasm": "application/wasm",
  ".json": "application/json",
  ".css": "text/css; charset=utf-8",
};

const server = http.createServer((req, res) => {
  // Required for SharedArrayBuffer / pthreads.
  res.setHeader("Cross-Origin-Opener-Policy", "same-origin");
  res.setHeader("Cross-Origin-Embedder-Policy", "require-corp");

  const urlPath = decodeURIComponent(req.url.split("?")[0]);
  let filePath = path.join(ROOT, urlPath === "/" ? "/index.html" : urlPath);

  // Prevent path traversal outside ROOT.
  if (!filePath.startsWith(ROOT)) {
    res.writeHead(403).end("Forbidden");
    return;
  }

  fs.readFile(filePath, (err, data) => {
    if (err) {
      res.writeHead(404).end("Not found: " + urlPath);
      return;
    }
    res.setHeader("Content-Type", MIME[path.extname(filePath)] || "application/octet-stream");
    res.writeHead(200).end(data);
  });
});

server.listen(PORT, () => {
  console.log(`Serving ./web at http://localhost:${PORT}  (COOP/COEP enabled)`);
});
