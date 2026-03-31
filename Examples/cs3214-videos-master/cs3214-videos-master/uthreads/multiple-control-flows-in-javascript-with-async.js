
async function control_flow_1() {
  for (let i = 0; i < 10; i++) {
    console.log(`thread 1 ${3*i}`)
    await Promise.resolve(i);
  }
}

async function control_flow_2() {
  for (let i = 0; i < 6; i++) {
    console.log(`thread 2 ${5*i}`)
    await Promise.resolve(i);
  }
}

// create 2 flows
// run them to exhaustion
(async function () {
    control_flow_1();
    control_flow_2();
})();
