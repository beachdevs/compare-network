import { spawn, execSync } from "child_process";
import { dlopen, symbols } from "bun:ffi";

const compile = (src: string, out: string, cmd: string = "clang", flags: string[] = []) => 
  new Promise<void>((resolve, reject) => {
    const proc = spawn(cmd, ["-shared", "-fPIC", "-o", out, src, ...flags], {
      stdio: "inherit",
    });
    proc.on("close", (code) => code === 0 ? resolve() : reject());
  });

const compileExecutable = (src: string, out: string, cmd: string = "clang", flags: string[] = []) => 
  new Promise<void>((resolve, reject) => {
    const proc = spawn(cmd, ["-o", out, src, ...flags], {
      stdio: "inherit",
    });
    proc.on("close", (code) => code === 0 ? resolve() : reject());
  });

await Promise.all([
  compile("c-curl.c", "libcurl.so", "clang", ["-lcurl"]),
  compile("c-native.c", "libnative.so"),
  compile("c-native-ip.c", "libnative-ip.so", "clang", ["-I/opt/homebrew/include", "-L/opt/homebrew/lib", "-lssl", "-lcrypto"]),
  compile("c-boost.cpp", "libboost.so", "clang++", ["-I/opt/homebrew/include", "-L/opt/homebrew/lib", "-lssl", "-lcrypto"]),
  compile("c-native-openssl.c", "libnative-openssl.so", "clang", ["-I/opt/homebrew/include", "-L/opt/homebrew/lib", "-lssl", "-lcrypto"]),
  compileExecutable("c-networkfw.c", "networkfw", "clang", ["-framework", "Network"]),
  compileExecutable("c-http2.c", "http2", "clang"),
]);

const libcurl = dlopen("./libcurl.so", {
  fetch_and_time: {
    args: [],
    returns: "double",
  },
});

const libnative = dlopen("./libnative.so", {
  fetch_http: {
    args: [],
    returns: "double",
  },
});

const libnativeip = dlopen("./libnative-ip.so", {
  fetch_https_ip: {
    args: [],
    returns: "double",
  },
});

const libboost = dlopen("./libboost.so", {
  fetch_https_boost: {
    args: [],
    returns: "double",
  },
});

const libnativeopenssl = dlopen("./libnative-openssl.so", {
  fetch_https_openssl: {
    args: [],
    returns: "double",
  },
});

const sleep = (ms: number) => new Promise(resolve => setTimeout(resolve, ms));

const runExec = (cmd: string): number => {
  const output = execSync(cmd, { encoding: "utf-8" }).trim();
  return parseInt(output, 10);
};

const bunStart = Date.now();
const response = await fetch("https://httpbin.org/get");
await response.json();
const bunDuration = Date.now() - bunStart;

await sleep(1000);

const ccurlDuration = libcurl.symbols.fetch_and_time();
await sleep(1000);

const boostDuration = libboost.symbols.fetch_https_boost();
await sleep(1000);

const nativeOpenSslDuration = libnativeopenssl.symbols.fetch_https_openssl();
await sleep(1000);

const networkfwDuration = runExec("./networkfw");
await sleep(1000);

const nativeDuration = libnative.symbols.fetch_http();
await sleep(1000);

const nativeIpDuration = libnativeip.symbols.fetch_https_ip();
await sleep(1000);

const http2Duration = runExec("./http2");

console.log(`Bun fetch (https):         ${bunDuration}ms`);
console.log(`C libcurl (https):        ${ccurlDuration.toFixed(0)}ms`);
console.log(`C Boost.Asio (https):     ${boostDuration.toFixed(0)}ms`);
console.log(`C native OpenSSL (https):  ${nativeOpenSslDuration.toFixed(0)}ms`);
console.log(`C Network.framework:      ${networkfwDuration}ms`);
console.log(`C native OpenSSL (IP):    ${nativeIpDuration.toFixed(0)}ms`);
console.log(`C native (http DNS):       ${nativeDuration.toFixed(0)}ms`);
console.log(`C curl HTTP/2:            ${http2Duration}ms`);
