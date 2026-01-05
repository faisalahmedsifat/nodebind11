const { Mesh, generate_dts } = require('bindings')('geometry_addon');

console.log("🧊 NodeBind11 Geometry Example (TypedArray Support)");
console.log("==================================================");

// Generate TypeScript Definitions
console.log("\n📦 Generated TypeScript Definitions:");
console.log("-------------------------------------");
console.log(generate_dts());
console.log("-------------------------------------");

const mesh = new Mesh("Dragon");
console.log("Initial Object:", mesh.toString());

// 1. Text Map Binding
console.log("\nTesting Map Binding...");
mesh.setMetadata({ "author": "Faisal", "year": "2024" });
const meta = mesh.getMetadata();
console.log("Metadata:", meta);
if (meta.author !== "Faisal") throw new Error("Map binding failed!");

// 2. Test Shared Ptr
console.log("\nTesting Shared Ptr (Clone)...");
const clone = mesh.clone();
console.log("Clone Object:", clone.toString());
if (clone.name !== "Dragon_clone") throw new Error("Clone failed!");

// 3. Test Async
console.log("\nTesting Async Computation...");
(async () => {
    console.log("Starting heavy computation...");
    const start = Date.now();

    // This should NOT block the loop
    const promise = mesh.heavyComputation(5); // 500ms

    console.log("Control returned immediately to JS!");

    // Prove non-blocking
    let ticks = 0;
    const interval = setInterval(() => {
        process.stdout.write(".");
        ticks++;
    }, 50);

    const result = await promise;
    clearInterval(interval);

    const duration = Date.now() - start;
    console.log("\nComputation finished:", result);
    console.log(`Duration: ${duration}ms, Ticks during wait: ${ticks}`);

    if (ticks < 5) throw new Error("Main loop was blocked!");
    console.log("✅ Async works! Main loop remained active.");

    runBenchmark();
})();

function runBenchmark() {
    // Benchmark Parameters
    const VERTEX_COUNT = 1_000_000; // 1 Million Vertices
    const TOTAL_FLOATS = VERTEX_COUNT * 3;

    console.log(`\nAllocating Float32Array for ${VERTEX_COUNT} vertices (${(TOTAL_FLOATS * 4 / 1024 / 1024).toFixed(2)} MB)...`);
    const vertices = new Float32Array(TOTAL_FLOATS);
    for (let i = 0; i < TOTAL_FLOATS; i++) vertices[i] = Math.random();

    console.log("Sending data to C++...");
    console.time("Transfer to C++");
    mesh.setVertices(vertices);
    console.timeEnd("Transfer to C++");

    console.log(`\nProcessing inside C++ (Translate ${VERTEX_COUNT} vertices)...`);
    console.time("Translate");
    mesh.translate(1.0, 2.0, 3.0);
    console.timeEnd("Translate");

    console.log("\nRetrieving data from C++...");
    console.time("Transfer from C++");
    const newVertices = mesh.getVertices();
    console.timeEnd("Transfer from C++");

    console.log(`\nIs Float32Array? ${newVertices instanceof Float32Array}`);
    console.log(`Length match? ${newVertices.length === TOTAL_FLOATS}`);

    // Value verification
    if (Math.abs(newVertices[0] - (vertices[0] + 1.0)) > 0.0001) {
        throw new Error("Translation verification failed!");
    }

    console.log("\n✅ Geometry works! Fast IO confirmed.");
}
