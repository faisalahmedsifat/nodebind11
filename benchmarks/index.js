const { Overhead } = require('bindings')('overhead_addon');
const { Matrix } = require('bindings')('matrix_addon');

// Metrics util
function fmt(n) { return n.toFixed(2); }

function bench(name, runs, fn) {
    const start = process.hrtime.bigint();
    for (let i = 0; i < runs; i++) fn();
    const end = process.hrtime.bigint();
    const ns = Number(end - start) / runs;
    const ops = 1e9 / ns;

    // Formatting
    const opsStr = (ops / 1e6).toFixed(2) + " M/s";
    console.log(`${name.padEnd(25)} | ${runs.toString().padEnd(8)} | ${ns.toFixed(2)} ns/op | ${opsStr}`);
    return ops;
}

async function run() {
    console.log("===============================================================================");
    console.log("🚀 NodeBind11 Benchmarks");
    console.log("===============================================================================");

    // -------------------------------------------------------------------------
    // Tier 1: Overhead
    // -------------------------------------------------------------------------
    console.log("\n[Tier 1: Micro-Benchmarks (Overhead)]");
    console.log(`Test                      | Runs     | Latency    | Throughput`);
    console.log(`--------------------------|----------|------------|-----------`);

    const ov = new Overhead();

    // Baseline: Pure JS empty function
    const jsNoop = () => { };
    const jsAdd = (a, b) => a + b;

    bench("JS: noop()", 10_000_000, () => jsNoop());
    bench("C++: noop()", 10_000_000, () => ov.noop());

    bench("JS: add(1, 2)", 10_000_000, () => jsAdd(1, 2));
    bench("C++: add(1, 2)", 10_000_000, () => ov.add(1, 2));

    // Array Overhead
    const vec = new Float32Array(1000);
    for (let i = 0; i < 1000; i++) vec[i] = 1.0;

    bench("C++: sum_vector(1k)", 100_000, () => ov.sum_vector(vec));

    // Callback Overhead
    console.log("\n[Tier 1.5: Callback Overhead]");
    try {
        const { CallbackBench } = require('bindings')('callback_addon');
        const cb = new CallbackBench();

        // JS -> C++ -> JS callback
        bench("C++ invokeVoid()", 100_000, () => cb.invokeVoid(() => { }));
        bench("C++ invokeCompute()", 100_000, () => cb.invokeCompute((a, b) => a + b));

        // Transform array with callback
        const arr = new Float32Array(100);
        for (let i = 0; i < 100; i++) arr[i] = i;
        bench("C++ transform(100)", 10_000, () => cb.invokeTransform(Array.from(arr), x => x * 2));
    } catch (e) {
        console.log("Skipping Callback Bench:", e.message);
    }

    // ThreadSafeCallback (async from worker threads)
    console.log("\n[Tier 1.6: ThreadSafeCallback Latency]");
    try {
        const { AsyncBench } = require('bindings')('asyncbench_addon');
        const ab = new AsyncBench();

        // Sync roundtrip (blocking TSFN call)
        bench("TSFN syncRoundtrip()", 10_000, () => ab.syncRoundtrip(() => { }));

        // Async batch throughput test
        console.log("Async batch test (1000 callbacks from threads)...");
        const start = Date.now();
        let received = 0;
        ab.asyncBatch(1000, (i) => {
            received++;
            if (received === 1000) {
                const elapsed = Date.now() - start;
                console.log(`  1000 async callbacks: ${elapsed}ms (${(1000 / elapsed * 1000).toFixed(0)} cb/s)`);
            }
        });

        // Wait for async to complete
        await new Promise(r => setTimeout(r, 200));
    } catch (e) {
        console.log("Skipping AsyncBench:", e.message);
    }

    // -------------------------------------------------------------------------
    // Tier 2: Compute (Matrix Multiplication)
    // -------------------------------------------------------------------------
    console.log("\n[Tier 2: Compute (Matrix Multiplication N=500)]");

    const N = 500;

    // Setup JS Matrix (1D array for fairness)
    const jsMatA = new Float64Array(N * N).fill(1.0);
    const jsMatB = new Float64Array(N * N).fill(1.0);
    const jsRes = new Float64Array(N * N);

    function multiplyJS(n, a, b, res) {
        for (let i = 0; i < n; i++) {
            for (let k = 0; k < n; k++) {
                let r = a[i * n + k];
                for (let j = 0; j < n; j++) {
                    res[i * n + j] += r * b[k * n + j];
                }
            }
        }
    }

    // Warmup & Measure JS
    console.log("Running JS Matrix Mult (Native Loop)...");
    const startJS = Date.now();
    multiplyJS(N, jsMatA, jsMatB, jsRes);
    const timeJS = Date.now() - startJS;
    console.log(`JS Time: ${timeJS}ms`);

    // Setup C++ Matrix
    console.log("Running C++ Matrix Mult (std::vector)...");
    const cppMatA = new Matrix(N, N); cppMatA.fill(1.0);
    const cppMatB = new Matrix(N, N); cppMatB.fill(1.0);

    const startCPP = Date.now();
    const cppRes = cppMatA.multiply(cppMatB); // Returns shared_ptr<Matrix>
    const timeCPP = Date.now() - startCPP;
    console.log(`C++ Time: ${timeCPP}ms`);

    // Verification
    const diff = Math.abs(cppRes.get(0, 0) - jsRes[0]);
    if (diff > 0.001) console.error("⚠️  Result Mismatch!", cppRes.get(0, 0), jsRes[0]);


    const speedup = (timeJS / timeCPP).toFixed(2);
    console.log(`\n⚡ Speedup: ${speedup}x`);

    // -------------------------------------------------------------------------
    // Tier 2.5: Image Processing (Resize)
    // -------------------------------------------------------------------------
    console.log("\n[Tier 2.5: Image Processing (Resize 1000x1000 -> 500x500)]");
    try {
        const { ImageProcessor } = require('bindings')('image_addon');
        const imgProc = new ImageProcessor();

        // Create 1000x1000 RGB image
        const W = 1000, H = 1000, C = 3;
        const inputImg = new Uint8Array(W * H * C).fill(100);
        const newW = 500, newH = 500;

        // JS Baseline (Naive Nearest Neighbor for comparison fairness, or linear if we wanted to be rigorous)
        // Note: JS performing bilinear resize manually is excruciatingly slow. 
        // We will do a simple nearest-neighbor skip for JS to give it a *fighting chance*.
        // Even with NN, C++ linear should beat it.
        const jsResize = (src, w, h, c, nw, nh) => {
            const out = new Uint8Array(nw * nh * c);
            const x_ratio = w / nw;
            const y_ratio = h / nh;
            for (let i = 0; i < nh; i++) {
                for (let j = 0; j < nw; j++) {
                    const px = Math.floor(j * x_ratio);
                    const py = Math.floor(i * y_ratio);
                    const srcIdx = (py * w + px) * c;
                    const dstIdx = (i * nw + j) * c;
                    out[dstIdx] = src[srcIdx];
                    out[dstIdx + 1] = src[srcIdx + 1];
                    out[dstIdx + 2] = src[srcIdx + 2];
                }
            }
            return out;
        };

        console.log("Running JS Resize (Nearest Neighbor)...");
        const startImgJS = Date.now();
        jsResize(inputImg, W, H, C, newW, newH);
        const timeImgJS = Date.now() - startImgJS;
        console.log(`JS Time: ${timeImgJS}ms`);

        console.log("Running C++ Resize (stb_image_resize Linear SIMD)...");
        const startImgCPP = Date.now();
        imgProc.resize(inputImg, W, H, C, newW, newH); // Actually doing cleaner Bi-Linear!
        const timeImgCPP = Date.now() - startImgCPP;
        console.log(`C++ Time: ${timeImgCPP}ms`);
        console.log(`\n⚡ Speedup: ${(timeImgJS / timeImgCPP).toFixed(2)}x`);

    } catch (e) {
        console.log("Skipping Image Setup (Build failed or missing deps):", e.message);
    }

    // -------------------------------------------------------------------------
    // Tier 2.5: JSON Parsing
    // -------------------------------------------------------------------------
    console.log("\n[Tier 2.5: JSON Parsing (1MB Payload)]");
    try {
        const { JsonParser } = require('bindings')('json_addon');
        const jsonProc = new JsonParser();

        // Create 1MB JSON
        const ITEM_COUNT = 5000;
        let jsonStr = "[";
        for (let i = 0; i < ITEM_COUNT; i++) {
            jsonStr += `{"user":{"screen_name":"user${i}","id":${i}},"text":"some text content here to make it longer"},`;
        }
        jsonStr += `{"user":{"screen_name":"last","id":0}}]`;

        console.log(`Payload Size: ${(jsonStr.length / 1024).toFixed(2)} KB`);

        console.log("Running JS JSON.parse...");
        const startJsonJS = process.hrtime.bigint();
        let countJS = 0;
        const runs = 100;
        for (let k = 0; k < runs; k++) {
            const arr = JSON.parse(jsonStr);
            for (let item of arr) if (item.user.screen_name) countJS++;
        }
        const timeJsonJS = Number(process.hrtime.bigint() - startJsonJS) / 1e6; // ms
        console.log(`JS Time (${runs} runs): ${timeJsonJS.toFixed(2)}ms`);

        console.log("Running C++ simdjson...");
        const startJsonCPP = process.hrtime.bigint();
        const runsCPP = 100;
        for (let k = 0; k < runsCPP; k++) {
            jsonProc.parseUsers(jsonStr);
        }
        const timeJsonCPP = Number(process.hrtime.bigint() - startJsonCPP) / 1e6; // ms
        console.log(`C++ Time (${runsCPP} runs): ${timeJsonCPP.toFixed(2)}ms`);

        console.log(`\n⚡ Speedup: ${(timeJsonJS / timeJsonCPP).toFixed(2)}x`);

    } catch (e) {
        console.log("Skipping JSON Setup:", e.message);
    }

    // -------------------------------------------------------------------------
    // Tier 3: Audio DSP (Real-time Constraint)
    // -------------------------------------------------------------------------
    console.log("\n[Tier 3: Extreme Audio DSP (1000-Band EQ + Reverb, 10000 blocks)]");
    try {
        const { AudioProcessor, AudioProcessorAVX2 } = require('bindings')('audio_addon');
        const audioProc = new AudioProcessor();
        const audioProcAVX2 = new AudioProcessorAVX2();

        const BUFFER_SIZE = 128;
        const inputBuffer = new Float32Array(BUFFER_SIZE);
        for (let i = 0; i < BUFFER_SIZE; i++) inputBuffer[i] = (Math.random() * 2.0) - 1.0;

        // JS Implementation
        class JSFilter {
            constructor() {
                this.x1 = 0; this.x2 = 0; this.y1 = 0; this.y2 = 0;
                this.set(0.003, 0.006, 0.003, 1.0, -1.8, 0.85);
            }
            set(b0, b1, b2, a0, a1, a2) {
                this.b0 = b0 / a0; this.b1 = b1 / a0; this.b2 = b2 / a0; this.a1 = a1 / a0; this.a2 = a2 / a0;
            }
            process(inVal) {
                const out = this.b0 * inVal + this.b1 * this.x1 + this.b2 * this.x2 - this.a1 * this.y1 - this.a2 * this.y2;
                this.x2 = this.x1; this.x1 = inVal;
                this.y2 = this.y1; this.y1 = out;
                return out;
            }
        }

        const filters = Array(1000).fill(null).map(() => new JSFilter());
        const delayLine = new Float32Array(22050).fill(0.0);
        let writePos = 0;
        const outputBufferJS = new Float32Array(BUFFER_SIZE);

        const jsAudioProcess = (input, output) => {
            output.set(input);
            for (let f = 0; f < 1000; f++) {
                const filter = filters[f];
                for (let i = 0; i < BUFFER_SIZE; i++) {
                    output[i] = filter.process(output[i]);
                }
            }
            for (let i = 0; i < BUFFER_SIZE; i++) {
                const delayed = delayLine[writePos];
                delayLine[writePos] = output[i] + (delayed * 0.5);
                output[i] += delayed * 0.3;
                writePos = (writePos + 1) % 22050;
            }
        };

        const BLOCKS_TO_PROCESS = 10000;
        console.log(`Processing ${BLOCKS_TO_PROCESS} audio blocks...`);

        // Run JS
        const startAudioJS = process.hrtime.bigint();
        for (let i = 0; i < BLOCKS_TO_PROCESS; i++) jsAudioProcess(inputBuffer, outputBufferJS);
        const timeAudioJS = Number(process.hrtime.bigint() - startAudioJS) / 1e6;

        // Run C++ Scalar
        const outputBufferCPP = new Float32Array(BUFFER_SIZE);
        const startAudioCPP = process.hrtime.bigint();
        for (let i = 0; i < BLOCKS_TO_PROCESS; i++) audioProc.processBlock(inputBuffer, outputBufferCPP);
        const timeAudioCPP = Number(process.hrtime.bigint() - startAudioCPP) / 1e6;

        // Run C++ AVX2
        const outputBufferAVX2 = new Float32Array(BUFFER_SIZE);
        const startAudioAVX2 = process.hrtime.bigint();
        for (let i = 0; i < BLOCKS_TO_PROCESS; i++) audioProcAVX2.processBlock(inputBuffer, outputBufferAVX2);
        const timeAudioAVX2 = Number(process.hrtime.bigint() - startAudioAVX2) / 1e6;

        // Stats
        const msPerBlockJS = timeAudioJS / BLOCKS_TO_PROCESS;
        const msPerBlockCPP = timeAudioCPP / BLOCKS_TO_PROCESS;
        const msPerBlockAVX2 = timeAudioAVX2 / BLOCKS_TO_PROCESS;

        console.log(`\n🎯 Results (per block):`);
        console.log(`  JS:         ${msPerBlockJS.toFixed(3)} ms`);
        console.log(`  C++ Scalar: ${msPerBlockCPP.toFixed(3)} ms`);
        console.log(`  C++ AVX2:   ${msPerBlockAVX2.toFixed(3)} ms`);

        console.log(`\n⚡ Speedups (per-block):`);
        console.log(`  Scalar vs JS: ${(timeAudioJS / timeAudioCPP).toFixed(2)}x`);
        console.log(`  AVX2 vs JS:   ${(timeAudioJS / timeAudioAVX2).toFixed(2)}x`);
        console.log(`  AVX2 vs Scalar: ${(timeAudioCPP / timeAudioAVX2).toFixed(2)}x`);

        // --- Parallel Batch Processing ---
        console.log("\n[Parallel Audio Batch Processing]");
        const { AudioProcessorParallel } = require('bindings')('audio_addon');
        const audioProcPar = new AudioProcessorParallel();
        const streams = audioProcPar.getStreamCount();
        console.log(`Parallel streams: ${streams}`);

        // Create batch: 1000 blocks × 128 samples (smaller for reasonable runtime)
        const BATCH_BLOCKS = 1000;
        const batchInput = new Float32Array(BATCH_BLOCKS * BUFFER_SIZE);
        for (let i = 0; i < batchInput.length; i++) batchInput[i] = Math.random() * 2 - 1;
        const batchOutputSeq = new Float32Array(batchInput.length);
        const batchOutputPar = new Float32Array(batchInput.length);

        console.log(`Processing ${BATCH_BLOCKS} blocks as batch (each through 1000 filters)...`);

        // C++ Sequential (AVX2 single-threaded, for fair comparison)
        const startBatchSeq = Date.now();
        for (let b = 0; b < BATCH_BLOCKS; b++) {
            // Create views for this block
            const offset = b * BUFFER_SIZE;
            const blockIn = batchInput.subarray(offset, offset + BUFFER_SIZE);
            const blockOut = batchOutputSeq.subarray(offset, offset + BUFFER_SIZE);
            audioProcAVX2.processBlock(blockIn, blockOut);
        }
        const timeBatchSeq = Date.now() - startBatchSeq;

        // C++ Parallel Batch (8 threads)
        const startBatchPar = Date.now();
        audioProcPar.processBatch(batchInput, batchOutputPar, BUFFER_SIZE);
        const timeBatchPar = Date.now() - startBatchPar;

        console.log(`\n🎯 Batch Results (C++ only):`);
        console.log(`  Sequential (1T): ${timeBatchSeq}ms`);
        console.log(`  Parallel (${streams}T):   ${timeBatchPar}ms`);
        console.log(`\n⚡ Parallel Speedup: ${(timeBatchSeq / timeBatchPar).toFixed(2)}x`);

    } catch (e) {
        console.log("Skipping Audio Setup:", e.message);
        console.log(e.stack);
    }

    // -------------------------------------------------------------------------
    // Tier 4: Multi-Threaded Parallelism
    // -------------------------------------------------------------------------
    console.log("\n[Tier 4: Multi-Threaded Batch Processing]");
    try {
        const { ParallelProcessor } = require('bindings')('parallel_addon');
        const proc = new ParallelProcessor();

        const threadCount = proc.getThreadCount();
        console.log(`Hardware threads: ${threadCount}`);

        // Setup: 10000 items with heavy compute per item
        const ITEMS = 10000;
        const WORK_PER_ITEM = 1000;
        const inputs = new Array(ITEMS).fill(0).map((_, i) => Math.random());

        // JS Single-threaded (baseline)
        const jsHeavy = (x, iter) => {
            let result = x;
            for (let i = 0; i < iter; i++) {
                result = Math.sin(result) * Math.cos(result) + Math.sqrt(Math.abs(result) + 1.0);
            }
            return result;
        };

        console.log(`Processing ${ITEMS} items × ${WORK_PER_ITEM} iterations each...`);

        const startJS = Date.now();
        const jsResults = inputs.map(x => jsHeavy(x, WORK_PER_ITEM));
        const timeJS = Date.now() - startJS;

        // C++ Sequential
        const startSeq = Date.now();
        const seqResults = proc.processSequential(inputs, WORK_PER_ITEM);
        const timeSeq = Date.now() - startSeq;

        // C++ Parallel
        const startPar = Date.now();
        const parResults = proc.processParallel(inputs, WORK_PER_ITEM);
        const timePar = Date.now() - startPar;

        console.log(`\n🎯 Results:`);
        console.log(`  JS Single-Thread:  ${timeJS}ms`);
        console.log(`  C++ Sequential:    ${timeSeq}ms`);
        console.log(`  C++ Parallel (${threadCount}T): ${timePar}ms`);

        console.log(`\n⚡ Speedups:`);
        console.log(`  C++ Seq vs JS:     ${(timeJS / timeSeq).toFixed(2)}x`);
        console.log(`  C++ Par vs JS:     ${(timeJS / timePar).toFixed(2)}x`);
        console.log(`  C++ Par vs Seq:    ${(timeSeq / timePar).toFixed(2)}x (threading efficiency)`);

    } catch (e) {
        console.log("Skipping Parallel Setup:", e.message);
        console.log(e.stack);
    }
}


run();

