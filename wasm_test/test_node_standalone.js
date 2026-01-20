// Node.js test for MuJoCo WASM (standalone Makefile build)
// Run with: make test

const path = require('path');

// Test XML model with a ball
const testXML = `
<mujoco model="BallDrop">
    <option timestep="0.001" gravity="0 0 -9.81"/>
    <worldbody>
        <geom name="floor" type="plane" size="5 5 0.1"/>
        <body name="ball" pos="0 0 2">
            <freejoint/>
            <geom type="sphere" size="0.1" mass="1"/>
        </body>
    </worldbody>
</mujoco>
`;

async function runTest() {
    console.log('Loading MuJoCo WASM module...');

    // Load the module from build directory
    const createMuJoCoModule = require('./build/mujoco_wasm.js');

    const Module = await createMuJoCoModule({
        print: (text) => console.log('[MuJoCo]', text),
        printErr: (text) => console.error('[MuJoCo Error]', text)
    });

    console.log('Module loaded successfully!');

    // Initialize simulation
    console.log('\nInitializing simulation with test model...');

    // Use stringToNewUTF8 for simpler string allocation
    const xmlPtr = Module.stringToNewUTF8(testXML);
    const xmlLength = testXML.length;

    console.log(`XML pointer: ${xmlPtr}, length: ${xmlLength}`);
    const initResult = Module._mj_initSimulation(xmlPtr, xmlLength);
    Module._free(xmlPtr);

    if (initResult !== 0) {
        const errorPtr = Module._mj_getLastError();
        const error = Module.UTF8ToString(errorPtr);
        console.error('Initialization failed:', initResult, error);
        process.exit(1);
    }

    console.log('Simulation initialized!');

    const ballId = Module._mj_getBallId();
    const numBodies = Module._mj_getNumBodies();
    console.log(`Number of bodies: ${numBodies}`);
    console.log(`Ball body ID: ${ballId}`);

    // Track positions during simulation
    const positions = [];
    const callback = Module.addFunction((x, y, z, time) => {
        positions.push({ x, y, z, time });
    }, 'vdddd');
    Module._mj_setPositionCallback(callback);

    // Run simulation
    console.log('\nRunning simulation for 1 second at 1ms timestep...');
    const startTime = Date.now();
    const numSteps = Module._mj_runSimulation(1.0, 0.001);
    const elapsed = Date.now() - startTime;

    console.log(`Completed ${numSteps} steps in ${elapsed}ms`);

    // Get final state
    const finalX = Module._mj_getBallX();
    const finalY = Module._mj_getBallY();
    const finalZ = Module._mj_getBallZ();
    const simTime = Module._mj_getSimTime();

    console.log('\n=== Position samples (every 100ms) ===');
    for (let i = 0; i < positions.length; i += 100) {
        const p = positions[i];
        console.log(`t=${p.time.toFixed(3)}s: x=${p.x.toFixed(4)}, y=${p.y.toFixed(4)}, z=${p.z.toFixed(4)}`);
    }

    console.log('\n=== Final State ===');
    console.log(`Simulation time: ${simTime.toFixed(3)}s`);
    console.log(`Final position: x=${finalX.toFixed(4)}, y=${finalY.toFixed(4)}, z=${finalZ.toFixed(4)}`);

    // Physics check: free fall from z=2
    // Expected z after 1s: z = z0 - 0.5*g*t^2 = 2 - 0.5*9.81*1 = 2 - 4.905 = -2.905
    // But floor is at z=0, so ball should rest on floor (z ~ 0.1 due to sphere radius)
    console.log('\n=== Physics Validation ===');
    const expectedFreeFall = 2 - 0.5 * 9.81 * 1.0 * 1.0;
    console.log(`Expected z without floor: ${expectedFreeFall.toFixed(4)}`);
    console.log(`Expected z with floor (radius=0.1): ~0.1`);

    if (finalZ > 0 && finalZ < 0.2) {
        console.log('PASS: Ball correctly rests on floor!');
    } else if (finalZ < 0) {
        console.log('WARN: Ball may have penetrated floor');
    } else {
        console.log('WARN: Ball position unexpected');
    }

    // Cleanup
    Module.removeFunction(callback);
    Module._mj_cleanup();
    console.log('\nSimulation cleaned up. Test complete!');
}

runTest().catch(err => {
    console.error('Test failed:', err);
    process.exit(1);
});
